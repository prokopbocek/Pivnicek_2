// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "repositories.h"

#include "appsettings.h"
#include "database.h"

#include <QLocale>
#include <QtLogging>

#include <utility>

namespace {

// The transactions of the repositories are the transactions of the database
class DatabaseTransactionHook : public RepositoryTransactionHook
{
public:
    explicit DatabaseTransactionHook(Database &database) : m_database(database) {}

    bool begin() override { return m_database.beginTransaction(); }
    bool commit() override { return m_database.commitTransaction(); }
    void rollback() override { m_database.rollbackTransaction(); }

private:
    Database &m_database;
};

Repositories *installedInstance = nullptr;

} // namespace

Repositories::Repositories(RepositoryTransactionHook *hook)
    : m_hook(hook)
{
    // What the database does by itself when a row is deleted (the foreign keys), the repositories do in memory
    QObject::connect(m_sessions.notifier(), &RepositoryNotifier::removed, m_checks.notifier(),
                     [this](qint64 sessionId) { m_checks.discardOfSession(sessionId); });
    QObject::connect(m_checks.notifier(), &RepositoryNotifier::removed, m_entries.notifier(),
                     [this](qint64 checkId) { m_entries.discardOfCheck(checkId); });
    QObject::connect(m_items.notifier(), &RepositoryNotifier::removed, m_entries.notifier(),
                     [this](qint64 itemId) { m_entries.forgetItem(itemId); });

    // The entries of an open check show the current values of their item (Q48, Q50); those of a closed check keep their stored
    // values, as do entries without an item
    m_entries.setValueSource([this](const Entry &entry) -> std::optional<ItemValues> {
        const std::shared_ptr<const Item> item = m_items.get(entry.itemId);
        const std::shared_ptr<const Check> check = m_checks.get(entry.checkId);
        const std::shared_ptr<const Session> session = check ? m_sessions.get(check->sessionId) : nullptr;
        if (!item || !session || session->state == SessionState::Closed)
            return std::nullopt;
        return static_cast<const ItemValues &>(*item);
    });
    QObject::connect(m_items.notifier(), &RepositoryNotifier::changed, m_entries.notifier(),
                     [this](qint64 itemId) { m_entries.followItem(itemId); });
}

Repositories::Transaction::Transaction(Transaction &&other) noexcept
    : m_owner(std::exchange(other.m_owner, nullptr))
{
}

Repositories::Transaction &Repositories::Transaction::operator=(Transaction &&other) noexcept
{
    if (this != &other) {
        rollback();
        m_owner = std::exchange(other.m_owner, nullptr);
    }
    return *this;
}

Repositories::Transaction::~Transaction()
{
    rollback();
}

bool Repositories::Transaction::commit()
{
    if (!m_owner)
        return false;
    Repositories *owner = std::exchange(m_owner, nullptr);
    owner->m_inTransaction = false;
    const bool committed = owner->m_hook->commit();
    if (!committed)
        owner->reload();
    return committed;
}

void Repositories::Transaction::rollback()
{
    if (!m_owner)
        return;
    Repositories *owner = std::exchange(m_owner, nullptr);
    owner->m_inTransaction = false;
    owner->m_hook->rollback();
    owner->reload();
}

Repositories::ScopedInstance::ScopedInstance(Repositories &instance)
    : m_previous(installedInstance)
{
    installedInstance = &instance;
}

Repositories::ScopedInstance::~ScopedInstance()
{
    installedInstance = m_previous;
}

Repositories &Repositories::instance()
{
    if (installedInstance)
        return *installedInstance;
    static Repositories defaultInstance;
    return defaultInstance;
}

void Repositories::setInstance(Repositories *instance)
{
    installedInstance = instance;
}

void Repositories::load(Database &database)
{
    m_database = &database;
    m_databaseHook = std::make_unique<DatabaseTransactionHook>(database);
    m_hook = m_databaseHook.get();
    reload();
    if (!ensureCurrentSession())
        qWarning("Cannot create the first session");
}

std::shared_ptr<const Check> Repositories::currentCheck() const
{
    const std::shared_ptr<const Session> session = m_sessions.current();
    return session ? m_checks.of(session->id, session->guestId) : nullptr;
}

std::optional<qint64> Repositories::lastBeerItemId(qint64 guestId) const
{
    // The check with the highest id that is a beer check of the guest and has a primary entry
    std::shared_ptr<const Check> last;
    for (const std::shared_ptr<const Check> &check : m_checks) {
        if (check->guestId == guestId && check->type == CheckType::Beer && m_entries.contains(check->primaryEntryId))
            last = check;
    }
    if (!last)
        return std::nullopt;
    // The reference is cleared when the item is deleted
    const qint64 itemId = m_entries.get(last->primaryEntryId)->itemId;
    return itemId >= 0 ? std::optional<qint64>(itemId) : std::nullopt;
}

bool Repositories::ensureCurrentSession()
{
    if (m_sessions.current())
        return true;
    if (!m_database)
        return false;

    // Joins the transaction of the caller; the scope is inactive then
    Transaction scope = transaction();
    if (!scope.isActive() && !m_inTransaction)
        return false;

    std::shared_ptr<const Guest> guest = m_guests.first();
    qint64 guestId = guest ? guest->id : -1;
    if (!guest) {
        // The name is data, created once in the language of the application
        Guest created;
        created.name = defaultGuestName();
        guestId = m_guests.add(created);
        if (guestId < 0)
            return false;
    }

    Session session;
    session.guestId = guestId;
    session.id = m_sessions.add(session);
    if (session.id < 0)
        return false;
    Check check;
    check.guestId = guestId;
    check.sessionId = session.id;
    if (m_checks.add(check) < 0)
        return false;
    return !scope.isActive() || scope.commit();
}

void Repositories::reload()
{
    if (!m_database)
        return;
    m_items.load(*m_database);
    m_options.load(*m_database);
    m_guests.load(*m_database);
    m_locations.load(*m_database);
    m_sessions.load(*m_database);
    m_checks.load(*m_database);
    m_entries.load(*m_database);
}

QString Repositories::defaultGuestName() const
{
    const QString language = AppSettings::resolveLanguage(QLocale::system().name(), m_options.current().language);
    return Guest::defaultName(language);
}

Repositories::Transaction Repositories::transaction()
{
    if (m_inTransaction || !m_hook || !m_hook->begin())
        return Transaction();
    m_inTransaction = true;
    return Transaction(this);
}

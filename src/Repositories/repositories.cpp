// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "repositories.h"

#include "appsettings.h"
#include "database.h"

#include <QLocale>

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
    m_entries.setChecks(&m_checks);
    // What the database does by itself when a row is deleted (the foreign keys), the repositories do in memory
    QObject::connect(m_sessions.notifier(), &RepositoryNotifier::removed, m_checks.notifier(),
                     [this](qint64 sessionId) { m_checks.discardOfSession(sessionId); });
    QObject::connect(m_checks.notifier(), &RepositoryNotifier::removed, m_entries.notifier(),
                     [this](qint64 checkId) { m_entries.discardOfCheck(checkId); });
    QObject::connect(m_items.notifier(), &RepositoryNotifier::removed, m_entries.notifier(),
                     [this](qint64 itemId) { m_entries.forgetItem(itemId); });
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

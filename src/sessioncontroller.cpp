// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "sessioncontroller.h"

#include "alcoholcalculator.h"
#include "appsettings.h"
#include "beerhistorymodel.h"
#include "beermarks.h"
#include "primaryitemmodel.h"
#include "beerrecord.h"
#include "checkmodel.h"
#include "database.h"
#include "repositories.h"
#include "notifier.h"
#include "reminderschedule.h"
#include "standardentrymodel.h"

#include <QDateTime>

#include <algorithm>
#include <cmath>
#include <limits>

SessionController::SessionController(Database *database, CheckModel *checkModel, QObject *parent)
    : QObject(parent)
    , m_database(database)
    , m_checkModel(checkModel)
    , m_beerHistory(new BeerHistoryModel(this))
    , m_standardEntryModel(new StandardEntryModel(checkModel, this))
    , m_alcoholTimer(new QTimer(this))
{
    // The primary entry is not a standard entry: the list follows every change of the check (a new primary entry, a new check)
    connect(this, &SessionController::changed, this, [this] { m_standardEntryModel->setPrimaryEntryId(primaryEntryId()); });
    // The interval is adjusted by refreshAlcohol(): a second while a beer is being consumed, otherwise a minute (3.15)
    m_alcoholTimer->setInterval(60 * 1000);
    connect(m_alcoholTimer, &QTimer::timeout, this, &SessionController::refreshAlcohol);
    m_alcoholTimer->start();
    // The standard entries are counted in the model (SPEC.MD 3.3); a reset of the model is a change of the check, which
    // load() and start() handle themselves
    connect(m_checkModel, &QAbstractItemModel::rowsInserted, this, &SessionController::entriesChanged);
    connect(m_checkModel, &QAbstractItemModel::rowsRemoved, this, &SessionController::entriesChanged);
    connect(m_checkModel, &QAbstractItemModel::dataChanged, this, &SessionController::entriesChanged);
    load();
}

void SessionController::setSettings(AppSettings *settings)
{
    if (m_settings)
        disconnect(m_settings, nullptr, this, nullptr);
    m_settings = settings;
    if (m_settings) {
        connect(m_settings, &AppSettings::alcoholMeteringChanged, this, &SessionController::refreshAlcohol);
        connect(m_settings, &AppSettings::notificationsChanged, this, &SessionController::applyNotifications);
    }
    refreshAlcohol();
    // The constructor scheduled the reminders before the setting was known
    rescheduleReminders();
}

bool SessionController::startStandardCheck(qint64 locationId)
{
    return start(CheckType::Standard, std::nullopt, locationId);
}

bool SessionController::startBeerCheck(qint64 menuItemId, qint64 locationId)
{
    const std::shared_ptr<const Item> beer = Repositories::instance().items().get(menuItemId);
    // A beer check accepts beer, wine and drink (SPEC.MD 3.8); the item becomes its primary entry
    if (!beer || beer->category == ItemCategory::Food)
        return false;
    return start(CheckType::Beer, *beer, locationId);
}

bool SessionController::renameSession(const QString &name)
{
    const QString trimmed = name.trimmed();
    if (!isStarted() || trimmed.isEmpty())
        return false;
    if (trimmed == m_session->name)
        return true;

    Session session = *m_session;
    session.name = trimmed;
    if (!m_database->updateSession(session)) {
        qWarning("Cannot rename the session: %s", qPrintable(m_database->lastError()));
        return false;
    }
    m_session = session;
    emit changed();
    return true;
}

bool SessionController::addBeer()
{
    if (!isBeerCheck() || !m_primary || m_primary->count == std::numeric_limits<int>::max())
        return false;

    // The record and the counter are written together
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    BeerRecord record;
    record.checkId = m_check->id;
    record.addedAt = now;
    if (!m_database->beginTransaction())
        return false;
    if (m_database->insertBeerRecord(record) < 0 || !m_database->setBeerCount(m_check->id, m_primary->count + 1)) {
        m_database->rollbackTransaction();
        qWarning("Cannot store the beer: %s", qPrintable(m_database->lastError()));
        return false;
    }
    if (!m_database->commitTransaction())
        return false;

    m_beerHistory->addNewest(now);
    updateEntries();
    m_averageBeerMinutes = calculateAverage();
    emit changed();
    refreshAlcohol();
    // A new beer ends the notifications of the old series, also the one that is shown, and starts a new one. The
    // first beer of a check asks for the notification permission; it is not asked again before the next first beer.
    Notifier::cancel();
    if (m_beerHistory->count() == 1 && notificationsOn())
        Notifier::requestPermission();
    rescheduleReminders();
    return true;
}

bool SessionController::applyCheckEdit(const CheckEdit &edit)
{
    if (!isBeerCheck())
        return false;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const bool hadRecords = m_beerHistory->count() > 0;
    if (!m_database->beginTransaction())
        return false;
    const bool ok = [&] {
        // An entry that is removed no longer stands in the way of adding the same item again
        for (const qint64 id : edit.removedEntryIds) {
            if (!m_database->forgetEntryItem(id))
                return false;
        }
        qint64 primary = edit.primaryEntryId;
        for (int i = 0; i < edit.addedItems.size(); ++i) {
            Entry entry = Entry::fromItem(edit.addedItems.at(i));
            const qint64 id = m_database->insertCheckEntry(m_check->id, entry);
            if (id < 0 || m_database->insertEntryRecord(id, now) < 0)
                return false;
            if (i == edit.primaryAddedIndex)
                primary = id;
        }
        // The primary entry is chosen before the removal, so that the removal of the old one does not choose for us
        if (primary < 0 || (primary != m_check->primaryEntryId && !m_database->setPrimaryEntry(m_check->id, primary)))
            return false;
        for (const qint64 id : edit.removedEntryIds) {
            if (!m_database->removeCheckEntry(id))
                return false;
        }
        return !edit.averageMinutes || m_database->setCheckAverage(m_check->id, *edit.averageMinutes, now);
    }();
    if (!ok) {
        m_database->rollbackTransaction();
        qWarning("Cannot change the check: %s", qPrintable(m_database->lastError()));
        return false;
    }
    if (!m_database->commitTransaction())
        return false;

    reloadEntries();
    // The records of the new primary entry decide the reminders; the first record of a check asks for the permission
    Notifier::cancel();
    if (!hadRecords && m_beerHistory->count() > 0 && notificationsOn())
        Notifier::requestPermission();
    rescheduleReminders();
    return true;
}

bool SessionController::removeLastBeer()
{
    if (!isBeerCheck() || !m_primary || m_primary->count <= 0)
        return false;

    // A check of Phase 2 has beers without records: the counter is decreased anyway
    if (!m_database->beginTransaction())
        return false;
    if (!m_database->removeLastBeerRecord(m_check->id) || !m_database->setBeerCount(m_check->id, m_primary->count - 1)) {
        m_database->rollbackTransaction();
        qWarning("Cannot take the beer back: %s", qPrintable(m_database->lastError()));
        return false;
    }
    if (!m_database->commitTransaction())
        return false;

    // A beer of a Phase 2 check has no record: then the history stays as it is
    m_beerHistory->removeNewest();
    updateEntries();
    m_averageBeerMinutes = calculateAverage();
    emit changed();
    refreshAlcohol();
    Notifier::cancel();
    rescheduleReminders();
    return true;
}

qint64 SessionController::lastBeerAt() const
{
    return m_beerHistory->newestTime();
}

void SessionController::refreshAverage()
{
    const double average = calculateAverage();
    if (average != m_averageBeerMinutes) {
        m_averageBeerMinutes = average;
        emit changed();
    }
    // The guest may have a new weight, height, age or gender as well
    refreshAlcohol();
    // ... or a new grace period
    rescheduleReminders();
}

void SessionController::rescheduleReminders()
{
    if (!notificationsOn() || !isBeerCheck() || m_beerHistory->count() == 0) {
        Notifier::cancel();
        return;
    }
    const int graceMinutes = currentGuest().value_or(Guest()).beerGraceMinutes;
    Notifier::schedule(ReminderSchedule::pendingTimes(lastBeerAt(), m_averageBeerMinutes, graceMinutes,
                                                      QDateTime::currentMSecsSinceEpoch()));
}

void SessionController::applyNotifications()
{
    // Off: rescheduleReminders() cancels. On: the series of an active beer check with a beer record is scheduled and the
    // permission is asked for (nothing happens when it is granted already).
    if (notificationsOn() && isBeerCheck() && m_beerHistory->count() > 0)
        Notifier::requestPermission();
    rescheduleReminders();
}

bool SessionController::notificationsOn() const
{
    return !m_settings || m_settings->notifications();
}

std::optional<Guest> SessionController::currentGuest() const
{
    if (!m_session)
        return std::nullopt;
    const std::shared_ptr<const Guest> guest = Repositories::instance().guests().get(m_session->guestId);
    return guest ? std::optional<Guest>(*guest) : std::nullopt;
}

void SessionController::refreshAlcohol()
{
    double promile = 0;
    qint64 soberAt = -1;
    const QList<qint64> times = m_beerHistory->timesOldestFirst();
    const bool hasRecords = !times.isEmpty()
        || std::any_of(m_standardEntries.cbegin(), m_standardEntries.cend(),
                       [](const AlcoholCalculator::StandardEntry &entry) { return !entry.recordTimes.isEmpty(); });
    if (isBeerCheck() && hasRecords) {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        const Guest guest = currentGuest().value_or(Guest());
        const double volumeMl = m_primary && m_primary->item.volumeMl ? *m_primary->item.volumeMl : 0.0;
        const double alcoholPercent = m_primary && m_primary->item.alcohol ? *m_primary->item.alcohol : 0.0;
        const AlcoholCalculator::Result result = AlcoholCalculator::estimate(guest, volumeMl, alcoholPercent, times,
                                                                              m_averageBeerMinutes, now, metering(),
                                                                              m_standardEntries);
        promile = result.concentration;
        soberAt = now + std::llround(result.hoursToSober * 3600.0 * 1000.0);
    }
    // While a beer is being consumed the value changes continuously, so it is refreshed every second; afterwards it only
    // falls slowly and once a minute is enough. With the immediate metering it never rises gradually.
    const bool consuming = metering() == AlcoholCalculator::AlcoholMetering::Continuous && isBeerCheck() && !times.isEmpty()
        && QDateTime::currentMSecsSinceEpoch() - times.constLast() < m_averageBeerMinutes * 60.0 * 1000.0;
    const int interval = consuming ? 1000 : 60 * 1000;
    if (m_alcoholTimer->interval() != interval)
        m_alcoholTimer->setInterval(interval);

    if (promile == m_alcoholPromile && soberAt == m_soberAt)
        return;
    m_alcoholPromile = promile;
    m_soberAt = soberAt;
    emit alcoholChanged();
}

AlcoholCalculator::AlcoholMetering SessionController::metering() const
{
    return m_settings && m_settings->alcoholMetering() == AppSettings::immediateValue()
        ? AlcoholCalculator::AlcoholMetering::Immediate
        : AlcoholCalculator::AlcoholMetering::Continuous;
}

void SessionController::updateEntries()
{
    double total = 0;
    QList<AlcoholCalculator::StandardEntry> standardEntries;
    QList<int> markCategories;
    QList<qint64> markSeeds;
    QList<int> markCounts;
    QList<QList<qint64>> markTimes;
    m_primary.reset();
    if (isBeerCheck()) {
        for (const Entry &entry : m_database->checkEntries(m_check->id)) {
            markCategories.append(int(entry.item.category));
            markSeeds.append(entry.id);
            markCounts.append(entry.count);
            markTimes.append(entry.additionTimes);
            if (entry.item.price && *entry.item.price > 0)
                total += *entry.item.price * entry.count;
            // The primary entry is the beer of the estimate; the others count in full
            if (entry.id == m_check->primaryEntryId) {
                m_primary = entry;
                continue;
            }
            AlcoholCalculator::StandardEntry standard;
            standard.volumeMl = entry.item.volumeMl.value_or(0);
            standard.alcoholPercent = entry.item.alcohol.value_or(0.0);
            standard.count = entry.count;
            standard.recordTimes = entry.additionTimes;
            standardEntries.append(standard);
        }
    }
    m_beerTotal = total;
    m_tallyMarks = BeerMarks::marks(markCategories, markSeeds, markCounts, markTimes);
    m_standardEntries = standardEntries;
}

void SessionController::entriesChanged()
{
    if (!isBeerCheck())
        return;
    updateEntries();
    emit changed();
    refreshAlcohol();
}

double SessionController::calculateAverage() const
{
    // The starting value belongs to the check, not to the guest (SPEC.MD 3.14)
    const double startValue = m_check ? m_check->avgBeerMinutes : Guest::defaultAvgBeerMinutes;
    const std::optional<qint64> editedAt = m_check ? m_check->avgEditedAt : std::nullopt;
    return BeerRecords::averageConsumptionMinutes(startValue, editedAt, m_beerHistory->timesOldestFirst());
}

bool SessionController::start(CheckType type, const std::optional<Item> &beer, qint64 locationId)
{
    if (!m_session || !m_check)
        return false;

    Repositories &repositories = Repositories::instance();
    Session session = *m_session;
    Check check = *m_check;
    if (locationId >= 0) {
        // The session keeps the name of the location as text, so the location can change or vanish later
        const std::shared_ptr<const Location> location = repositories.locations().get(locationId);
        if (!location)
            return false;
        session.address = location->name;
    }
    if (!session.start(type, QDateTime::currentDateTime()))
        return false;
    check.type = type;
    if (type == CheckType::Beer) {
        // The beer check gets its own copy of the guest's configured value; later edits of the guest never change it
        const Guest guest = currentGuest().value_or(Guest());
        check.avgBeerMinutes = guest.avgBeerMinutes;
        check.avgEditedAt.reset();
    }

    Repositories::Transaction transaction = repositories.transaction();
    if (!transaction.isActive())
        return false;
    // Only a chosen location is remembered; skipping it leaves the last one as it was. The beer is remembered for the
    // next beer check even when this session is deleted for having no beer.
    Options options = repositories.options().current();
    if (locationId >= 0)
        options.lastLocationId = locationId;
    if (beer)
        options.lastBeerItemId = beer->id;
    // The first entry of a beer check is its primary entry: the chosen item with the counter 0 and no addition record
    if (!m_database->updateSession(session) || !m_database->updateGuestCheck(check)
        || (beer && m_database->insertCheckEntry(check.id, Entry::fromItem(*beer, 0)) < 0)
        || ((locationId >= 0 || beer) && !repositories.options().update(options))) {
        qWarning("Cannot start the session: %s", qPrintable(m_database->lastError()));
        return false; // the transaction is rolled back
    }
    if (!transaction.commit())
        return false;

    m_session = session;
    // Read back: the check has got its primary entry, which is a row of the model of the check as well
    m_check = m_database->guestCheck(check.id).value_or(check);
    if (type == CheckType::Beer)
        m_checkModel->reload();
    updateEntries();
    m_averageBeerMinutes = calculateAverage();
    emit changed();
    rescheduleReminders();
    return true;
}

bool SessionController::newSession()
{
    if (!m_session || !m_check)
        return false;

    Session session = *m_session;
    if (!session.close(QDateTime::currentDateTime()))
        return false;

    // A session without any entry is not worth keeping (SPEC.MD 3.11.1): it is deleted instead of closed
    const int entries = entryCount();
    if (entries < 0)
        return false;
    const bool empty = entries == 0;

    // Closing (or deleting) and creating the next session is one change: there is always exactly one open session
    if (!m_database->beginTransaction())
        return false;
    const bool stored = empty ? m_database->removeSession(session.id) : m_database->updateSession(session);
    if (!stored || !m_database->ensureCurrentSession()) {
        m_database->rollbackTransaction();
        qWarning("Cannot close the session: %s", qPrintable(m_database->lastError()));
        return false;
    }
    if (!m_database->commitTransaction())
        return false;

    load();
    if (!empty)
        emit sessionClosed();
    return true;
}

int SessionController::entryCount() const
{
    // A beer check without a counted beer has nothing worth keeping (3.11 point 1)
    if (m_check->type == CheckType::Beer)
        return m_database->checkCounterTotal(m_check->id);
    return m_database->checkEntryCount(m_check->id);
}

void SessionController::reloadEntries()
{
    m_check = m_database->guestCheck(m_check->id).value_or(*m_check);
    m_checkModel->reload();
    m_beerHistory->setTimes(m_database->beerRecordTimes(m_check->id));
    updateEntries();
    m_averageBeerMinutes = calculateAverage();
    emit changed();
    refreshAlcohol();
}

void SessionController::load()
{
    m_session = m_database->currentSession();
    m_check = m_database->currentCheck();
    m_checkModel->setCheckId(m_check ? m_check->id : -1);
    m_beerHistory->setTimes(m_check ? m_database->beerRecordTimes(m_check->id) : QList<qint64>());
    updateEntries();
    m_averageBeerMinutes = calculateAverage();
    emit changed();
    refreshAlcohol();
    rescheduleReminders();
}

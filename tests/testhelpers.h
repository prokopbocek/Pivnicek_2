// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "beercheckrulesservice.h"
#include "beerrecord.h"
#include "database.h"
#include "databasemapping.h"
#include "repositories.h"

#include <QSqlQuery>

namespace TestHelpers {

// The repositories of the application on a database (loaded from it) as the global instance for the lifetime of the object; declare
// it after the Database and before the models, which read through the global instance
class RepositoriesScope
{
public:
    explicit RepositoriesScope(Database &database)
        : m_instance(m_repositories)
    {
        m_repositories.load(database);
    }
    RepositoriesScope(const RepositoriesScope &) = delete;
    RepositoriesScope &operator=(const RepositoriesScope &) = delete;

    Repositories &repositories() { return m_repositories; }

private:
    Repositories m_repositories;
    Repositories::ScopedInstance m_instance;
};

// The configuration through the global repositories (what the tests used to do through Database)
inline qint64 addItem(const Item &item) { return Repositories::instance().items().add(item); }
inline bool updateItem(const Item &item) { return Repositories::instance().items().update(item); }
inline bool removeItem(qint64 id) { return Repositories::instance().items().remove(id); }
inline std::optional<Item> item(qint64 id)
{
    const std::shared_ptr<const Item> found = Repositories::instance().items().get(id);
    return found ? std::optional<Item>(*found) : std::nullopt;
}
inline QList<Item> items()
{
    QList<Item> result;
    for (const std::shared_ptr<const Item> &entry : Repositories::instance().items())
        result.append(*entry);
    return result;
}

inline qint64 addGuest(const Guest &guest) { return Repositories::instance().guests().add(guest); }
inline bool updateGuest(const Guest &guest) { return Repositories::instance().guests().update(guest); }
inline std::optional<Guest> guest(qint64 id)
{
    const std::shared_ptr<const Guest> found = Repositories::instance().guests().get(id);
    return found ? std::optional<Guest>(*found) : std::nullopt;
}
inline std::optional<Guest> firstGuest()
{
    const std::shared_ptr<const Guest> found = Repositories::instance().guests().first();
    return found ? std::optional<Guest>(*found) : std::nullopt;
}

inline qint64 addLocation(const QString &name)
{
    Location location;
    location.name = name;
    return Repositories::instance().locations().add(location);
}
inline bool updateLocation(const Location &location) { return Repositories::instance().locations().update(location); }
inline bool removeLocation(qint64 id) { return Repositories::instance().locations().remove(id); }
inline QList<Location> locations()
{
    QList<Location> result;
    for (const std::shared_ptr<const Location> &entry : Repositories::instance().locations())
        result.append(*entry);
    return result;
}

// A row of the setting table as the database holds it (not the options of the repository)
inline std::optional<QString> setting(Database &db, const QString &key)
{
    QSqlQuery query = db.prepare(DatabaseMapping::settingSelect());
    query.addBindValue(key);
    if (!db.run(query) || !query.next())
        return std::nullopt;
    return query.value(0).toString();
}

// Writes a row of the setting table directly and reads the options of the repository again, as if the previous build had written it
inline bool setSetting(Database &db, const QString &key, const QString &value)
{
    QSqlQuery query = db.prepare(DatabaseMapping::settingWrite());
    query.addBindValue(key);
    query.addBindValue(value);
    if (!db.run(query))
        return false;
    Repositories::instance().options().load(db);
    return true;
}

// The runtime data (sessions, checks and entries) through the global repositories; what the tests used to do through Database

inline std::optional<Session> currentSession()
{
    const std::shared_ptr<const Session> found = Repositories::instance().currentSession();
    return found ? std::optional<Session>(*found) : std::nullopt;
}
inline std::optional<Session> session(qint64 id)
{
    const std::shared_ptr<const Session> found = Repositories::instance().sessions().get(id);
    return found ? std::optional<Session>(*found) : std::nullopt;
}
inline QList<Session> sessions()
{
    QList<Session> result;
    for (const std::shared_ptr<const Session> &entry : Repositories::instance().sessions())
        result.append(*entry);
    return result;
}
// The closed sessions, newest first
inline QList<Session> closedSessions()
{
    QList<Session> result;
    for (const std::shared_ptr<const Session> &entry : Repositories::instance().sessions().closed())
        result.append(*entry);
    return result;
}
inline qint64 insertSession(const Session &session) { return Repositories::instance().sessions().add(session); }
inline bool updateSession(const Session &session) { return Repositories::instance().sessions().update(session); }
inline bool removeSession(qint64 id) { return Repositories::instance().sessions().remove(id); }
inline bool ensureCurrentSession() { return Repositories::instance().ensureCurrentSession(); }

inline std::optional<Check> guestCheck(qint64 id)
{
    const std::shared_ptr<const Check> found = Repositories::instance().checks().get(id);
    return found ? std::optional<Check>(*found) : std::nullopt;
}
inline std::optional<Check> guestCheckOf(qint64 sessionId, qint64 guestId)
{
    const std::shared_ptr<const Check> found = Repositories::instance().checks().of(sessionId, guestId);
    return found ? std::optional<Check>(*found) : std::nullopt;
}
inline std::optional<Check> currentCheck()
{
    const std::shared_ptr<const Check> found = Repositories::instance().currentCheck();
    return found ? std::optional<Check>(*found) : std::nullopt;
}
inline qint64 insertGuestCheck(const Check &check) { return Repositories::instance().checks().add(check); }
// Writes the type and the average beer consumption time (the primary entry is changed by setPrimaryEntry)
inline bool updateGuestCheck(const Check &check)
{
    const std::optional<Check> stored = guestCheck(check.id);
    if (!stored)
        return false;
    Check changed = *stored;
    changed.type = check.type;
    changed.avgBeerMinutes = check.avgBeerMinutes;
    changed.avgEditedAt = check.avgEditedAt;
    return Repositories::instance().checks().update(changed);
}
inline bool setPrimaryEntry(qint64 checkId, qint64 entryId)
{
    std::optional<Check> check = guestCheck(checkId);
    if (!check)
        return false;
    check->primaryEntryId = entryId;
    return Repositories::instance().checks().update(*check);
}
// Writes the average of a beer check with the time of the override
inline bool setCheckAverage(qint64 checkId, double minutes, qint64 editedAt)
{
    std::optional<Check> check = guestCheck(checkId);
    if (!check || check->type != CheckType::Beer)
        return false;
    check->avgBeerMinutes = minutes;
    check->avgEditedAt = editedAt;
    return Repositories::instance().checks().update(*check);
}

// The entries of the check in row order
inline QList<Entry> checkEntries(qint64 checkId)
{
    QList<Entry> result;
    for (const std::shared_ptr<const Entry> &entry : Repositories::instance().entries().ofCheck(checkId))
        result.append(*entry);
    return result;
}
inline int checkEntryCount(qint64 checkId) { return static_cast<int>(Repositories::instance().entries().ofCheck(checkId).size()); }
inline int checkCounterTotal(qint64 checkId)
{
    int total = 0;
    for (const Entry &entry : checkEntries(checkId))
        total += entry.count;
    return total;
}
inline std::optional<Entry> entry(qint64 id)
{
    const std::shared_ptr<const Entry> found = Repositories::instance().entries().get(id);
    return found ? std::optional<Entry>(*found) : std::nullopt;
}
// Appends the entry to the check (the rules of a beer check apply); returns the new id, or -1
inline qint64 insertCheckEntry(qint64 checkId, const Entry &entry)
{
    Entry added = entry;
    added.checkId = checkId;
    return BeerCheckRulesService::addEntry(Repositories::instance(), added);
}
inline bool removeCheckEntry(qint64 id) { return BeerCheckRulesService::removeEntry(Repositories::instance(), id); }
inline bool setCheckEntryCount(qint64 id, int count)
{
    std::optional<Entry> found = entry(id);
    if (!found)
        return false;
    found->count = count;
    return BeerCheckRulesService::updateEntry(Repositories::instance(), *found);
}
// Cuts the reference of the entry to its configured item (its values stay)
inline bool forgetEntryItem(qint64 entryId)
{
    std::optional<Entry> found = entry(entryId);
    if (!found)
        return false;
    found->itemId = -1;
    return BeerCheckRulesService::updateEntry(Repositories::instance(), *found);
}
// The addition times of the entry, oldest first
inline QList<qint64> entryRecordTimes(qint64 entryId)
{
    const std::optional<Entry> found = entry(entryId);
    return found ? found->additionTimes : QList<qint64>();
}
// Adds an addition time to the entry (the counter does not change); returns the number of the times, or -1
inline qint64 insertEntryRecord(qint64 entryId, qint64 addedAt)
{
    std::optional<Entry> found = entry(entryId);
    if (!found)
        return -1;
    found->additionTimes.append(addedAt);
    return BeerCheckRulesService::updateEntry(Repositories::instance(), *found) ? found->additionTimes.size() : -1;
}
// Deletes the last addition time; succeeds when there is none
inline bool removeLastEntryRecord(qint64 entryId)
{
    std::optional<Entry> found = entry(entryId);
    if (!found || found->additionTimes.isEmpty())
        return true;
    found->additionTimes.removeLast();
    return BeerCheckRulesService::updateEntry(Repositories::instance(), *found);
}

// The beer records of a check are the addition times of its primary entry
inline qint64 primaryEntryId(qint64 checkId)
{
    const std::optional<Check> check = guestCheck(checkId);
    return check ? check->primaryEntryId : -1;
}
inline QList<qint64> beerRecordTimes(qint64 checkId)
{
    const qint64 id = primaryEntryId(checkId);
    return id < 0 ? QList<qint64>() : entryRecordTimes(id);
}
inline qint64 insertBeerRecord(const BeerRecord &record)
{
    const qint64 id = primaryEntryId(record.checkId);
    return id < 0 ? -1 : insertEntryRecord(id, record.addedAt);
}
inline bool removeLastBeerRecord(qint64 checkId)
{
    const qint64 id = primaryEntryId(checkId);
    return id < 0 || removeLastEntryRecord(id);
}
// Writes the counter of the primary entry of a beer check
inline bool setBeerCount(qint64 checkId, int count)
{
    const std::optional<Check> check = guestCheck(checkId);
    return check && check->type == CheckType::Beer && check->primaryEntryId >= 0 && setCheckEntryCount(check->primaryEntryId, count);
}

// The configured item of the primary entry of the last beer check of the guest (see Repositories::lastBeerItemId)
inline std::optional<Item> lastBeer(qint64 guestId)
{
    const std::optional<qint64> id = Repositories::instance().lastBeerItemId(guestId);
    return id ? item(*id) : std::nullopt;
}

// Gives the entry the item it is made from: the id of the item and its values
inline void setItem(Entry &entry, const Item &item)
{
    entry.itemId = item.id;
    entry.item = item;
}

// Writes the check (its type and average) and makes `item` its primary entry with the counter, as the beer check of a started
// session has it: the first entry of a beer check is its primary entry. A check that has a primary entry keeps it: only
// its counter is written. Returns false when something could not be written.
inline bool storeBeerCheck(Check &check, const Item &item, int count)
{
    if (!updateGuestCheck(check))
        return false;
    if (check.primaryEntryId >= 0)
        return setCheckEntryCount(check.primaryEntryId, count);
    const qint64 id = insertCheckEntry(check.id, Entry::fromItem(item, count));
    if (id < 0)
        return false;
    check.primaryEntryId = id;
    return true;
}

// The primary entry of the check (empty when the check has none)
inline std::optional<Entry> primaryEntry(const std::optional<Check> &check)
{
    return check && check->primaryEntryId >= 0 ? entry(check->primaryEntryId) : std::nullopt;
}

} // namespace TestHelpers

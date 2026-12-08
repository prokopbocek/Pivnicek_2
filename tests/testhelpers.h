// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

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

// The configured item of the primary entry of the last beer check of the guest (see Database::lastBeerItemId)
inline std::optional<Item> lastBeer(const Database &db, qint64 guestId)
{
    const std::optional<qint64> id = db.lastBeerItemId(guestId);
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
inline bool storeBeerCheck(Database &db, Check &check, const Item &item, int count)
{
    if (!db.updateGuestCheck(check))
        return false;
    if (check.primaryEntryId >= 0)
        return db.setCheckEntryCount(check.primaryEntryId, count);
    const qint64 id = db.insertCheckEntry(check.id, Entry::fromItem(item, count));
    if (id < 0)
        return false;
    check.primaryEntryId = id;
    return true;
}

// The primary entry of the check (empty when the check has none)
inline std::optional<Entry> primaryEntry(const Database &db, const std::optional<Check> &check)
{
    if (!check || check->primaryEntryId < 0)
        return std::nullopt;
    for (const Entry &entry : db.checkEntries(check->id)) {
        if (entry.id == check->primaryEntryId)
            return entry;
    }
    return std::nullopt;
}

} // namespace TestHelpers

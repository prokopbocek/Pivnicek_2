// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "beerrecord.h"
#include "check.h"
#include "entry.h"
#include "guest.h"
#include "item.h"
#include "location.h"
#include "options.h"
#include "session.h"

#include <QList>
#include <QString>

#include <optional>

// SQLite storage of the configured items, the guests, sessions and checks, and the settings.
// Every write is committed immediately. The schema is versioned with PRAGMA user_version.
class Database
{
public:
    explicit Database(const QString &path);
    ~Database();

    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    // <AppDataLocation>/pivnicek.db
    static QString defaultPath();
    // Latest schema version this build understands
    static int latestSchemaVersion();

    // Creates the directory and the file if needed, opens the database and migrates the schema.
    bool open();
    bool isOpen() const;
    QString path() const { return m_path; }
    QString lastError() const { return m_lastError; }
    int schemaVersion() const;

    // Configured items (unsorted, by id)
    QList<Item> menuItems() const;
    std::optional<Item> menuItem(qint64 id) const;
    // Returns the new id, or -1 on failure
    qint64 insertMenuItem(const Item &item);
    bool updateMenuItem(const Item &item);
    // Entries made from the item keep their stored values but lose the reference to the item.
    bool removeMenuItem(qint64 id);

    // The entries of a check in row order, with their addition times
    QList<Entry> checkEntries(qint64 checkId) const;
    // The number of entries (rows) of a check, -1 on failure
    int checkEntryCount(qint64 checkId) const;
    // The sum of the counters of all entries of a check, -1 on failure
    int checkCounterTotal(qint64 checkId) const;
    // Appends an entry at the end of the check. Returns the new id, or -1 on failure. A beer check (SPEC.MD 3.8) accepts only
    // the categories beer, wine and drink and one entry per item (a duplicate is refused); its first entry becomes the primary
    // entry. A standard check accepts everything.
    qint64 insertCheckEntry(qint64 checkId, const Entry &entry);
    bool setCheckEntryCount(qint64 id, int count);
    // Removes the entry with its addition records. The last entry of a beer check cannot be removed (false); removing its
    // primary entry makes the first entry of the check the new primary entry.
    bool removeCheckEntry(qint64 id);
    // Makes the entry the primary entry of its beer check (false for another type of check or an entry of another check)
    bool setPrimaryEntry(qint64 checkId, qint64 entryId);
    // Cuts the reference of the entry to its configured item (the snapshot stays), so that the same item can be added to a beer
    // check again while this entry is about to be removed (SPEC.MD 3.8, 3.14: the check editing dialog)
    bool forgetEntryItem(qint64 entryId);

    // The addition records of an entry (SPEC.MD 3.14): the time of the creation of the entry and of every "+". Returns the new
    // id, or -1 on failure
    qint64 insertEntryRecord(qint64 entryId, qint64 addedAt);
    // The times of the records of the entry in the order in which they were added (oldest first)
    QList<qint64> entryRecordTimes(qint64 entryId) const;
    // Deletes the last record of the entry; succeeds when there is none (migrated and Phase 1 entries have none)
    bool removeLastEntryRecord(qint64 entryId);

    // Guests. Returns the new id, or -1 on failure
    qint64 insertGuest(const Guest &guest);
    std::optional<Guest> guest(qint64 id) const;
    // All the guests by id
    QList<Guest> guests() const;
    bool updateGuest(const Guest &guest);
    // Fails for a guest that a session or a check refers to
    bool removeGuest(qint64 id);
    // The implicit guest: the first one
    std::optional<Guest> firstGuest() const;
    // The default name of a guest in the language of the application (the stored setting, else the system language)
    QString defaultGuestName() const;

    // Sessions (by id). Returns the new id, or -1 on failure
    qint64 insertSession(const Session &session);
    std::optional<Session> session(qint64 id) const;
    QList<Session> sessions() const;
    // The closed sessions, newest first (by date, then by id)
    QList<Session> closedSessions() const;
    bool updateSession(const Session &session);
    // Deletes the session with its checks and their entries (cascade)
    bool removeSession(qint64 id);
    // The session that is not closed (there is exactly one after open())
    std::optional<Session> currentSession() const;
    // Creates the guest (if there is none) and a session in the New state with one check of type Unknown when no
    // session is open. Called by open(), so there is always a current session. On the first start after the upgrade
    // from Phase 1 the old entries become the standard check of an Active session named by the date of the upgrade.
    // Runs inside the open transaction, if there is one.
    bool ensureCurrentSession();

    // Checks of guests. Returns the new id, or -1 on failure
    qint64 insertGuestCheck(const Check &check);
    std::optional<Check> guestCheck(qint64 id) const;
    // The check of the guest in the session (the guest has one check per session in this version)
    std::optional<Check> guestCheckOf(qint64 sessionId, qint64 guestId) const;
    // The check of the guest of the current session
    std::optional<Check> currentCheck() const;
    // Writes the type and the average beer consumption time (the primary entry is changed by setPrimaryEntry, the entries by
    // the entry methods)
    bool updateGuestCheck(const Check &check);
    // Writes the average beer consumption time of a beer check and the time of this override (SPEC.MD 3.14)
    bool setCheckAverage(qint64 checkId, double minutes, qint64 editedAt);
    // Writes only the counter of the primary entry of a beer check (every counted beer is stored at once)
    bool setBeerCount(qint64 checkId, int count);
    // The configured item of the primary entry of the last beer check of the guest (the one with the highest id that has a
    // primary entry), or nothing when the guest never had one or that item was deleted.
    std::optional<Item> lastBeer(qint64 guestId) const;

    // The records of the primary entry of a beer check, which are the beer history of the check (SPEC.MD 3.14). Returns the new
    // id, or -1 on failure (also when the check has no primary entry)
    qint64 insertBeerRecord(const BeerRecord &record);
    // The times of the records of the primary entry in the order in which they were added (oldest first)
    QList<qint64> beerRecordTimes(qint64 checkId) const;
    // Deletes the last record of the primary entry; succeeds when there is none (a Phase 2 check has beers without records)
    bool removeLastBeerRecord(qint64 checkId);

    // Locations (by id). Returns the new id, or -1 on failure
    QList<Location> locations() const;
    qint64 insertLocation(const QString &name);
    bool updateLocation(const Location &location);
    // Deletes only the location: the sessions keep its name as their text
    bool removeLocation(qint64 id);

    // Key / value settings
    std::optional<QString> setting(const QString &key) const;
    bool setSetting(const QString &key, const QString &value);
    // The Options entity: read from the settings and written back to them (DatabaseMapping::optionsFromRows / optionsToRows)
    Options options() const;
    bool setOptions(const Options &options);

    // Groups several writes into one atomic change (no nesting)
    bool beginTransaction();
    bool commitTransaction();
    void rollbackTransaction();

private:
    bool migrate();
    // The id of the primary entry of the check, -1 when there is none
    qint64 primaryEntryId(qint64 checkId) const;
    // Appends the entry to the check without checking the rules of the type of the check
    qint64 insertEntryRow(qint64 checkId, const Entry &entry);
    bool execute(const QString &sql) const;
    bool fail(const QString &message) const;
    // The number of rows a query selects (-1 on failure); the query has one value
    int count(const QString &sql) const;

    QString m_path;
    QString m_connectionName;
    mutable QString m_lastError;
    bool m_inTransaction = false;
};

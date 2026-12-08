// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "beerrecord.h"
#include "check.h"
#include "entry.h"
#include "session.h"

#include <QList>
#include <QSqlQuery>
#include <QString>

#include <optional>

// SQLite storage: the connection, the migrations, the transactions and the generic statements the repositories are built on
// (the configuration entities: Repositories), and the SQL of the runtime entities (sessions, checks and entries; they move
// to repositories later). Every write is committed immediately unless a transaction is active. The schema is versioned with
// PRAGMA user_version.
class Database
{
public:
    explicit Database(const QString &path);
    ~Database();

    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    // <AppDataLocation>/pivnicek.db
    static QString defaultPath();
    // The path of a database that lives only in memory (it is gone when the connection closes)
    static QString memoryPath();
    // Latest schema version this build understands
    static int latestSchemaVersion();

    // Creates the directory and the file if needed (not for memoryPath()), opens the database and migrates the schema.
    bool open();
    bool isOpen() const;
    QString path() const { return m_path; }
    QString lastError() const { return m_lastError; }
    int schemaVersion() const;

    // The generic statements of the repositories; the SQL itself comes from DatabaseMapping. A failure is recorded in
    // lastError() and logged.
    // A query prepared on this connection (prepare() returns an invalid query when the database is not open)
    QSqlQuery prepare(const QString &sql) const;
    // Executes the prepared query
    bool run(QSqlQuery &query) const;
    // Executes an insert and returns the id of the new row, or -1 on failure
    qint64 runInsert(QSqlQuery &query) const;
    // Executes an update or a delete that has to change exactly one row; `what` names the row in the error ("Guest 3")
    bool runChange(QSqlQuery &query, const QString &what) const;
    // Records and logs a failure; always returns false
    bool fail(const QString &message) const;

    // The entries of a check in row order, with their addition times
    QList<Entry> checkEntries(qint64 checkId) const;
    // The number of entries (rows) of a check, -1 on failure
    int checkEntryCount(qint64 checkId) const;
    // The sum of the counters of all entries of a check, -1 on failure
    int checkCounterTotal(qint64 checkId) const;
    // The rules of a beer check for an entry (SPEC.MD 3.8): only the categories beer, wine and drink and one entry per item.
    // True for an entry of another check; false (recorded in lastError()) when the entry breaks a rule. `exceptEntryId` is the
    // entry that is being changed (it does not count as a duplicate of itself).
    bool acceptsEntry(const std::optional<Check> &check, const Entry &entry, qint64 exceptEntryId = -1) const;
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
    // The id of the configured item of the primary entry of the last beer check of the guest (the one with the highest id that
    // has a primary entry), or nothing when the guest never had one or that item was deleted.
    std::optional<qint64> lastBeerItemId(qint64 guestId) const;

    // The records of the primary entry of a beer check, which are the beer history of the check (SPEC.MD 3.14). Returns the new
    // id, or -1 on failure (also when the check has no primary entry)
    qint64 insertBeerRecord(const BeerRecord &record);
    // The times of the records of the primary entry in the order in which they were added (oldest first)
    QList<qint64> beerRecordTimes(qint64 checkId) const;
    // Deletes the last record of the primary entry; succeeds when there is none (a Phase 2 check has beers without records)
    bool removeLastBeerRecord(qint64 checkId);

    // Groups several writes into one atomic change (no nesting)
    bool beginTransaction();
    bool commitTransaction();
    void rollbackTransaction();
    bool inTransaction() const { return m_inTransaction; }

private:
    bool migrate();
    // The id of the primary entry of the check, -1 when there is none
    qint64 primaryEntryId(qint64 checkId) const;
    // Appends the entry to the check without checking the rules of the type of the check
    qint64 insertEntryRow(qint64 checkId, const Entry &entry);
    bool execute(const QString &sql) const;
    // The id of the first guest, which is created (named in the language of the application) when there is none
    qint64 ensureGuestId();
    // The number of rows a query selects (-1 on failure); the query has one value
    int count(const QString &sql) const;

    QString m_path;
    QString m_connectionName;
    mutable QString m_lastError;
    bool m_inTransaction = false;
};

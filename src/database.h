// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "beerrecord.h"
#include "guest.h"
#include "guestcheck.h"
#include "item.h"
#include "location.h"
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
    QList<MenuItemData> menuItems() const;
    std::optional<MenuItemData> menuItem(qint64 id) const;
    // Returns the new id, or -1 on failure
    qint64 insertMenuItem(const MenuItemData &item);
    bool updateMenuItem(const MenuItemData &item);
    // Check entries created from the item keep their snapshot but lose the reference to the item.
    bool removeMenuItem(qint64 id);

    // The entries of a (standard) check, in row order
    QList<CheckEntryData> checkEntries(qint64 checkId) const;
    // The number of entries (rows) of a check, -1 on failure
    int checkEntryCount(qint64 checkId) const;
    // Appends an entry at the end of the check. Returns the new id, or -1 on failure
    qint64 insertCheckEntry(qint64 checkId, const CheckEntryData &entry);
    bool setCheckEntryCount(qint64 id, int count);
    bool removeCheckEntry(qint64 id);

    // Guests. Returns the new id, or -1 on failure
    qint64 insertGuest(const Guest &guest);
    std::optional<Guest> guest(qint64 id) const;
    bool updateGuest(const Guest &guest);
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
    qint64 insertGuestCheck(const GuestCheck &check);
    std::optional<GuestCheck> guestCheck(qint64 id) const;
    // The check of the guest in the session (the guest has one check per session in this version)
    std::optional<GuestCheck> guestCheckOf(qint64 sessionId, qint64 guestId) const;
    // The check of the guest of the current session
    std::optional<GuestCheck> currentCheck() const;
    // Writes the type, the beer and the beer counter
    bool updateGuestCheck(const GuestCheck &check);
    // Writes only the beer counter of a beer check (every counted beer is stored at once)
    bool setBeerCount(qint64 checkId, int count);
    // The configured item of the last beer check of the guest (the one with the highest id that has a beer), or
    // nothing when the guest never had one or that item was deleted.
    std::optional<MenuItemData> lastBeer(qint64 guestId) const;

    // Beer records of a beer check (SPEC.MD 3.14). Returns the new id, or -1 on failure
    qint64 insertBeerRecord(const BeerRecord &record);
    // The times of the records of the check in the order in which they were added (oldest first)
    QList<qint64> beerRecordTimes(qint64 checkId) const;
    // Deletes the last record of the check; succeeds when there is none (a Phase 2 check has beers without records)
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

    // Groups several writes into one atomic change (no nesting)
    bool beginTransaction();
    bool commitTransaction();
    void rollbackTransaction();

private:
    bool migrate();
    bool execute(const QString &sql) const;
    bool fail(const QString &message) const;
    // The number of rows a query selects (-1 on failure); the query has one value
    int count(const QString &sql) const;

    QString m_path;
    QString m_connectionName;
    mutable QString m_lastError;
    bool m_inTransaction = false;
};

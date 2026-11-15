// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "item.h"

#include <QList>
#include <QString>

#include <optional>

// SQLite storage of the configured items, the current check and the settings.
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

    // The check, in row order
    QList<CheckEntryData> checkEntries() const;
    // Appends a row at the end. Returns the new id, or -1 on failure
    qint64 insertCheckEntry(const CheckEntryData &entry);
    bool setCheckEntryCount(qint64 id, int count);
    bool removeCheckEntry(qint64 id);
    bool clearCheck();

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

    QString m_path;
    QString m_connectionName;
    mutable QString m_lastError;
};

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"

#include <QDir>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>
#include <QtLogging>

namespace {

// Schema migrations. Entry i contains the statements that upgrade the schema from version i to i + 1.
// Never edit an existing entry; add a new one instead (and the database keeps working after an app update).
const QList<QStringList> &migrations()
{
    static const QList<QStringList> steps = {
        // 0 -> 1: initial schema
        {
            QStringLiteral(
                "CREATE TABLE menu_item ("
                "    id        INTEGER PRIMARY KEY AUTOINCREMENT,"
                "    category  INTEGER NOT NULL,"   // 0 beer, 1 drink, 2 food
                "    name      TEXT    NOT NULL,"
                "    price     REAL,"               // NULL = empty
                "    volume_ml INTEGER,"            // NULL for food
                "    alcohol   REAL"                // percent, NULL for food
                ")"),
            QStringLiteral(
                "CREATE TABLE check_entry ("
                "    id           INTEGER PRIMARY KEY AUTOINCREMENT,"
                "    menu_item_id INTEGER REFERENCES menu_item(id) ON DELETE SET NULL,"
                "    category     INTEGER NOT NULL,"  // snapshot of the item at the time of adding
                "    name         TEXT    NOT NULL,"
                "    price        REAL,"
                "    volume_ml    INTEGER,"
                "    alcohol      REAL,"
                "    count        INTEGER NOT NULL DEFAULT 1,"
                "    position     INTEGER NOT NULL"   // row order on the check
                ")"),
            QStringLiteral("CREATE INDEX check_entry_position ON check_entry(position)"),
        },
        // 1 -> 2: key / value settings ('menu_seeded' now; 'theme' and 'language' later)
        {
            QStringLiteral("CREATE TABLE setting (key TEXT PRIMARY KEY, value TEXT NOT NULL)"),
        },
    };
    return steps;
}

QSqlDatabase connection(const QString &name)
{
    return QSqlDatabase::database(name, false);
}

template<typename T>
QVariant toSql(const std::optional<T> &value)
{
    // A typed null, so that SQLite stores NULL
    return value ? QVariant::fromValue(*value) : QVariant(QMetaType::fromType<T>());
}

std::optional<double> optionalDouble(const QVariant &value)
{
    return value.isNull() ? std::nullopt : std::optional<double>(value.toDouble());
}

std::optional<int> optionalInt(const QVariant &value)
{
    return value.isNull() ? std::nullopt : std::optional<int>(value.toInt());
}

// Reads category, name, price, volume_ml, alcohol starting at column "first".
MenuItemData readItem(const QSqlQuery &query, int first)
{
    MenuItemData item;
    item.category = static_cast<ItemCategory::Value>(query.value(first).toInt());
    item.name = query.value(first + 1).toString();
    item.price = optionalDouble(query.value(first + 2));
    item.volumeMl = optionalInt(query.value(first + 3));
    item.alcohol = optionalDouble(query.value(first + 4));
    return item;
}

} // namespace

Database::Database(const QString &path)
    : m_path(path)
    , m_connectionName(QStringLiteral("pivnicek-") + QUuid::createUuid().toString(QUuid::WithoutBraces))
{
}

Database::~Database()
{
    {
        QSqlDatabase db = connection(m_connectionName);
        if (db.isValid())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

QString Database::defaultPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/pivnicek.db");
}

int Database::latestSchemaVersion()
{
    return static_cast<int>(migrations().size());
}

bool Database::open()
{
    if (isOpen())
        return true;

    if (!QDir().mkpath(QFileInfo(m_path).absolutePath()))
        return fail(QStringLiteral("Cannot create directory for %1").arg(m_path));

    QSqlDatabase db = QSqlDatabase::contains(m_connectionName)
        ? QSqlDatabase::database(m_connectionName, false)
        : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(m_path);
    if (!db.open())
        return fail(db.lastError().text());

    if (!execute(QStringLiteral("PRAGMA foreign_keys = ON")) || !migrate()) {
        db.close();
        return false;
    }
    return true;
}

bool Database::isOpen() const
{
    return connection(m_connectionName).isOpen();
}

int Database::schemaVersion() const
{
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(QStringLiteral("PRAGMA user_version")) || !query.next())
        return -1;
    return query.value(0).toInt();
}

bool Database::migrate()
{
    const int current = schemaVersion();
    if (current < 0)
        return fail(QStringLiteral("Cannot read the schema version"));
    if (current > latestSchemaVersion())
        return fail(QStringLiteral("The database has schema version %1, this application supports up to %2")
                        .arg(current).arg(latestSchemaVersion()));

    QSqlDatabase db = connection(m_connectionName);
    for (int version = current; version < latestSchemaVersion(); ++version) {
        if (!db.transaction())
            return fail(db.lastError().text());
        bool ok = true;
        for (const QString &statement : migrations().at(version)) {
            ok = execute(statement);
            if (!ok)
                break;
        }
        // PRAGMA does not accept bound values
        ok = ok && execute(QStringLiteral("PRAGMA user_version = %1").arg(version + 1));
        if (!ok) {
            db.rollback();
            return false;
        }
        if (!db.commit())
            return fail(db.lastError().text());
    }
    return true;
}

bool Database::beginTransaction()
{
    QSqlDatabase db = connection(m_connectionName);
    return db.transaction() || fail(db.lastError().text());
}

bool Database::commitTransaction()
{
    QSqlDatabase db = connection(m_connectionName);
    return db.commit() || fail(db.lastError().text());
}

void Database::rollbackTransaction()
{
    connection(m_connectionName).rollback();
}

std::optional<QString> Database::setting(const QString &key) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("SELECT value FROM setting WHERE key = ?"));
    query.addBindValue(key);
    if (!query.exec()) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    return query.value(0).toString();
}

bool Database::setSetting(const QString &key, const QString &value)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("INSERT OR REPLACE INTO setting (key, value) VALUES (?, ?)"));
    query.addBindValue(key);
    query.addBindValue(value);
    if (!query.exec())
        return fail(query.lastError().text());
    return true;
}

bool Database::execute(const QString &sql) const
{
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(sql))
        return fail(query.lastError().text());
    return true;
}

bool Database::fail(const QString &message) const
{
    m_lastError = message;
    qWarning("Database: %s", qPrintable(message));
    return false;
}

QList<MenuItemData> Database::menuItems() const
{
    QList<MenuItemData> items;
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(QStringLiteral("SELECT id, category, name, price, volume_ml, alcohol FROM menu_item ORDER BY id"))) {
        fail(query.lastError().text());
        return items;
    }
    while (query.next()) {
        MenuItemData item = readItem(query, 1);
        item.id = query.value(0).toLongLong();
        items.append(item);
    }
    return items;
}

std::optional<MenuItemData> Database::menuItem(qint64 id) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("SELECT id, category, name, price, volume_ml, alcohol FROM menu_item WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    MenuItemData item = readItem(query, 1);
    item.id = query.value(0).toLongLong();
    return item;
}

qint64 Database::insertMenuItem(const MenuItemData &item)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral(
        "INSERT INTO menu_item (category, name, price, volume_ml, alcohol) VALUES (?, ?, ?, ?, ?)"));
    query.addBindValue(static_cast<int>(item.category));
    query.addBindValue(item.name);
    query.addBindValue(toSql(item.price));
    query.addBindValue(toSql(item.volumeMl));
    query.addBindValue(toSql(item.alcohol));
    if (!query.exec()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.lastInsertId().toLongLong();
}

bool Database::updateMenuItem(const MenuItemData &item)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral(
        "UPDATE menu_item SET category = ?, name = ?, price = ?, volume_ml = ?, alcohol = ? WHERE id = ?"));
    query.addBindValue(static_cast<int>(item.category));
    query.addBindValue(item.name);
    query.addBindValue(toSql(item.price));
    query.addBindValue(toSql(item.volumeMl));
    query.addBindValue(toSql(item.alcohol));
    query.addBindValue(item.id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Menu item %1 does not exist").arg(item.id));
    return true;
}

bool Database::removeMenuItem(qint64 id)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("DELETE FROM menu_item WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Menu item %1 does not exist").arg(id));
    return true;
}

QList<CheckEntryData> Database::checkEntries() const
{
    QList<CheckEntryData> entries;
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(QStringLiteral(
            "SELECT id, count, menu_item_id, category, name, price, volume_ml, alcohol "
            "FROM check_entry ORDER BY position"))) {
        fail(query.lastError().text());
        return entries;
    }
    while (query.next()) {
        CheckEntryData entry;
        entry.id = query.value(0).toLongLong();
        entry.count = query.value(1).toInt();
        entry.item = readItem(query, 3);
        entry.item.id = query.value(2).isNull() ? -1 : query.value(2).toLongLong();
        entries.append(entry);
    }
    return entries;
}

qint64 Database::insertCheckEntry(const CheckEntryData &entry)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral(
        "INSERT INTO check_entry (menu_item_id, category, name, price, volume_ml, alcohol, count, position) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, (SELECT COALESCE(MAX(position), 0) + 1 FROM check_entry))"));
    query.addBindValue(entry.item.id < 0 ? QVariant(QMetaType::fromType<qint64>()) : QVariant(entry.item.id));
    query.addBindValue(static_cast<int>(entry.item.category));
    query.addBindValue(entry.item.name);
    query.addBindValue(toSql(entry.item.price));
    query.addBindValue(toSql(entry.item.volumeMl));
    query.addBindValue(toSql(entry.item.alcohol));
    query.addBindValue(entry.count);
    if (!query.exec()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.lastInsertId().toLongLong();
}

bool Database::setCheckEntryCount(qint64 id, int count)
{
    if (count < 0)
        return fail(QStringLiteral("The counter cannot be negative"));
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("UPDATE check_entry SET count = ? WHERE id = ?"));
    query.addBindValue(count);
    query.addBindValue(id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Check entry %1 does not exist").arg(id));
    return true;
}

bool Database::removeCheckEntry(qint64 id)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("DELETE FROM check_entry WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Check entry %1 does not exist").arg(id));
    return true;
}

bool Database::clearCheck()
{
    return execute(QStringLiteral("DELETE FROM check_entry"));
}

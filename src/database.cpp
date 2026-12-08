// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"

#include "appsettings.h"
#include "databasemapping.h"

#include <QDate>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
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
                "    category  INTEGER NOT NULL,"   // 0 beer, 1 drink, 2 food, 3 wine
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
        // 2 -> 3: guests, sessions and checks. The old entries have no check yet (check_id is NULL); the first start
        // of this version (Database::ensureCurrentSession) puts them on the standard check of an active session.
        {
            QStringLiteral(
                "CREATE TABLE guest ("
                "    id        INTEGER PRIMARY KEY AUTOINCREMENT,"
                "    name      TEXT    NOT NULL,"
                "    age       INTEGER,"                  // NULL = not set
                "    gender    INTEGER NOT NULL DEFAULT 0," // 0 not specified, 1 male, 2 female, 3 other
                "    weight_kg REAL"                      // NULL = not set
                ")"),
            QStringLiteral(
                "CREATE TABLE session ("
                "    id         INTEGER PRIMARY KEY AUTOINCREMENT,"
                "    name       TEXT,"
                "    date       TEXT,"                   // yyyy-mm-dd
                "    address    TEXT,"
                "    state      INTEGER NOT NULL,"       // 0 new, 1 active, 2 closed
                "    guest_id   INTEGER NOT NULL REFERENCES guest(id),"
                "    started_at TEXT,"                   // ISO 8601
                "    closed_at  TEXT"
                ")"),
            QStringLiteral(
                "CREATE TABLE guest_check ("
                "    id           INTEGER PRIMARY KEY AUTOINCREMENT,"
                "    session_id   INTEGER NOT NULL REFERENCES session(id) ON DELETE CASCADE,"
                "    guest_id     INTEGER NOT NULL REFERENCES guest(id),"
                "    type         INTEGER NOT NULL DEFAULT 0,"   // 0 unknown, 1 standard, 2 beer
                // beer check: the chosen beer (a snapshot; the name is NULL until a beer is chosen)
                "    menu_item_id INTEGER REFERENCES menu_item(id) ON DELETE SET NULL,"
                "    category     INTEGER,"
                "    name         TEXT,"
                "    price        REAL,"
                "    volume_ml    INTEGER,"
                "    alcohol      REAL,"
                "    beer_count   INTEGER NOT NULL DEFAULT 0"
                ")"),
            QStringLiteral("CREATE INDEX guest_check_session ON guest_check(session_id)"),
            QStringLiteral("ALTER TABLE check_entry ADD COLUMN check_id INTEGER REFERENCES guest_check(id) ON DELETE CASCADE"),
            QStringLiteral("CREATE INDEX check_entry_check ON check_entry(check_id)"),
        },
        // 3 -> 4: locations (SPEC.MD 3.12). session.address stays and holds the text of the location.
        {
            QStringLiteral("CREATE TABLE location (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL)"),
        },
        // 4 -> 5: the new guest fields (SPEC.MD 3.13). The old rows are brought into the new ranges: a value that is
        // empty or out of its range gets the default, the gender "not specified" and "other" become male. The
        // literals are the Guest::default... values at the time of this migration; they must not follow later changes.
        {
            QStringLiteral("ALTER TABLE guest ADD COLUMN height_cm INTEGER"),
            QStringLiteral("ALTER TABLE guest ADD COLUMN avg_beer_minutes REAL"),
            QStringLiteral("ALTER TABLE guest ADD COLUMN avg_edited_at INTEGER"),
            QStringLiteral("ALTER TABLE guest ADD COLUMN beer_grace_minutes INTEGER"),
            QStringLiteral("UPDATE guest SET gender = 1 WHERE gender NOT IN (1, 2)"),
            QStringLiteral("UPDATE guest SET age = 35 WHERE age IS NULL OR age < 18 OR age > 100"),
            QStringLiteral("UPDATE guest SET weight_kg = 75 WHERE weight_kg IS NULL OR weight_kg < 40 OR weight_kg > 400"),
            QStringLiteral("UPDATE guest SET height_cm = 180, avg_beer_minutes = 30, beer_grace_minutes = 10"),
        },
        // 5 -> 6: the beer history (SPEC.MD 3.14). Existing beer checks get no records.
        {
            QStringLiteral(
                "CREATE TABLE beer_record ("
                "    id       INTEGER PRIMARY KEY AUTOINCREMENT,"
                "    check_id INTEGER NOT NULL REFERENCES guest_check(id) ON DELETE CASCADE,"
                "    added_at INTEGER NOT NULL"   // milliseconds since the epoch, UTC
                ")"),
            QStringLiteral("CREATE INDEX beer_record_check ON beer_record(check_id)"),
        },
        // 6 -> 7: the sobriety threshold of the guest (SPEC.MD 3.19). The literal is Guest::defaultSobrietyThreshold
        // at the time of this migration; it must not follow later changes.
        {
            QStringLiteral("ALTER TABLE guest ADD COLUMN sobriety_threshold REAL"),
            QStringLiteral("UPDATE guest SET sobriety_threshold = 0.3"),
        },
        // 7 -> 8: the average beer consumption time belongs to the beer check (SPEC.MD 3.14, Q37). An existing beer
        // check gets the values its guest has now; the other checks have none (the check copies them when it becomes
        // a beer check). The guest columns stay (avg_edited_at is no longer used).
        {
            QStringLiteral("ALTER TABLE guest_check ADD COLUMN avg_beer_minutes REAL"),
            QStringLiteral("ALTER TABLE guest_check ADD COLUMN avg_edited_at INTEGER"),
            QStringLiteral(
                "UPDATE guest_check SET "
                "avg_beer_minutes = (SELECT guest.avg_beer_minutes FROM guest WHERE guest.id = guest_check.guest_id), "
                "avg_edited_at = (SELECT guest.avg_edited_at FROM guest WHERE guest.id = guest_check.guest_id) "
                "WHERE type = 2"),
        },
        // 8 -> 9: every entry has a history of additions and the beer check is a list of entries (SPEC.MD 3.8, 3.14, Phase 4).
        // The beer of a beer check becomes its primary entry (with its counter) and its beer records become the records of that
        // entry. The old columns of guest_check (name ... beer_count) and the table beer_record stay, unused: columns and
        // tables are never dropped. The entries of the other checks have no records (their times are not known).
        {
            QStringLiteral(
                "CREATE TABLE entry_record ("
                "    id       INTEGER PRIMARY KEY AUTOINCREMENT,"
                "    entry_id INTEGER NOT NULL REFERENCES check_entry(id) ON DELETE CASCADE,"
                "    added_at INTEGER NOT NULL"   // milliseconds since the epoch, UTC
                ")"),
            QStringLiteral("CREATE INDEX entry_record_entry ON entry_record(entry_id)"),
            QStringLiteral("ALTER TABLE guest_check ADD COLUMN primary_entry_id INTEGER"),
            QStringLiteral(
                "INSERT INTO check_entry (check_id, menu_item_id, category, name, price, volume_ml, alcohol, count, position) "
                "SELECT id, menu_item_id, COALESCE(category, 0), name, price, volume_ml, alcohol, beer_count, "
                "(SELECT COALESCE(MAX(position), 0) + 1 FROM check_entry WHERE check_entry.check_id = guest_check.id) "
                "FROM guest_check WHERE type = 2 AND name IS NOT NULL ORDER BY id"),
            // The entries made above are the newest ones of their checks
            QStringLiteral(
                "UPDATE guest_check SET primary_entry_id = "
                "(SELECT MAX(id) FROM check_entry WHERE check_entry.check_id = guest_check.id) "
                "WHERE type = 2 AND name IS NOT NULL"),
            QStringLiteral(
                "INSERT INTO entry_record (entry_id, added_at) "
                "SELECT guest_check.primary_entry_id, beer_record.added_at FROM beer_record "
                "JOIN guest_check ON guest_check.id = beer_record.check_id "
                "WHERE guest_check.primary_entry_id IS NOT NULL ORDER BY beer_record.id"),
        },
    };
    return steps;
}

QSqlDatabase connection(const QString &name)
{
    return QSqlDatabase::database(name, false);
}

// A beer check accepts only these categories (SPEC.MD 3.8)
bool isBeerCheckCategory(ItemCategory::Value category)
{
    return category == ItemCategory::Beer || category == ItemCategory::Wine || category == ItemCategory::Drink;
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

    if (!execute(QStringLiteral("PRAGMA foreign_keys = ON")) || !migrate() || !ensureCurrentSession()) {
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
    if (!db.transaction())
        return fail(db.lastError().text());
    m_inTransaction = true;
    return true;
}

bool Database::commitTransaction()
{
    QSqlDatabase db = connection(m_connectionName);
    m_inTransaction = false;
    return db.commit() || fail(db.lastError().text());
}

void Database::rollbackTransaction()
{
    m_inTransaction = false;
    connection(m_connectionName).rollback();
}

std::optional<QString> Database::setting(const QString &key) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::settingSelect());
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
    query.prepare(DatabaseMapping::settingWrite());
    query.addBindValue(key);
    query.addBindValue(value);
    if (!query.exec())
        return fail(query.lastError().text());
    return true;
}

Options Database::options() const
{
    QHash<QString, QString> rows;
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(DatabaseMapping::optionsSelect())) {
        fail(query.lastError().text());
        return DatabaseMapping::optionsFromRows(rows);
    }
    while (query.next())
        rows.insert(query.value(0).toString(), query.value(1).toString());
    return DatabaseMapping::optionsFromRows(rows);
}

bool Database::setOptions(const Options &options)
{
    const bool ownTransaction = !m_inTransaction;
    if (ownTransaction && !beginTransaction())
        return false;
    const bool ok = [&] {
        const QHash<QString, std::optional<QString>> rows = DatabaseMapping::optionsToRows(options);
        for (auto it = rows.cbegin(); it != rows.cend(); ++it) {
            QSqlQuery query(connection(m_connectionName));
            if (it.value()) {
                query.prepare(DatabaseMapping::settingWrite());
                query.addBindValue(it.key());
                query.addBindValue(*it.value());
            } else {
                query.prepare(DatabaseMapping::settingRemove());
                query.addBindValue(it.key());
            }
            if (!query.exec())
                return fail(query.lastError().text());
        }
        return true;
    }();
    if (!ownTransaction)
        return ok;
    if (!ok) {
        rollbackTransaction();
        return false;
    }
    return commitTransaction();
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

int Database::count(const QString &sql) const
{
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(sql) || !query.next()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.value(0).toInt();
}

QList<Item> Database::menuItems() const
{
    QList<Item> items;
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(DatabaseMapping::itemSelect() + QStringLiteral(" ORDER BY id"))) {
        fail(query.lastError().text());
        return items;
    }
    while (query.next())
        items.append(DatabaseMapping::readItem(query));
    return items;
}

std::optional<Item> Database::menuItem(qint64 id) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::itemSelect() + QStringLiteral(" WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    return DatabaseMapping::readItem(query);
}

qint64 Database::insertMenuItem(const Item &item)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::itemInsert());
    DatabaseMapping::bindItem(query, item);
    if (!query.exec()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.lastInsertId().toLongLong();
}

bool Database::updateMenuItem(const Item &item)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::itemUpdate());
    DatabaseMapping::bindItem(query, item);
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

QList<Entry> Database::checkEntries(qint64 checkId) const
{
    QList<Entry> entries;
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::entrySelect() + QStringLiteral(" WHERE check_id = ? ORDER BY position"));
    query.addBindValue(checkId);
    if (!query.exec()) {
        fail(query.lastError().text());
        return entries;
    }
    while (query.next())
        entries.append(DatabaseMapping::readEntry(query));

    // The addition times of all the entries in one query (the entry that has none, as migrated data, keeps an empty list)
    QSqlQuery times(connection(m_connectionName));
    times.prepare(DatabaseMapping::entryTimesSelect());
    times.addBindValue(checkId);
    if (!times.exec()) {
        fail(times.lastError().text());
        return entries;
    }
    QHash<qint64, int> rowOfEntry;
    for (int row = 0; row < entries.size(); ++row)
        rowOfEntry.insert(entries.at(row).id, row);
    while (times.next()) {
        const auto row = rowOfEntry.constFind(times.value(0).toLongLong());
        if (row != rowOfEntry.cend())
            entries[*row].additionTimes.append(times.value(1).toLongLong());
    }
    return entries;
}

int Database::checkEntryCount(qint64 checkId) const
{
    return count(QStringLiteral("SELECT COUNT(*) FROM check_entry WHERE check_id = %1").arg(checkId));
}

int Database::checkCounterTotal(qint64 checkId) const
{
    return count(QStringLiteral("SELECT COALESCE(SUM(count), 0) FROM check_entry WHERE check_id = %1").arg(checkId));
}

qint64 Database::insertEntryRow(qint64 checkId, const Entry &entry)
{
    Entry stored = entry;
    stored.checkId = checkId;
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::entryInsert());
    DatabaseMapping::bindEntry(query, stored);
    if (!query.exec()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.lastInsertId().toLongLong();
}

qint64 Database::insertCheckEntry(qint64 checkId, const Entry &entry)
{
    const std::optional<Check> check = guestCheck(checkId);
    const bool beerCheck = check && check->type == CheckType::Beer;
    if (beerCheck) {
        if (!isBeerCheckCategory(entry.item.category)) {
            fail(QStringLiteral("A beer check accepts only the categories beer, wine and drink"));
            return -1;
        }
        // An item that was deleted has no id any more and cannot be compared
        if (entry.itemId >= 0
            && count(QStringLiteral("SELECT COUNT(*) FROM check_entry WHERE check_id = %1 AND menu_item_id = %2")
                         .arg(checkId).arg(entry.itemId)) != 0) {
            fail(QStringLiteral("The item is on the beer check already"));
            return -1;
        }
    }

    const bool ownTransaction = beerCheck && !m_inTransaction;
    if (ownTransaction && !beginTransaction())
        return -1;
    qint64 id = insertEntryRow(checkId, entry);
    if (id >= 0 && beerCheck && check->primaryEntryId < 0) {
        // The first entry of a beer check is its primary entry
        QSqlQuery query(connection(m_connectionName));
        query.prepare(QStringLiteral("UPDATE guest_check SET primary_entry_id = ? WHERE id = ?"));
        query.addBindValue(id);
        query.addBindValue(checkId);
        if (!query.exec()) {
            fail(query.lastError().text());
            id = -1;
        }
    }
    if (ownTransaction) {
        if (id < 0)
            rollbackTransaction();
        else if (!commitTransaction())
            return -1;
    }
    return id;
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
    query.prepare(QStringLiteral("SELECT check_id FROM check_entry WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (!query.next())
        return fail(QStringLiteral("Check entry %1 does not exist").arg(id));
    const qint64 checkId = query.value(0).isNull() ? -1 : query.value(0).toLongLong();

    const std::optional<Check> check = checkId >= 0 ? guestCheck(checkId) : std::nullopt;
    const bool beerCheck = check && check->type == CheckType::Beer;
    if (beerCheck && checkEntryCount(checkId) <= 1)
        return fail(QStringLiteral("The last entry of a beer check cannot be removed"));

    const bool ownTransaction = beerCheck && !m_inTransaction;
    if (ownTransaction && !beginTransaction())
        return false;
    const bool ok = [&] {
        QSqlQuery remove(connection(m_connectionName));
        remove.prepare(QStringLiteral("DELETE FROM check_entry WHERE id = ?"));
        remove.addBindValue(id);
        if (!remove.exec())
            return fail(remove.lastError().text());
        if (remove.numRowsAffected() != 1)
            return fail(QStringLiteral("Check entry %1 does not exist").arg(id));
        if (!beerCheck || check->primaryEntryId != id)
            return true;
        // Removing the primary entry makes the first entry of the check the primary one
        QSqlQuery next(connection(m_connectionName));
        next.prepare(QStringLiteral(
            "UPDATE guest_check SET primary_entry_id = "
            "(SELECT id FROM check_entry WHERE check_id = ? ORDER BY position, id LIMIT 1) WHERE id = ?"));
        next.addBindValue(checkId);
        next.addBindValue(checkId);
        return next.exec() || fail(next.lastError().text());
    }();
    if (ownTransaction) {
        if (!ok) {
            rollbackTransaction();
            return false;
        }
        return commitTransaction();
    }
    return ok;
}

bool Database::setPrimaryEntry(qint64 checkId, qint64 entryId)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral(
        "UPDATE guest_check SET primary_entry_id = ? WHERE id = ? AND type = ? "
        "AND EXISTS (SELECT 1 FROM check_entry WHERE id = ? AND check_id = ?)"));
    query.addBindValue(entryId);
    query.addBindValue(checkId);
    query.addBindValue(static_cast<int>(CheckType::Beer));
    query.addBindValue(entryId);
    query.addBindValue(checkId);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Entry %1 is not an entry of the beer check %2").arg(entryId).arg(checkId));
    return true;
}

bool Database::forgetEntryItem(qint64 entryId)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("UPDATE check_entry SET menu_item_id = NULL WHERE id = ?"));
    query.addBindValue(entryId);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Check entry %1 does not exist").arg(entryId));
    return true;
}

qint64 Database::insertEntryRecord(qint64 entryId, qint64 addedAt)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::entryTimeInsert());
    query.addBindValue(entryId);
    query.addBindValue(addedAt);
    if (!query.exec()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.lastInsertId().toLongLong();
}

QList<qint64> Database::entryRecordTimes(qint64 entryId) const
{
    QList<qint64> times;
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::entryTimesOfEntrySelect());
    query.addBindValue(entryId);
    if (!query.exec()) {
        fail(query.lastError().text());
        return times;
    }
    while (query.next())
        times.append(query.value(0).toLongLong());
    return times;
}

bool Database::removeLastEntryRecord(qint64 entryId)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::entryLastTimeDelete());
    query.addBindValue(entryId);
    if (!query.exec())
        return fail(query.lastError().text());
    return true;
}

qint64 Database::insertGuest(const Guest &guest)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::guestInsert());
    DatabaseMapping::bindGuest(query, guest);
    if (!query.exec()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.lastInsertId().toLongLong();
}

std::optional<Guest> Database::guest(qint64 id) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::guestSelect() + QStringLiteral(" WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    return DatabaseMapping::readGuest(query);
}

QList<Guest> Database::guests() const
{
    QList<Guest> result;
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(DatabaseMapping::guestSelect() + QStringLiteral(" ORDER BY id"))) {
        fail(query.lastError().text());
        return result;
    }
    while (query.next())
        result.append(DatabaseMapping::readGuest(query));
    return result;
}

bool Database::removeGuest(qint64 id)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("DELETE FROM guest WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Guest %1 does not exist").arg(id));
    return true;
}

std::optional<Guest> Database::firstGuest() const
{
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(DatabaseMapping::guestSelect() + QStringLiteral(" ORDER BY id LIMIT 1"))) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    return DatabaseMapping::readGuest(query);
}

QString Database::defaultGuestName() const
{
    const QString language = AppSettings::resolveLanguage(
        QLocale::system().name(), setting(AppSettings::languageKey()).value_or(QStringLiteral("system")));
    return Guest::defaultName(language);
}

bool Database::updateGuest(const Guest &guest)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::guestUpdate());
    DatabaseMapping::bindGuest(query, guest);
    query.addBindValue(guest.id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Guest %1 does not exist").arg(guest.id));
    return true;
}

qint64 Database::insertSession(const Session &session)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::sessionInsert());
    DatabaseMapping::bindSession(query, session);
    if (!query.exec()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.lastInsertId().toLongLong();
}

std::optional<Session> Database::session(qint64 id) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::sessionSelect() + QStringLiteral(" WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    return DatabaseMapping::readSession(query);
}

QList<Session> Database::sessions() const
{
    QList<Session> result;
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(DatabaseMapping::sessionSelect() + QStringLiteral(" ORDER BY id"))) {
        fail(query.lastError().text());
        return result;
    }
    while (query.next())
        result.append(DatabaseMapping::readSession(query));
    return result;
}

QList<Session> Database::closedSessions() const
{
    QList<Session> result;
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::sessionSelect() + QStringLiteral(" WHERE state = ? ORDER BY date DESC, id DESC"));
    query.addBindValue(static_cast<int>(SessionState::Closed));
    if (!query.exec()) {
        fail(query.lastError().text());
        return result;
    }
    while (query.next())
        result.append(DatabaseMapping::readSession(query));
    return result;
}

bool Database::updateSession(const Session &session)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::sessionUpdate());
    DatabaseMapping::bindSession(query, session);
    query.addBindValue(session.id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Session %1 does not exist").arg(session.id));
    return true;
}

bool Database::removeSession(qint64 id)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("DELETE FROM session WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Session %1 does not exist").arg(id));
    return true;
}

std::optional<Session> Database::currentSession() const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::sessionSelect() + QStringLiteral(" WHERE state <> ? ORDER BY id DESC LIMIT 1"));
    query.addBindValue(static_cast<int>(SessionState::Closed));
    if (!query.exec()) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    return DatabaseMapping::readSession(query);
}

bool Database::ensureCurrentSession()
{
    const int openSessions = count(QStringLiteral("SELECT COUNT(*) FROM session WHERE state <> %1")
                                       .arg(static_cast<int>(SessionState::Closed)));
    if (openSessions < 0)
        return false;
    if (openSessions > 0)
        return true;

    // Entries without a check come from Phase 1; they exist only before the first session was ever created
    const int sessionCount = count(QStringLiteral("SELECT COUNT(*) FROM session"));
    const int oldEntries = sessionCount == 0 ? count(QStringLiteral("SELECT COUNT(*) FROM check_entry WHERE check_id IS NULL")) : 0;
    if (sessionCount < 0 || oldEntries < 0)
        return false;

    const bool ownTransaction = !m_inTransaction;
    if (ownTransaction && !beginTransaction())
        return false;
    const bool ok = [&] {
        qint64 guestId = -1;
        if (const std::optional<Guest> first = firstGuest()) {
            guestId = first->id;
        } else {
            Guest guest;
            guest.name = defaultGuestName();
            guestId = insertGuest(guest);
            if (guestId < 0)
                return false;
        }

        Session session;
        session.guestId = guestId;
        Check check;
        check.guestId = guestId;
        if (oldEntries > 0) {
            session.start(CheckType::Standard, QDateTime::currentDateTime());
            check.type = CheckType::Standard;
        }
        session.id = insertSession(session);
        if (session.id < 0)
            return false;
        check.sessionId = session.id;
        check.id = insertGuestCheck(check);
        if (check.id < 0)
            return false;

        if (oldEntries > 0) {
            QSqlQuery query(connection(m_connectionName));
            query.prepare(QStringLiteral("UPDATE check_entry SET check_id = ? WHERE check_id IS NULL"));
            query.addBindValue(check.id);
            if (!query.exec())
                return fail(query.lastError().text());
        }
        return true;
    }();
    if (!ownTransaction)
        return ok;
    if (!ok) {
        rollbackTransaction();
        return false;
    }
    return commitTransaction();
}

qint64 Database::insertGuestCheck(const Check &check)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::checkInsert());
    DatabaseMapping::bindCheck(query, check);
    if (!query.exec()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.lastInsertId().toLongLong();
}

std::optional<Check> Database::guestCheck(qint64 id) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::checkSelect() + QStringLiteral(" WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    return DatabaseMapping::readCheck(query);
}

std::optional<Check> Database::guestCheckOf(qint64 sessionId, qint64 guestId) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::checkSelect() + QStringLiteral(" WHERE session_id = ? AND guest_id = ? ORDER BY id LIMIT 1"));
    query.addBindValue(sessionId);
    query.addBindValue(guestId);
    if (!query.exec()) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    if (!query.next())
        return std::nullopt;
    return DatabaseMapping::readCheck(query);
}

std::optional<Check> Database::currentCheck() const
{
    const std::optional<Session> current = currentSession();
    return current ? guestCheckOf(current->id, current->guestId) : std::nullopt;
}

bool Database::updateGuestCheck(const Check &check)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::checkUpdate());
    DatabaseMapping::bindCheckUpdate(query, check);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Check %1 does not exist").arg(check.id));
    return true;
}

qint64 Database::primaryEntryId(qint64 checkId) const
{
    const std::optional<Check> check = guestCheck(checkId);
    return check ? check->primaryEntryId : -1;
}

bool Database::setCheckAverage(qint64 checkId, double minutes, qint64 editedAt)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("UPDATE guest_check SET avg_beer_minutes = ?, avg_edited_at = ? WHERE id = ? AND type = ?"));
    query.addBindValue(minutes);
    query.addBindValue(editedAt);
    query.addBindValue(checkId);
    query.addBindValue(static_cast<int>(CheckType::Beer));
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Check %1 is not a beer check").arg(checkId));
    return true;
}

bool Database::setBeerCount(qint64 checkId, int count)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral(
        "UPDATE check_entry SET count = ? WHERE id = (SELECT primary_entry_id FROM guest_check WHERE id = ? AND type = ?)"));
    query.addBindValue(count);
    query.addBindValue(checkId);
    query.addBindValue(static_cast<int>(CheckType::Beer));
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Check %1 is not a beer check").arg(checkId));
    return true;
}

qint64 Database::insertBeerRecord(const BeerRecord &record)
{
    const qint64 entryId = primaryEntryId(record.checkId);
    if (entryId < 0) {
        fail(QStringLiteral("Check %1 has no primary entry").arg(record.checkId));
        return -1;
    }
    return insertEntryRecord(entryId, record.addedAt);
}

QList<qint64> Database::beerRecordTimes(qint64 checkId) const
{
    const qint64 entryId = primaryEntryId(checkId);
    return entryId < 0 ? QList<qint64>() : entryRecordTimes(entryId);
}

bool Database::removeLastBeerRecord(qint64 checkId)
{
    const qint64 entryId = primaryEntryId(checkId);
    return entryId < 0 || removeLastEntryRecord(entryId);
}

QList<Location> Database::locations() const
{
    QList<Location> result;
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(DatabaseMapping::locationSelect() + QStringLiteral(" ORDER BY id"))) {
        fail(query.lastError().text());
        return result;
    }
    while (query.next())
        result.append(DatabaseMapping::readLocation(query));
    return result;
}

qint64 Database::insertLocation(const QString &name)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::locationInsert());
    DatabaseMapping::bindLocation(query, Location{-1, name});
    if (!query.exec()) {
        fail(query.lastError().text());
        return -1;
    }
    return query.lastInsertId().toLongLong();
}

bool Database::updateLocation(const Location &location)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(DatabaseMapping::locationUpdate());
    DatabaseMapping::bindLocation(query, location);
    query.addBindValue(location.id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Location %1 does not exist").arg(location.id));
    return true;
}

bool Database::removeLocation(qint64 id)
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral("DELETE FROM location WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec())
        return fail(query.lastError().text());
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("Location %1 does not exist").arg(id));
    return true;
}

std::optional<Item> Database::lastBeer(qint64 guestId) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(QStringLiteral(
        "SELECT e.menu_item_id FROM guest_check g JOIN check_entry e ON e.id = g.primary_entry_id "
        "WHERE g.guest_id = ? AND g.type = ? ORDER BY g.id DESC LIMIT 1"));
    query.addBindValue(guestId);
    query.addBindValue(static_cast<int>(CheckType::Beer));
    if (!query.exec()) {
        fail(query.lastError().text());
        return std::nullopt;
    }
    // The reference is cleared when the item is deleted
    if (!query.next() || query.value(0).isNull())
        return std::nullopt;
    return menuItem(query.value(0).toLongLong());
}

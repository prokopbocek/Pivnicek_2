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

// The schema of version 7, the one of the first release (internal testing, milestone 35b). A new database is created with it;
// the databases of the earlier versions (1-6, never released) are not supported. Never edit it: later changes are migrations.
constexpr int baselineVersion = 7;

const QStringList &baselineSchema()
{
    static const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE menu_item ("
            "    id        INTEGER PRIMARY KEY AUTOINCREMENT,"
            "    category  INTEGER NOT NULL,"   // 0 beer, 1 drink, 2 food, 3 wine
            "    name      TEXT    NOT NULL,"
            "    price     REAL,"               // NULL = empty
            "    volume_ml INTEGER,"            // NULL for food
            "    alcohol   REAL"                // percent, NULL for food
            ")"),
        QStringLiteral("CREATE TABLE setting (key TEXT PRIMARY KEY, value TEXT NOT NULL)"),
        QStringLiteral(
            "CREATE TABLE guest ("
            "    id                 INTEGER PRIMARY KEY AUTOINCREMENT,"
            "    name               TEXT    NOT NULL,"
            "    age                INTEGER,"                    // NULL = not set
            "    gender             INTEGER NOT NULL DEFAULT 0," // 1 male, 2 female
            "    weight_kg          REAL,"                       // NULL = not set
            "    height_cm          INTEGER,"
            "    avg_beer_minutes   REAL,"
            "    avg_edited_at      INTEGER,"
            "    beer_grace_minutes INTEGER,"
            "    sobriety_threshold REAL"
            ")"),
        QStringLiteral(
            "CREATE TABLE session ("
            "    id         INTEGER PRIMARY KEY AUTOINCREMENT,"
            "    name       TEXT,"
            "    date       TEXT,"                   // yyyy-mm-dd
            "    address    TEXT,"                   // the text of the location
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
            "    position     INTEGER NOT NULL,"  // row order on the check
            "    check_id     INTEGER REFERENCES guest_check(id) ON DELETE CASCADE"
            ")"),
        QStringLiteral("CREATE INDEX check_entry_position ON check_entry(position)"),
        QStringLiteral("CREATE INDEX check_entry_check ON check_entry(check_id)"),
        QStringLiteral("CREATE TABLE location (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL)"),
        QStringLiteral(
            "CREATE TABLE beer_record ("
            "    id       INTEGER PRIMARY KEY AUTOINCREMENT,"
            "    check_id INTEGER NOT NULL REFERENCES guest_check(id) ON DELETE CASCADE,"
            "    added_at INTEGER NOT NULL"   // milliseconds since the epoch, UTC
            ")"),
        QStringLiteral("CREATE INDEX beer_record_check ON beer_record(check_id)"),
    };
    return statements;
}

// Schema migrations after the baseline. Entry i contains the statements that upgrade the schema from version
// baselineVersion + i to baselineVersion + i + 1.
// Never edit an existing entry; add a new one instead (and the database keeps working after an app update).
const QList<QStringList> &migrations()
{
    static const QList<QStringList> steps = {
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

QString Database::memoryPath()
{
    return QStringLiteral(":memory:");
}

int Database::latestSchemaVersion()
{
    return baselineVersion + static_cast<int>(migrations().size());
}

bool Database::open()
{
    if (isOpen())
        return true;

    if (m_path != memoryPath() && !QDir().mkpath(QFileInfo(m_path).absolutePath()))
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
    int current = schemaVersion();
    if (current < 0)
        return fail(QStringLiteral("Cannot read the schema version"));
    if (current > latestSchemaVersion())
        return fail(QStringLiteral("The database has schema version %1, this application supports up to %2")
                        .arg(current).arg(latestSchemaVersion()));
    if (current > 0 && current < baselineVersion)
        return fail(QStringLiteral("The database has schema version %1, this application supports from %2 up to %3")
                        .arg(current).arg(baselineVersion).arg(latestSchemaVersion()));

    QSqlDatabase db = connection(m_connectionName);
    // Runs the statements and sets the version in one transaction
    const auto apply = [this, &db](const QStringList &statements, int version) {
        if (!db.transaction())
            return fail(db.lastError().text());
        bool ok = true;
        for (const QString &statement : statements) {
            ok = execute(statement);
            if (!ok)
                break;
        }
        // PRAGMA does not accept bound values
        ok = ok && execute(QStringLiteral("PRAGMA user_version = %1").arg(version));
        if (!ok) {
            db.rollback();
            return false;
        }
        return db.commit() || fail(db.lastError().text());
    };

    if (current == 0) {
        if (!apply(baselineSchema(), baselineVersion))
            return false;
        current = baselineVersion;
    }
    for (int version = current; version < latestSchemaVersion(); ++version) {
        if (!apply(migrations().at(version - baselineVersion), version + 1))
            return false;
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

bool Database::execute(const QString &sql) const
{
    QSqlQuery query(connection(m_connectionName));
    if (!query.exec(sql))
        return fail(query.lastError().text());
    return true;
}

QSqlQuery Database::prepare(const QString &sql) const
{
    QSqlQuery query(connection(m_connectionName));
    query.prepare(sql);
    return query;
}

bool Database::run(QSqlQuery &query) const
{
    return query.exec() || fail(query.lastError().text());
}

qint64 Database::runInsert(QSqlQuery &query) const
{
    return run(query) ? query.lastInsertId().toLongLong() : -1;
}

bool Database::runChange(QSqlQuery &query, const QString &what) const
{
    if (!run(query))
        return false;
    if (query.numRowsAffected() != 1)
        return fail(QStringLiteral("%1 does not exist").arg(what));
    return true;
}

bool Database::fail(const QString &message) const
{
    m_lastError = message;
    qWarning("Database: %s", qPrintable(message));
    return false;
}

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QSqlQuery>
#include <QString>

// SQLite storage: the connection, the schema and its migrations, the transactions and the generic statements the repositories
// are built on. It knows no entity: the SQL of the entities is in the repositories (the statements come from DatabaseMapping).
// Every write is committed immediately unless a transaction is active. The schema is versioned with PRAGMA user_version.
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

    // Creates the directory and the file if needed (not for memoryPath()), opens the database and creates or migrates the
    // schema. A database older than the first release (schema version 7) is refused. The first session and guest of a new
    // database are created by Repositories::load().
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

    // Groups several writes into one atomic change (no nesting)
    bool beginTransaction();
    bool commitTransaction();
    void rollbackTransaction();
    bool inTransaction() const { return m_inTransaction; }

private:
    bool migrate();
    bool execute(const QString &sql) const;

    QString m_path;
    QString m_connectionName;
    mutable QString m_lastError;
    bool m_inTransaction = false;
};

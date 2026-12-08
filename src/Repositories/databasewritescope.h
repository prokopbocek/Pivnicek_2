// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "database.h"

// A group of database writes of one repository operation that is atomic: it begins a transaction unless one is active already
// (the one of Repositories::transaction(), which then decides), and rolls back when the scope ends without commit().
class DatabaseWriteScope
{
public:
    explicit DatabaseWriteScope(Database &database)
        : m_database(database)
    {
        if (!database.inTransaction())
            m_ownTransaction = m_valid = database.beginTransaction();
    }
    ~DatabaseWriteScope()
    {
        if (m_ownTransaction)
            m_database.rollbackTransaction();
    }
    DatabaseWriteScope(const DatabaseWriteScope &) = delete;
    DatabaseWriteScope &operator=(const DatabaseWriteScope &) = delete;

    // False when the transaction could not begin: nothing may be written
    bool isValid() const { return m_valid; }
    // Writes the changes (a no-op inside the transaction of someone else)
    bool commit()
    {
        if (!m_ownTransaction)
            return true;
        m_ownTransaction = false;
        return m_database.commitTransaction();
    }

private:
    Database &m_database;
    bool m_ownTransaction = false;
    bool m_valid = true;
};

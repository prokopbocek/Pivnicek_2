// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "irepository.h"
#include "session.h"

#include <QList>

class Database;

// The sessions (table session). Loaded eagerly by load(); without a database every write fails. Removing a session deletes its
// checks and their entries in the database (cascade); Repositories drops them from the check and entry repositories. The life
// cycle of a session (New -> Active -> Closed) stays in Session / SessionController: the repository only stores the result.
class SessionRepository : public IRepository<Session>
{
public:
    // Reads all the sessions (replaces the content) and writes through `database` from now on; notifies reset()
    void load(Database &database);

    // The session that is not closed (the highest id when there are several; null when there is none)
    Pointer current() const;
    // The closed sessions, newest first (by date, then by id)
    QList<Pointer> closed() const;

protected:
    qint64 storeInsert(const Session &entity) override;
    bool storeUpdate(const Session &entity) override;
    bool storeRemove(qint64 id) override;

private:
    Database *m_database = nullptr;
};

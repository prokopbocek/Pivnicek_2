// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "sessioncontroller.h"

#include "checkmodel.h"
#include "database.h"

#include <QDateTime>

SessionController::SessionController(Database *database, CheckModel *checkModel, QObject *parent)
    : QObject(parent)
    , m_database(database)
    , m_checkModel(checkModel)
{
    load();
}

bool SessionController::startStandardCheck()
{
    if (!m_session || !m_check)
        return false;

    Session session = *m_session;
    GuestCheck check = *m_check;
    if (!session.start(CheckType::Standard, QDateTime::currentDateTime()))
        return false;
    check.type = CheckType::Standard;

    if (!m_database->beginTransaction())
        return false;
    if (!m_database->updateSession(session) || !m_database->updateGuestCheck(check)) {
        m_database->rollbackTransaction();
        qWarning("Cannot start the session: %s", qPrintable(m_database->lastError()));
        return false;
    }
    if (!m_database->commitTransaction())
        return false;

    m_session = session;
    m_check = check;
    emit changed();
    return true;
}

bool SessionController::newSession()
{
    if (!m_session)
        return false;

    Session session = *m_session;
    if (!session.close(QDateTime::currentDateTime()))
        return false;

    // Closing and creating the next session is one change: there is always exactly one open session
    if (!m_database->beginTransaction())
        return false;
    if (!m_database->updateSession(session) || !m_database->ensureCurrentSession()) {
        m_database->rollbackTransaction();
        qWarning("Cannot close the session: %s", qPrintable(m_database->lastError()));
        return false;
    }
    if (!m_database->commitTransaction())
        return false;

    load();
    emit sessionClosed();
    return true;
}

void SessionController::load()
{
    m_session = m_database->currentSession();
    m_check = m_database->currentCheck();
    m_checkModel->setCheckId(m_check ? m_check->id : -1);
    emit changed();
}

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "sessioncontroller.h"

#include "checkmodel.h"
#include "database.h"

#include <QDateTime>

#include <limits>

SessionController::SessionController(Database *database, CheckModel *checkModel, QObject *parent)
    : QObject(parent)
    , m_database(database)
    , m_checkModel(checkModel)
{
    load();
}

bool SessionController::startStandardCheck()
{
    return start(CheckType::Standard, std::nullopt);
}

bool SessionController::startBeerCheck(qint64 menuItemId)
{
    std::optional<MenuItemData> beer = m_database->menuItem(menuItemId);
    if (!beer || beer->category != ItemCategory::Beer)
        return false;
    return start(CheckType::Beer, beer);
}

bool SessionController::addBeer()
{
    if (!isBeerCheck() || m_check->beerCount == std::numeric_limits<int>::max())
        return false;
    return setBeerCount(m_check->beerCount + 1);
}

bool SessionController::removeLastBeer()
{
    if (!isBeerCheck() || m_check->beerCount <= 0)
        return false;
    return setBeerCount(m_check->beerCount - 1);
}

bool SessionController::start(CheckType type, const std::optional<MenuItemData> &beer)
{
    if (!m_session || !m_check)
        return false;

    Session session = *m_session;
    GuestCheck check = *m_check;
    if (!session.start(type, QDateTime::currentDateTime()))
        return false;
    check.type = type;
    check.beer = beer;
    check.beerCount = 0;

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

bool SessionController::setBeerCount(int count)
{
    if (!m_database->setBeerCount(m_check->id, count)) {
        qWarning("Cannot store the beer counter: %s", qPrintable(m_database->lastError()));
        return false;
    }
    m_check->beerCount = count;
    emit changed();
    return true;
}

bool SessionController::newSession()
{
    if (!m_session || !m_check)
        return false;

    Session session = *m_session;
    if (!session.close(QDateTime::currentDateTime()))
        return false;

    // A session without any entry is not worth keeping (SPEC.MD 3.11.1): it is deleted instead of closed
    const int entries = entryCount();
    if (entries < 0)
        return false;
    const bool empty = entries == 0;

    // Closing (or deleting) and creating the next session is one change: there is always exactly one open session
    if (!m_database->beginTransaction())
        return false;
    const bool stored = empty ? m_database->removeSession(session.id) : m_database->updateSession(session);
    if (!stored || !m_database->ensureCurrentSession()) {
        m_database->rollbackTransaction();
        qWarning("Cannot close the session: %s", qPrintable(m_database->lastError()));
        return false;
    }
    if (!m_database->commitTransaction())
        return false;

    load();
    if (!empty)
        emit sessionClosed();
    return true;
}

int SessionController::entryCount() const
{
    if (m_check->type == CheckType::Beer)
        return m_check->beerCount;
    return m_database->checkEntryCount(m_check->id);
}

void SessionController::load()
{
    m_session = m_database->currentSession();
    m_check = m_database->currentCheck();
    m_checkModel->setCheckId(m_check ? m_check->id : -1);
    emit changed();
}

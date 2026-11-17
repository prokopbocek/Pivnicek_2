// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "session.h"

#include "numberformat.h"

QString Session::defaultName(const QDate &date, const QString &location)
{
    const QString day = NumberFormat::formatDate(date);
    return location.isEmpty() ? day : location + QStringLiteral(" - ") + day;
}

SessionState Session::stateFromInt(int value)
{
    switch (static_cast<SessionState>(value)) {
    case SessionState::Active:
    case SessionState::Closed:
        return static_cast<SessionState>(value);
    case SessionState::New:
        break;
    }
    return SessionState::New;
}

bool Session::start(CheckType type, const QDateTime &now)
{
    if (state != SessionState::New || type == CheckType::Unknown || !now.isValid())
        return false;
    date = now.date();
    if (name.isEmpty())
        name = defaultName(date, address);
    startedAt = now;
    state = SessionState::Active;
    return true;
}

bool Session::close(const QDateTime &now)
{
    if (state != SessionState::Active || !now.isValid())
        return false;
    closedAt = now;
    state = SessionState::Closed;
    return true;
}

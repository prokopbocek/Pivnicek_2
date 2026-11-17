// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "guestcheck.h"

#include <QDate>
#include <QDateTime>
#include <QString>

// The state of a session (SPEC.MD 2.4): New -> Active -> Closed. Only these transitions exist.
enum class SessionState {
    New = 0,    // one guest with one empty check of unknown type; waits for the user to choose the type
    Active = 1, // started: has a date, a name and a check type
    Closed = 2, // closed by "New session"; kept, can be edited or deleted
};

// A whole event in the pub (one evening) with its state machine. Plain data; the Database stores it.
struct Session
{
    qint64 id = -1; // -1 = not stored yet
    QString name;   // empty in the New state
    QDate date;     // invalid in the New state
    QString address; // optional
    SessionState state = SessionState::New;
    qint64 guestId = -1;
    QDateTime startedAt;
    QDateTime closedAt;

    // The default name of a session: the date as yyyy-mm-dd, preceded by "<location> - " when there is a location
    static QString defaultName(const QDate &date, const QString &location = QString());
    // The stored number of a state, or New for an unknown number
    static SessionState stateFromInt(int value);

    // New -> Active: gives the session the date of "now", the default name (when it has none) and starts it.
    // Fails (returns false, nothing changes) in any other state, or when the type is Unknown.
    // The caller sets the type of the check of the session.
    bool start(CheckType type, const QDateTime &now);
    // Active -> Closed. Fails in any other state (a new session has nothing to close).
    bool close(const QDateTime &now);
};

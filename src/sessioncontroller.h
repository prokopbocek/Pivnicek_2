// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "guestcheck.h"
#include "session.h"

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

#include <optional>

class CheckModel;
class Database;

// The life cycle of the current session on the check screen (SPEC.MD 3.7): New -> Active (a check type is chosen)
// -> Closed ("New session", which also creates the next New session). Every change is one database transaction and
// the check model is switched to the check of the new current session.
class SessionController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    // True once a check type was chosen; false in the New state (the check screen then offers the two check types)
    Q_PROPERTY(bool started READ isStarted NOTIFY changed FINAL)
    // The name of the session; empty in the New state
    Q_PROPERTY(QString name READ name NOTIFY changed FINAL)

public:
    // The model shows the check of the current session (it is switched when the session changes)
    SessionController(Database *database, CheckModel *checkModel, QObject *parent = nullptr);

    bool isStarted() const { return m_session && m_session->state == SessionState::Active; }
    QString name() const { return m_session ? m_session->name : QString(); }

    // New -> Active with a standard check. Returns false (nothing changes) in any other state.
    Q_INVOKABLE bool startStandardCheck();
    // Active -> Closed and a fresh New session. Returns false (nothing changes) in the New state.
    Q_INVOKABLE bool newSession();

signals:
    void changed();
    // A session was closed (it is now the first one of the list of closed sessions)
    void sessionClosed();

private:
    // Reads the current session and its check from the database and gives the check to the model
    void load();

    Database *m_database;
    CheckModel *m_checkModel;
    std::optional<Session> m_session;
    std::optional<GuestCheck> m_check;
};

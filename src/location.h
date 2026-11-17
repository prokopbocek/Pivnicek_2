// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QString>

// A location: the name of a pub (or another place), SPEC.MD 3.12. Plain data; the Database stores it. The location of a
// session is stored as text in the session, so a location can be edited or deleted without changing any session.
struct Location
{
    qint64 id = -1; // -1 = not stored yet
    QString name;
};

// The setting that holds the id of the location chosen by the last session start (SPEC.MD 3.12)
inline QString lastLocationKey()
{
    return QStringLiteral("last_location");
}

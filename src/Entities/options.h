// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QString>
#include <QtTypes>

// The options of the application (an entity with exactly one instance, SPEC.MD 3.5, 3.12, 3.8): the settings and the few
// values the application remembers. The values are held as they are stored; AppSettings, the facade of the settings for
// QML, brings an unknown value to its default.
struct Options
{
    // The only instance has this id
    static constexpr qint64 constantId = 1;

    qint64 id = constantId;
    QString theme = QStringLiteral("system");                // "system", "light" or "dark"
    QString language = QStringLiteral("system");             // "system", "cs" or "en"
    QString alcoholMetering = QStringLiteral("continuous");  // "continuous" or "immediate"
    bool notifications = true;
    qint64 lastLocationId = -1; // the location chosen by the last session start (3.12); -1 = none
    qint64 lastBeerItemId = -1; // the item of the primary entry of the last beer check started (3.8); -1 = none
    bool menuSeeded = false;    // the pre-configured menu was created (3.1)
    bool wineSeeded = false;    // the two wine items were created (3.1)
};

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>
#include <QtTypes>

// The fill of the beer glass of the beer check (SPEC.MD 3.14 "The glass"): 20 states, 0 (empty) ... 19 (full). The
// functions are pure; QML calls them through the singleton.
class BeerFill : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The number of the full state (the states are 0 ... maxState)
    Q_PROPERTY(int maxState READ maxStateValue CONSTANT FINAL)

public:
    static constexpr int maxState = 19;

    explicit BeerFill(QObject *parent = nullptr);

    int maxStateValue() const { return maxState; }

    // The state of the glass `elapsedMs` milliseconds after the last beer for the average beer consumption time
    // `averageMinutes`: round(19 * (1 - min(elapsed / average, 1))). Full at 0 and for a negative elapsed time (the
    // clock was set back), empty at the average and after it.
    Q_INVOKABLE static int state(qint64 elapsedMs, double averageMinutes);

    // The time in milliseconds until state() changes (at least 1), or -1 when it never changes again (the glass is
    // empty). It is at most one step of the glass (average / 19), so a clock change is noticed within a step.
    Q_INVOKABLE static qint64 msToNextChange(qint64 elapsedMs, double averageMinutes);
};

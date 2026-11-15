// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

// Haptic feedback (a short vibration) for the actions that the user does not see at once.
// Android only; on other platforms it does nothing.
class Haptics : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Haptics(QObject *parent = nullptr);

    // The feedback of a long press (View.performHapticFeedback(LONG_PRESS))
    Q_INVOKABLE void longPress() const;
    // A short tick when a beer is counted (View.performHapticFeedback(CLOCK_TICK))
    Q_INVOKABLE void tick() const;
};

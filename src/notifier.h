// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QList>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

// The reminders of a missed beer in Android (SPEC.MD 3.16): the notifications are scheduled with the AlarmManager and
// posted by a Java BroadcastReceiver (android/src/.../ReminderReceiver.java), so they appear when the application is
// minimized. They are dropped when the user dismisses the application from the recent apps (SPEC.MD 3.17 point 4:
// ReminderService.java and the check in the receiver). Android only; on other platforms it only remembers what would
// be scheduled.
// The functions are static; QML calls them through the singleton.
class Notifier : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Notifier(QObject *parent = nullptr);

    // Replaces the scheduled alarms by notifications due at the given times (milliseconds since the epoch, at most
    // ReminderSchedule::maxNotifications); a notification that is already shown stays. The text is localized now, so
    // it is scheduled again when the language changes.
    Q_INVOKABLE static void schedule(const QList<qint64> &dueTimesMs);
    // Cancels the alarms and removes the notifications that are already shown
    Q_INVOKABLE static void cancel();
    // Asks for the notification permission (POST_NOTIFICATIONS, Android 13 and newer) when it is not granted. The
    // answer is not awaited: a notification that is not allowed is simply not shown.
    Q_INVOKABLE static void requestPermission();

    // The times that are scheduled at the moment (what the last schedule() call set)
    static QList<qint64> scheduledTimes();
};

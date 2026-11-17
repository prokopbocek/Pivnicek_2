// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "notifier.h"

#include "reminderschedule.h"

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>
#include <QtLogging>

namespace {

constexpr auto receiverClass = "cz/prokopbocek/pivnicek2/ReminderReceiver";

QJniObject context()
{
    return QNativeInterface::QAndroidApplication::context();
}

} // namespace
#endif

namespace {

QList<qint64> &scheduled()
{
    static QList<qint64> times;
    return times;
}

} // namespace

Notifier::Notifier(QObject *parent)
    : QObject(parent)
{
}

void Notifier::schedule(const QList<qint64> &dueTimesMs)
{
    scheduled() = dueTimesMs.first(qMin<qsizetype>(dueTimesMs.size(), ReminderSchedule::maxNotifications));
#ifdef Q_OS_ANDROID
    const QJniObject appContext = context();
    if (!appContext.isValid())
        return;
    // The old alarms go, a notification that is shown stays
    QJniObject::callStaticMethod<void>(receiverClass, "cancelAlarms", "(Landroid/content/Context;)V",
                                       appContext.object());
    const QJniObject text = QJniObject::fromString(tr("Did you forget to add a beer?"));
    const QJniObject channel = QJniObject::fromString(tr("Reminders"));
    for (qsizetype i = 0; i < scheduled().size(); ++i) {
        QJniObject::callStaticMethod<void>(receiverClass, "schedule",
                                           "(Landroid/content/Context;IJLjava/lang/String;Ljava/lang/String;)V",
                                           appContext.object(), jint(i + 1), jlong(scheduled().at(i)),
                                           text.object<jstring>(), channel.object<jstring>());
    }
    qInfo("Scheduled %d reminder(s)", int(scheduled().size()));
#endif
}

void Notifier::cancel()
{
    scheduled().clear();
#ifdef Q_OS_ANDROID
    const QJniObject appContext = context();
    if (appContext.isValid())
        QJniObject::callStaticMethod<void>(receiverClass, "cancelAll", "(Landroid/content/Context;)V",
                                           appContext.object());
#endif
}

void Notifier::requestPermission()
{
#ifdef Q_OS_ANDROID
    // QCoreApplication::requestPermission has no permission class for notifications, so the activity is asked
    // directly; the dialog must be started on the Android UI thread
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
        const QJniObject activity = context();
        if (activity.isValid())
            QJniObject::callStaticMethod<void>(receiverClass, "requestPermission", "(Landroid/app/Activity;)V",
                                               activity.object());
    });
#endif
}

QList<qint64> Notifier::scheduledTimes()
{
    return scheduled();
}

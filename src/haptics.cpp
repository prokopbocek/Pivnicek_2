// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "haptics.h"

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>
#include <QtLogging>
#endif

Haptics::Haptics(QObject *parent)
    : QObject(parent)
{
}

void Haptics::longPress() const
{
#ifdef Q_OS_ANDROID
    // HapticFeedbackConstants.LONG_PRESS
    static constexpr jint longPressConstant = 0;
    // Views may only be used from the Android UI thread
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
        const QJniObject activity = QNativeInterface::QAndroidApplication::context();
        if (!activity.isValid())
            return;
        const QJniObject window = activity.callObjectMethod("getWindow", "()Landroid/view/Window;");
        const QJniObject view = window.callObjectMethod("getDecorView", "()Landroid/view/View;");
        if (!view.isValid())
            return;
        const jboolean performed = view.callMethod<jboolean>("performHapticFeedback", "(I)Z", longPressConstant);
        qInfo("Haptic feedback performed: %d", int(performed));
    });
#endif
}

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "haptics.h"

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>
#include <QtLogging>

namespace {

// HapticFeedbackConstants
constexpr jint longPressConstant = 0;
constexpr jint keyboardTapConstant = 3;
constexpr jint confirmConstant = 16; // Android 11 (API 30) and newer
constexpr int confirmSdkVersion = 30;

void perform(jint constant)
{
    // Views may only be used from the Android UI thread
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([constant] {
        const QJniObject activity = QNativeInterface::QAndroidApplication::context();
        if (!activity.isValid())
            return;
        const QJniObject window = activity.callObjectMethod("getWindow", "()Landroid/view/Window;");
        const QJniObject view = window.callObjectMethod("getDecorView", "()Landroid/view/View;");
        if (!view.isValid())
            return;
        const jboolean performed = view.callMethod<jboolean>("performHapticFeedback", "(I)Z", constant);
        qInfo("Haptic feedback %d performed: %d", int(constant), int(performed));
    });
}

} // namespace
#endif

Haptics::Haptics(QObject *parent)
    : QObject(parent)
{
}

void Haptics::longPress() const
{
#ifdef Q_OS_ANDROID
    perform(longPressConstant);
#endif
}

void Haptics::confirm() const
{
#ifdef Q_OS_ANDROID
    perform(QNativeInterface::QAndroidApplication::sdkVersion() >= confirmSdkVersion ? confirmConstant
                                                                                      : keyboardTapConstant);
#endif
}

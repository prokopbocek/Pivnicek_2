// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include "localization.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("Prokop Bocek"));
    QGuiApplication::setApplicationName(QStringLiteral("Pivnicek2"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Pivníček 2.0"));

    Localization::install(app);
    QQuickStyle::setStyle(QStringLiteral("Material"));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, [] { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("Pivnicek", "Main");

    return app.exec();
}

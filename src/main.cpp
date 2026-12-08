// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStyleHints>

#include "appsettings.h"
#include "beerhistorymodel.h"
#include "primaryitemmodel.h"
#include "checkeditor.h"
#include "checkmodel.h"
#include "database.h"
#include "guesteditor.h"
#include "localization.h"
#include "locationmodel.h"
#include "menuitemmodel.h"
#include "menuseeder.h"
#include "repositories.h"
#include "sessioncontroller.h"
#include "sessionmodel.h"

namespace {

// Light / dark override of the system colour scheme ("system" gives the choice back to the system). Qt.styleHints,
// the Material style and Style.dark all follow it.
void applyTheme(const QString &theme)
{
    Qt::ColorScheme scheme = Qt::ColorScheme::Unknown;
    if (theme == QLatin1String("light"))
        scheme = Qt::ColorScheme::Light;
    else if (theme == QLatin1String("dark"))
        scheme = Qt::ColorScheme::Dark;
    QGuiApplication::styleHints()->setColorScheme(scheme);
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("Prokop Bocek"));
    QGuiApplication::setApplicationName(QStringLiteral("Pivnicek2"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Pivníček 2.0"));

    QQuickStyle::setStyle(QStringLiteral("Material"));

    // The database, the repositories, the settings and the models must outlive the QML engine
    Database database(Database::defaultPath());
    if (!database.open())
        qCritical("Cannot open the database %s: %s", qPrintable(database.path()), qPrintable(database.lastError()));

    // The configuration (the menu, the options, the guests and the locations) is loaded once and held by the repositories, which
    // the models read through
    Repositories repositories;
    Repositories::ScopedInstance repositoriesInstance(repositories);
    if (database.isOpen())
        repositories.load(database);

    // The settings choose the language and the theme (what is not set follows the system)
    AppSettings settings;
    Localization localization(app);
    localization.setSettings(&settings);
    localization.apply();
    app.installEventFilter(&localization); // switches the language when the system language changes
    applyTheme(settings.theme());
    QObject::connect(&settings, &AppSettings::themeChanged, &settings, [&settings] { applyTheme(settings.theme()); });

    // First start only: the pre-configured menu, in the language of the first start. Before the model reads the items.
    if (database.isOpen() && !MenuSeeder::seed(localization.language()))
        qCritical("Cannot create the pre-configured menu: %s", qPrintable(database.lastError()));
    MenuItemModel menuItems;
    PrimaryItemModel primaryItems(&database, &menuItems);
    CheckModel check(&database);
    SessionController session(&database, &check);
    session.setSettings(&settings);
    CheckEditor checkEditor(&database, &session);
    GuestEditor guestEditor(&database);
    SessionModel sessions(&database);
    LocationModel locations;
    QObject::connect(&session, &SessionController::sessionClosed, &sessions, &SessionModel::reload);
    QObject::connect(&guestEditor, &GuestEditor::guestChanged, &session, &SessionController::refreshAverage);
    // The text of the reminders is part of the alarms
    QObject::connect(&localization, &Localization::languageApplied, &session, &SessionController::rescheduleReminders);
    QObject::connect(&localization, &Localization::languageApplied, session.beerHistory(), &BeerHistoryModel::refreshTexts);
    QObject::connect(&menuItems, &MenuItemModel::itemRemoved, &check, &CheckModel::forgetMenuItem);
    qInfo("Database %s: %d configured item(s), %d row(s) on the check", qPrintable(database.path()),
          menuItems.rowCount(), check.rowCount());

    QQmlApplicationEngine engine;
    localization.setEngine(&engine);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed,
        &app, [] { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.setInitialProperties({
        {QStringLiteral("appSettings"), QVariant::fromValue(&settings)},
        {QStringLiteral("menuItemModel"), QVariant::fromValue(&menuItems)},
        {QStringLiteral("primaryItemModel"), QVariant::fromValue(&primaryItems)},
        {QStringLiteral("checkModel"), QVariant::fromValue(&check)},
        {QStringLiteral("sessionController"), QVariant::fromValue(&session)},
        {QStringLiteral("checkEditor"), QVariant::fromValue(&checkEditor)},
        {QStringLiteral("guestEditor"), QVariant::fromValue(&guestEditor)},
        {QStringLiteral("sessionModel"), QVariant::fromValue(&sessions)},
        {QStringLiteral("locationModel"), QVariant::fromValue(&locations)},
    });
    engine.loadFromModule("Pivnicek", "Main");

    return app.exec();
}

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "appsettings.h"

#include "database.h"

#include <QtLogging>

namespace {

const QString systemValue = QStringLiteral("system");

} // namespace

AppSettings::AppSettings(Database *database, QObject *parent)
    : QObject(parent)
    , m_database(database)
    , m_theme(systemValue)
    , m_language(systemValue)
    , m_alcoholMetering(continuousValue())
{
    if (m_database && m_database->isOpen()) {
        m_theme = normalizedTheme(m_database->setting(themeKey()).value_or(QString()));
        m_language = normalizedLanguage(m_database->setting(languageKey()).value_or(QString()));
        m_alcoholMetering = normalizedAlcoholMetering(m_database->setting(alcoholMeteringKey()).value_or(QString()));
        m_notifications = notificationsFromValue(m_database->setting(notificationsKey()).value_or(QString()));
    }
}

QString AppSettings::normalizedTheme(const QString &value)
{
    if (value == QLatin1String("light") || value == QLatin1String("dark"))
        return value;
    return systemValue;
}

QString AppSettings::normalizedLanguage(const QString &value)
{
    if (value == QLatin1String("cs") || value == QLatin1String("en"))
        return value;
    return systemValue;
}

QString AppSettings::normalizedAlcoholMetering(const QString &value)
{
    if (value == continuousValue() || value == immediateValue())
        return value;
    return continuousValue();
}

bool AppSettings::notificationsFromValue(const QString &value)
{
    return value != QLatin1String("off");
}

QString AppSettings::resolveLanguage(const QString &systemLanguage, const QString &languageSetting)
{
    const QString setting = normalizedLanguage(languageSetting);
    if (setting != systemValue)
        return setting;

    // "cs", "cs_CZ" and "cs-CZ" are Czech; "csb" (Kashubian) and everything else is not
    const QString code = systemLanguage.trimmed().toLower();
    const bool czech = code == QLatin1String("cs") || code.startsWith(QLatin1String("cs_"))
                       || code.startsWith(QLatin1String("cs-"));
    return czech ? QStringLiteral("cs") : QStringLiteral("en");
}

void AppSettings::setTheme(const QString &theme)
{
    const QString value = normalizedTheme(theme);
    if (value == m_theme)
        return;
    if (m_database && !m_database->setSetting(themeKey(), value))
        qWarning("Cannot store the theme: %s", qPrintable(m_database->lastError()));
    m_theme = value;
    emit themeChanged();
}

void AppSettings::setLanguage(const QString &language)
{
    const QString value = normalizedLanguage(language);
    if (value == m_language)
        return;
    if (m_database && !m_database->setSetting(languageKey(), value))
        qWarning("Cannot store the language: %s", qPrintable(m_database->lastError()));
    m_language = value;
    emit languageChanged();
}

void AppSettings::setAlcoholMetering(const QString &alcoholMetering)
{
    const QString value = normalizedAlcoholMetering(alcoholMetering);
    if (value == m_alcoholMetering)
        return;
    if (m_database && !m_database->setSetting(alcoholMeteringKey(), value))
        qWarning("Cannot store the alcoholMetering: %s", qPrintable(m_database->lastError()));
    m_alcoholMetering = value;
    emit alcoholMeteringChanged();
}

void AppSettings::setNotifications(bool notifications)
{
    if (notifications == m_notifications)
        return;
    const QString value = notifications ? QStringLiteral("on") : QStringLiteral("off");
    if (m_database && !m_database->setSetting(notificationsKey(), value))
        qWarning("Cannot store the notifications: %s", qPrintable(m_database->lastError()));
    m_notifications = notifications;
    emit notificationsChanged();
}

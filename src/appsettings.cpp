// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "appsettings.h"

#include "repositories.h"

#include <QtLogging>

namespace {

const QString systemValue = QStringLiteral("system");

} // namespace

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_theme(systemValue)
    , m_language(systemValue)
    , m_alcoholMetering(continuousValue())
{
    refresh();
    RepositoryNotifier *notifier = Repositories::instance().options().notifier();
    connect(notifier, &RepositoryNotifier::changed, this, &AppSettings::refresh);
    connect(notifier, &RepositoryNotifier::reset, this, &AppSettings::refresh);
}

void AppSettings::refresh()
{
    const Options options = Repositories::instance().options().current();
    const QString theme = normalizedTheme(options.theme);
    const QString language = normalizedLanguage(options.language);
    const QString alcoholMetering = normalizedAlcoholMetering(options.alcoholMetering);
    if (theme != m_theme) {
        m_theme = theme;
        emit themeChanged();
    }
    if (language != m_language) {
        m_language = language;
        emit languageChanged();
    }
    if (alcoholMetering != m_alcoholMetering) {
        m_alcoholMetering = alcoholMetering;
        emit alcoholMeteringChanged();
    }
    if (options.notifications != m_notifications) {
        m_notifications = options.notifications;
        emit notificationsChanged();
    }
}

template<typename Change>
bool AppSettings::store(const char *what, Change change)
{
    OptionsRepository &repository = Repositories::instance().options();
    if (repository.isEmpty())
        return true; // nothing to write to (the options were not loaded)
    Options options = repository.current();
    change(options);
    if (repository.update(options))
        return true;
    qWarning("Cannot store the %s", what);
    return false;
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
    store("theme", [&value](Options &options) { options.theme = value; });
    // The write has already told the settings about the change (refresh())
    if (m_theme != value) {
        m_theme = value;
        emit themeChanged();
    }
}

void AppSettings::setLanguage(const QString &language)
{
    const QString value = normalizedLanguage(language);
    if (value == m_language)
        return;
    store("language", [&value](Options &options) { options.language = value; });
    // The write has already told the settings about the change (refresh())
    if (m_language != value) {
        m_language = value;
        emit languageChanged();
    }
}

void AppSettings::setAlcoholMetering(const QString &alcoholMetering)
{
    const QString value = normalizedAlcoholMetering(alcoholMetering);
    if (value == m_alcoholMetering)
        return;
    store("alcoholMetering", [&value](Options &options) { options.alcoholMetering = value; });
    // The write has already told the settings about the change (refresh())
    if (m_alcoholMetering != value) {
        m_alcoholMetering = value;
        emit alcoholMeteringChanged();
    }
}

void AppSettings::setNotifications(bool notifications)
{
    if (notifications == m_notifications)
        return;
    store("notifications", [notifications](Options &options) { options.notifications = notifications; });
    if (m_notifications != notifications) {
        m_notifications = notifications;
        emit notificationsChanged();
    }
}

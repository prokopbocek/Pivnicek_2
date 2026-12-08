// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "databasemapping.h"

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

struct Options;

// The user settings (the theme, the language, the alcohol metering and the notifications): the facade of the Options entity of
// the options repository (Repositories::instance()) for QML; a change is written to the repository and applied at once.
// Whatever is not set explicitly follows the system ("system").
class AppSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    // "system", "light" or "dark"
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged FINAL)
    // "system", "cs" or "en"
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged FINAL)
    // "continuous" or "immediate"
    Q_PROPERTY(QString alcoholMetering READ alcoholMetering WRITE setAlcoholMetering NOTIFY alcoholMeteringChanged FINAL)
    // Whether the reminders of a missed beer (SPEC.MD 3.16) are on; default on
    Q_PROPERTY(bool notifications READ notifications WRITE setNotifications NOTIFY notificationsChanged FINAL)

public:
    explicit AppSettings(QObject *parent = nullptr);

    QString theme() const { return m_theme; }
    QString language() const { return m_language; }
    QString alcoholMetering() const { return m_alcoholMetering; }
    bool notifications() const { return m_notifications; }
    // Unknown values are treated as "system" and not stored
    void setTheme(const QString &theme);
    void setLanguage(const QString &language);
    void setAlcoholMetering(const QString &alcoholMetering);
    void setNotifications(bool notifications);

    // Unknown (or stored but damaged) values give "system"
    static QString normalizedTheme(const QString &value);
    static QString normalizedLanguage(const QString &value);
    static QString normalizedAlcoholMetering(const QString &value);
    // The stored value "on" / "off"; anything else (or nothing) gives the default, on
    static bool notificationsFromValue(const QString &value);

    // The UI language ("cs" or "en") for the system language (a locale name such as "cs_CZ", "sk", "en_US", "de",
    // or empty) and the language setting: "cs" / "en" win; the system gives Czech if the system language is Czech
    // and English otherwise.
    static QString resolveLanguage(const QString &systemLanguage, const QString &languageSetting);

    static QString themeKey() { return DatabaseMapping::themeKey(); }
    static QString languageKey() { return DatabaseMapping::languageKey(); }
    static QString continuousValue() { return QStringLiteral("continuous"); }
    static QString immediateValue() { return QStringLiteral("immediate"); }
    static QString alcoholMeteringKey() { return DatabaseMapping::alcoholMeteringKey(); }
    static QString notificationsKey() { return DatabaseMapping::notificationsKey(); }

signals:
    void themeChanged();
    void languageChanged();
    void alcoholMeteringChanged();
    void notificationsChanged();

private:
    // Takes the values of the options (the repository notified a change)
    void refresh();
    // Applies the change to a copy of the options and writes it; false (and a warning) when the write failed
    template<typename Change>
    bool store(const char *what, Change change);

    QString m_theme;
    QString m_language;
    QString m_alcoholMetering;
    bool m_notifications = true;
};

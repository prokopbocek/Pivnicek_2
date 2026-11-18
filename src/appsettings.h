// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

class Database;

// The user settings (the theme, the language and the alcohol metering), stored in the `setting` table and applied at once.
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

public:
    explicit AppSettings(Database *database, QObject *parent = nullptr);

    QString theme() const { return m_theme; }
    QString language() const { return m_language; }
    QString alcoholMetering() const { return m_alcoholMetering; }
    // Unknown values are treated as "system" and not stored
    void setTheme(const QString &theme);
    void setLanguage(const QString &language);
    void setAlcoholMetering(const QString &alcoholMetering);

    // Unknown (or stored but damaged) values give "system"
    static QString normalizedTheme(const QString &value);
    static QString normalizedLanguage(const QString &value);
    static QString normalizedAlcoholMetering(const QString &value);

    // The UI language ("cs" or "en") for the system language (a locale name such as "cs_CZ", "sk", "en_US", "de",
    // or empty) and the language setting: "cs" / "en" win; the system gives Czech if the system language is Czech
    // and English otherwise.
    static QString resolveLanguage(const QString &systemLanguage, const QString &languageSetting);

    static QString themeKey() { return QStringLiteral("theme"); }
    static QString languageKey() { return QStringLiteral("language"); }
    static QString continuousValue() { return QStringLiteral("continuous"); }
    static QString immediateValue() { return QStringLiteral("immediate"); }
    static QString alcoholMeteringKey() { return QStringLiteral("alcoholMetering"); }

signals:
    void themeChanged();
    void languageChanged();
    void alcoholMeteringChanged();

private:
    Database *m_database;
    QString m_theme;
    QString m_language;
    QString m_alcoholMetering;
};

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QObject>
#include <QString>

class AppSettings;
class QCoreApplication;
class QQmlEngine;
class QTranslator;

// Picks the UI language and installs the matching translator.
// The language setting (AppSettings) wins; "system" gives Czech if the system language is Czech, otherwise English
// (AppSettings::resolveLanguage). The default locale follows the language, so numbers are formatted accordingly
// (4,7 % in Czech, 4.7% in English). A change of the setting is applied at once.
//
// Install it as an event filter of the application: when the system language changes while the application is
// running (QEvent::LocaleChange), the language is switched on the spot.
class Localization : public QObject
{
    Q_OBJECT

public:
    explicit Localization(QCoreApplication &app);

    // The QML engine is retranslated when the language changes at run time
    void setEngine(QQmlEngine *engine);

    // The language setting; apply() runs again whenever it changes
    void setSettings(AppSettings *settings);

    // Picks the language from the setting / the system language and installs its translator
    void apply();

    // The active UI language: "cs" or "en" (empty before apply())
    QString language() const { return m_language; }

signals:
    // The language was applied again (the translator is installed): what C++ translated earlier is out of date
    void languageApplied();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QCoreApplication &m_app;
    QQmlEngine *m_engine = nullptr;
    AppSettings *m_settings = nullptr;
    QTranslator *m_translator = nullptr;
    QString m_language;
    bool m_applying = false;
};

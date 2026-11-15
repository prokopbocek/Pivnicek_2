// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QObject>
#include <QString>

class QCoreApplication;
class QQmlEngine;
class QTranslator;

// Picks the UI language and installs the matching translator.
// English is used when the system language is English, otherwise Czech (the default language).
// When Czech is used, the default locale is also set to Czech so numbers are formatted accordingly (4,7 %).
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

    // Picks the language from the system language and installs its translator
    void apply();

    // The active UI language: "cs" or "en" (empty before apply())
    QString language() const { return m_language; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QCoreApplication &m_app;
    QQmlEngine *m_engine = nullptr;
    QTranslator *m_translator = nullptr;
    QString m_language;
    bool m_applying = false;
};

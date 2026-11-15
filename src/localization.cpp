// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "localization.h"

#include "numberformat.h"

#include <QCoreApplication>
#include <QEvent>
#include <QLocale>
#include <QQmlEngine>
#include <QTranslator>
#include <QtLogging>

Localization::Localization(QCoreApplication &app)
    : QObject(&app)
    , m_app(app)
{
}

void Localization::setEngine(QQmlEngine *engine)
{
    m_engine = engine;
}

void Localization::apply()
{
    // Changing the default locale must not start another round
    m_applying = true;

    const bool english = QLocale::system().language() == QLocale::English;
    const QString language = english ? QStringLiteral("en") : QStringLiteral("cs");
    m_language = language;

    // English: the formats of the system; anything else: Czech
    QLocale::setDefault(english ? QLocale::system() : QLocale(QLocale::Czech, QLocale::CzechRepublic));

    if (m_translator) {
        m_app.removeTranslator(m_translator);
        delete m_translator;
    }
    m_translator = new QTranslator(this);
    if (m_translator->load(QStringLiteral(":/i18n/pivnicek_%1.qm").arg(language)))
        m_app.installTranslator(m_translator);
    else
        qWarning("Translation for language '%s' could not be loaded", qPrintable(language));

    if (m_engine) {
        // Re-evaluates the texts that use qsTr(), and the numbers formatted in C++
        m_engine->retranslate();
        if (auto *format = m_engine->singletonInstance<NumberFormat *>("Pivnicek", "NumberFormat"))
            format->languageChanged();
    }
    m_applying = false;
}

bool Localization::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == &m_app && event->type() == QEvent::LocaleChange && !m_applying) {
        qInfo("The system language changed");
        apply();
    }
    return QObject::eventFilter(watched, event);
}

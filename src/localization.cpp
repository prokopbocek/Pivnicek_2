// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "localization.h"

#include <QCoreApplication>
#include <QLocale>
#include <QTranslator>
#include <QtLogging>

namespace Localization {

void install(QCoreApplication &app)
{
    const bool english = QLocale::system().language() == QLocale::English;
    const QString language = english ? QStringLiteral("en") : QStringLiteral("cs");

    if (!english)
        QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));

    auto *translator = new QTranslator(&app);
    if (translator->load(QStringLiteral(":/i18n/pivnicek_%1.qm").arg(language)))
        app.installTranslator(translator);
    else
        qWarning("Translation for language '%s' could not be loaded", qPrintable(language));
}

} // namespace Localization

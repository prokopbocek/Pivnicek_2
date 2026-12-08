// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "aboutinfo.h"

#include <QFile>
#include <QLocale>
#include <QRegularExpression>
#include <QtGlobal>

#ifndef PIVNICEK_VERSION
#define PIVNICEK_VERSION "0.0.0" // normally set from the project version by CMakeLists.txt
#endif

namespace {

QString g_licenseDirectory = QStringLiteral(":/qt/qml/Pivnicek/licenses");

QString readText(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

// "6.12" of Qt 6.12.0: the folder of the official downloads
QString qtMajorMinor()
{
    return QStringLiteral("%1.%2").arg(QT_VERSION_MAJOR).arg(QT_VERSION_MINOR);
}

// Pieces of a document of about this size
constexpr qsizetype BlockSize = 3000;

} // namespace

AboutInfo::AboutInfo(QObject *parent)
    : QObject(parent)
{
}

QString AboutInfo::appVersion() const
{
    return QStringLiteral(PIVNICEK_VERSION);
}

QString AboutInfo::qtVersion() const
{
    return QString::fromLatin1(qVersion());
}

QString AboutInfo::qtSourceUrl() const
{
    // The version of the addresses is the version Qt was built with: the package is built against it
    return QStringLiteral("https://download.qt.io/official_releases/qt/%1/%2/single/qt-everywhere-src-%2.tar.xz")
        .arg(qtMajorMinor(), QStringLiteral(QT_VERSION_STR));
}

QString AboutInfo::qtModulesUrl() const
{
    return QStringLiteral("https://download.qt.io/official_releases/qt/%1/%2/submodules/")
        .arg(qtMajorMinor(), QStringLiteral(QT_VERSION_STR));
}

QString AboutInfo::qtDownloadUrl() const
{
    return QStringLiteral("https://www.qt.io/download-open-source");
}

QStringList AboutInfo::documentBlocks(Document document) const
{
    const QString text = readText(licenseDirectory() + QLatin1Char('/') + fileName(document));
    // The official LGPL / GPL texts are wrapped at 80 columns: their paragraphs are joined
    if (document != ThirdPartyNotices)
        return blocks(paragraphs(text, true), BlockSize);

    QStringList tidy;
    for (const QString &paragraph : paragraphs(text, false))
        tidy.append(tidyNoticeParagraph(paragraph));
    return blocks(tidy, BlockSize);
}

QString AboutInfo::freewareTerms() const
{
    return freewareTerms(QLocale().language() == QLocale::Czech ? QStringLiteral("cs") : QStringLiteral("en"));
}

QString AboutInfo::freewareTerms(const QString &language)
{
    // FREEWARE.txt: a preamble, then for every language a heading and the text, each part separated by a line of '='
    // (the file may have CRLF line endings, as a Windows checkout has)
    static const QRegularExpression separator(QStringLiteral("^={20,}[ \\t\\r]*$"), QRegularExpression::MultilineOption);
    const QStringList parts = readText(licenseDirectory() + QLatin1String("/FREEWARE.txt")).split(separator);
    const qsizetype index = language == QLatin1String("cs") ? 4 : 2;
    if (parts.size() <= index)
        return {};
    return paragraphs(parts.at(index), true).join(QLatin1String("\n\n"));
}

QString AboutInfo::licenseDirectory()
{
    return g_licenseDirectory;
}

void AboutInfo::setLicenseDirectory(const QString &directory)
{
    g_licenseDirectory = directory;
}

QString AboutInfo::fileName(Document document)
{
    switch (document) {
    case Lgpl:
        return QStringLiteral("LGPL-3.0.txt");
    case Gpl:
        return QStringLiteral("GPL-3.0.txt");
    case FontLicense:
        return QStringLiteral("OFL-1.1.txt");
    case ThirdPartyNotices:
        break;
    }
    return QStringLiteral("THIRD_PARTY_NOTICES.txt");
}

QStringList AboutInfo::paragraphs(const QString &text, bool joinLines)
{
    QStringList result;
    QStringList lines;
    const auto finish = [&] {
        if (lines.isEmpty())
            return;
        result.append(lines.join(joinLines ? QLatin1Char(' ') : QLatin1Char('\n')));
        lines.clear();
    };

    const QStringList all = text.split(QLatin1Char('\n'));
    for (QString line : all) {
        line.remove(QLatin1Char('\r'));
        if (line.trimmed().isEmpty())
            finish();
        else
            lines.append(joinLines ? line.simplified() : line);
    }
    finish();
    return result;
}

QString AboutInfo::tidyNoticeParagraph(const QString &paragraph)
{
    static const QRegularExpression rule(QStringLiteral("^\\s*([=-])\\1{9,}\\s*$"));
    constexpr qsizetype MaxRule = 40;

    QStringList result;
    bool previousIsProse = false;
    const QStringList lines = paragraph.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QRegularExpressionMatch ruleMatch = rule.match(line);
        if (ruleMatch.hasMatch()) {
            result.append(QString(qMin(line.trimmed().size(), MaxRule), ruleMatch.captured(1).at(0)));
            previousIsProse = false;
            continue;
        }
        const bool prose = !line.startsWith(QLatin1Char(' ')) && !line.startsWith(QLatin1Char('\t'))
                           && !line.startsWith(QLatin1Char('*'));
        if (prose && previousIsProse)
            result.last() += QLatin1Char(' ') + line.trimmed();
        else
            result.append(line);
        previousIsProse = prose;
    }
    return result.join(QLatin1Char('\n'));
}

QStringList AboutInfo::blocks(const QStringList &paragraphs, qsizetype maxChars)
{
    QStringList result;
    QString current;
    for (const QString &paragraph : paragraphs) {
        if (!current.isEmpty() && current.size() + paragraph.size() > maxChars) {
            result.append(current);
            current.clear();
        }
        if (!current.isEmpty())
            current += QLatin1String("\n\n");
        current += paragraph;
    }
    if (!current.isEmpty())
        result.append(current);
    return result;
}

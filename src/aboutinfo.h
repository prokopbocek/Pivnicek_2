// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

// The data of the About screen (SPEC.MD 3.6): the versions, the addresses of Qt, and the legal texts that are
// bundled into the application (the files of LICENSES/, see CMakeLists.txt).
class AboutInfo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The version of the application (the project version of CMakeLists.txt)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT FINAL)
    // The version of the Qt libraries that the application runs with
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT FINAL)
    // Where Qt can be downloaded (2.5.1 rule 5): the source archive of this version, its modules, the download page
    Q_PROPERTY(QString qtSourceUrl READ qtSourceUrl CONSTANT FINAL)
    Q_PROPERTY(QString qtModulesUrl READ qtModulesUrl CONSTANT FINAL)
    Q_PROPERTY(QString qtDownloadUrl READ qtDownloadUrl CONSTANT FINAL)

public:
    // The long legal texts of the About screen
    enum Document {
        Lgpl,
        Gpl,
        ThirdPartyNotices,
        // The licence of the handwriting font (SIL Open Font License 1.1, with the copyright line of its author)
        FontLicense,
    };
    Q_ENUM(Document)

    explicit AboutInfo(QObject *parent = nullptr);

    QString appVersion() const;
    QString qtVersion() const;
    QString qtSourceUrl() const;
    QString qtModulesUrl() const;
    QString qtDownloadUrl() const;

    // The text of a document in pieces of a few thousand characters (one QML text item each, so that the very long
    // texts stay fast). The paragraphs of the LGPL and GPL, which the official texts wrap at 80 columns, are joined
    // so that they fit the width of a phone. Empty when the text is missing.
    Q_INVOKABLE QStringList documentBlocks(Document document) const;

    // The freeware terms (LICENSES/FREEWARE.txt) in the language of the application (Czech or English)
    Q_INVOKABLE QString freewareTerms() const;

    // The freeware terms in the given language ("cs" or "en"); paragraphs joined; empty when missing
    static QString freewareTerms(const QString &language);

    // The folder of the bundled texts: the application resources, unless a test points it to LICENSES/
    static QString licenseDirectory();
    static void setLicenseDirectory(const QString &directory);
    // The name of the file of a document in that folder
    static QString fileName(Document document);

    // Paragraphs are separated by blank lines. With joinLines the lines of a paragraph are joined into one line
    // (and their indentation is dropped); otherwise the lines are kept.
    static QStringList paragraphs(const QString &text, bool joinLines);
    // The layout of the notices: the lines of plain prose are joined (the source wraps them at about 110 columns),
    // lines of lists (indented, starting with '*') and headings stay as they are, and the decorative rules of '='
    // and '-' are shortened so that they do not wrap on a phone.
    static QString tidyNoticeParagraph(const QString &paragraph);
    // Groups paragraphs into pieces of about maxChars characters (a longer paragraph is a piece of its own)
    static QStringList blocks(const QStringList &paragraphs, qsizetype maxChars);
};

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QXmlStreamReader>
#include <QtTest>

// Checks the translation files (src/translations/pivnicek_cs.ts, pivnicek_en.ts) against each other and against
// the texts used in the sources, so that no text is left untranslated or forgotten.
// (After changing a text, run the "update_translations" target and fill in both files.)

namespace {

struct Message
{
    QString context;
    QString source;
    QString translation; // of a message with plural forms: the forms joined with '|'
    QStringList forms;   // the plural forms (empty for a message without them)
    QString type;        // "unfinished", "vanished", "obsolete" or empty

    QString key() const { return context + QLatin1Char('|') + source; }
};

struct TranslationFile
{
    QString language;
    QString sourceLanguage;
    QList<Message> messages;
};

QDir projectDir()
{
    return QDir(QFileInfo(QStringLiteral(__FILE__)).absolutePath() + QStringLiteral("/.."));
}

TranslationFile readTranslations(const QString &language)
{
    TranslationFile result;
    QFile file(projectDir().filePath(QStringLiteral("src/translations/pivnicek_%1.ts").arg(language)));
    if (!file.open(QIODevice::ReadOnly))
        return result;

    QXmlStreamReader xml(&file);
    QString context;
    Message message;
    while (!xml.atEnd()) {
        xml.readNext();
        if (!xml.isStartElement())
            continue;
        const QStringView name = xml.name();
        if (name == u"TS") {
            result.language = xml.attributes().value(u"language").toString();
            result.sourceLanguage = xml.attributes().value(u"sourcelanguage").toString();
        } else if (name == u"context") {
            context.clear();
        } else if (name == u"name" && context.isEmpty()) {
            context = xml.readElementText();
        } else if (name == u"message") {
            message = Message();
            message.context = context;
        } else if (name == u"source") {
            message.source = xml.readElementText();
        } else if (name == u"translation") {
            message.type = xml.attributes().value(u"type").toString();
            // The text, or the <numerusform> elements of a message with plural forms
            QString text;
            QStringList forms;
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isEndElement() && xml.name() == u"translation")
                    break;
                if (xml.isStartElement() && xml.name() == u"numerusform")
                    forms << xml.readElementText();
                else if (xml.isCharacters())
                    text += xml.text();
            }
            message.forms = forms;
            message.translation = forms.isEmpty() ? text : forms.join(QLatin1Char('|'));
            result.messages.append(message);
        }
    }
    return result;
}

QSet<QString> keys(const TranslationFile &file)
{
    QSet<QString> result;
    for (const Message &message : file.messages)
        result.insert(message.key());
    return result;
}

QStringList placeholders(const QString &text)
{
    static const QRegularExpression re(QStringLiteral(R"(%L?(?:\d+|n))"));
    QStringList found;
    for (const QRegularExpressionMatch &match : re.globalMatch(text))
        found << match.captured();
    found.sort();
    return found;
}

QString unescape(const QString &literal)
{
    QString text;
    for (qsizetype i = 0; i < literal.size(); ++i) {
        if (literal.at(i) == QLatin1Char('\\') && i + 1 < literal.size()) {
            const QChar next = literal.at(++i);
            text += next == QLatin1Char('n') ? QChar::fromLatin1('\n') : next;
        } else {
            text += literal.at(i);
        }
    }
    return text;
}

QString readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

// The texts of qsTr("...") in the QML files (context = file name) and tr("...") in the C++ classes
QSet<QString> textsInSources()
{
    QSet<QString> found;
    const QDir root = projectDir();

    // qsTr("text") and qsTr("text", "", count)
    static const QRegularExpression qml(QStringLiteral(R"re(\bqsTr\("((?:[^"\\]|\\.)*)"(?:\s*,[^)]*)?\))re"));
    for (const QFileInfo &file : QDir(root.filePath(QStringLiteral("src/qml")))
                                     .entryInfoList({QStringLiteral("*.qml")}, QDir::Files)) {
        for (const QRegularExpressionMatch &match : qml.globalMatch(readFile(file.absoluteFilePath())))
            found.insert(file.completeBaseName() + QLatin1Char('|') + unescape(match.captured(1)));
    }

    static const QRegularExpression cppTr(QStringLiteral(R"re(\btr\("((?:[^"\\]|\\.)*)"(?:\s*,[^)]*)?\))re"));
    static const QRegularExpression qobjectClass(
        QStringLiteral(R"(class\s+(\w+)\s*:\s*public\s+\w+\s*\{\s*Q_OBJECT)"));
    QDirIterator headers(root.filePath(QStringLiteral("src")), {QStringLiteral("*.h")}, QDir::Files,
                         QDirIterator::Subdirectories);
    while (headers.hasNext()) {
        const QFileInfo header(headers.next());
        const QRegularExpressionMatch cls = qobjectClass.match(readFile(header.absoluteFilePath()));
        if (!cls.hasMatch())
            continue;
        const QString source = readFile(header.absolutePath() + QLatin1Char('/') + header.completeBaseName()
                                        + QStringLiteral(".cpp"));
        for (const QRegularExpressionMatch &match : cppTr.globalMatch(source))
            found.insert(cls.captured(1) + QLatin1Char('|') + unescape(match.captured(1)));
    }
    return found;
}

// Texts that are the same in Czech and in the source language (names, abbreviations); the names of the languages
// are written in the language itself
const QSet<QString> sameInCzech = {QStringLiteral("OK"), QStringLiteral("Menu"), QStringLiteral("Pivníček 2.0"),
                                     QStringLiteral("Čeština"), QStringLiteral("English")};

} // namespace

class TstTranslations : public QObject
{
    Q_OBJECT

private slots:
    void files_data()
    {
        QTest::addColumn<QString>("language");
        QTest::newRow("cs") << QStringLiteral("cs");
        QTest::newRow("en") << QStringLiteral("en");
    }

    void filesAreReadable()
    {
        for (const QString &language : {QStringLiteral("cs"), QStringLiteral("en")}) {
            const TranslationFile file = readTranslations(language);
            QVERIFY2(!file.messages.isEmpty(), qPrintable(language + QStringLiteral(" has no messages")));
            QCOMPARE(file.language, language);
            QCOMPARE(file.sourceLanguage, QStringLiteral("en"));
        }
    }

    void everythingIsTranslated_data() { files_data(); }
    void everythingIsTranslated()
    {
        QFETCH(QString, language);
        for (const Message &message : readTranslations(language).messages) {
            const QByteArray what = (language + QStringLiteral(": ") + message.key()).toUtf8();
            QVERIFY2(message.type.isEmpty(), what + " is " + message.type.toUtf8());
            QVERIFY2(!message.source.isEmpty(), what + " has no source text");
            QVERIFY2(!message.translation.trimmed().isEmpty(), what + " has no translation");
        }
    }

    void bothLanguagesHaveTheSameMessages()
    {
        const QSet<QString> cs = keys(readTranslations(QStringLiteral("cs")));
        const QSet<QString> en = keys(readTranslations(QStringLiteral("en")));
        QCOMPARE(cs - en, QSet<QString>());
        QCOMPARE(en - cs, QSet<QString>());
    }

    void placeholdersAndLineBreaksSurvive_data() { files_data(); }
    void placeholdersAndLineBreaksSurvive()
    {
        QFETCH(QString, language);
        for (const Message &message : readTranslations(language).messages) {
            const QByteArray what = (language + QStringLiteral(": ") + message.key()).toUtf8();
            // Every plural form has to keep the placeholders as well
            const QStringList texts = message.forms.isEmpty() ? QStringList{message.translation} : message.forms;
            for (const QString &text : texts)
                QVERIFY2(placeholders(message.source) == placeholders(text),
                         what + ": the placeholders (%1 ...) differ");
            QVERIFY2(message.source.count(QLatin1Char('\n')) == texts.first().count(QLatin1Char('\n')),
                     what + ": the number of line breaks differs");
        }
    }

    // Czech has three plural forms (1 pivo, 2 piva, 5 piv), English two (1 beer, 2 beers); none may be empty
    void pluralFormsAreComplete_data()
    {
        QTest::addColumn<QString>("language");
        QTest::addColumn<int>("forms");
        QTest::newRow("cs") << QStringLiteral("cs") << 3;
        QTest::newRow("en") << QStringLiteral("en") << 2;
    }

    void pluralFormsAreComplete()
    {
        QFETCH(QString, language);
        QFETCH(int, forms);
        int plurals = 0;
        for (const Message &message : readTranslations(language).messages) {
            if (!message.source.contains(QLatin1String("%n")))
                continue;
            ++plurals;
            const QByteArray what = (language + QStringLiteral(": ") + message.key()).toUtf8();
            QCOMPARE(message.forms.size(), forms);
            for (const QString &form : message.forms) {
                QVERIFY2(!form.trimmed().isEmpty(), what + " has an empty plural form");
                QVERIFY2(form.contains(QLatin1String("%n")), what + ": a plural form without %n");
            }
        }
        QVERIFY2(plurals > 0, "no message with plural forms");
    }

    void czechIsReallyTranslated()
    {
        for (const Message &message : readTranslations(QStringLiteral("cs")).messages) {
            if (sameInCzech.contains(message.source))
                continue;
            if (!message.forms.isEmpty()) { // each form has to differ from the source
                for (const QString &form : message.forms)
                    QVERIFY2(form != message.source, qPrintable(message.key() + QStringLiteral(" is not translated")));
                continue;
            }
            QVERIFY2(message.translation != message.source,
                     qPrintable(message.key() + QStringLiteral(" is not translated to Czech")));
        }
    }

    void czechUsesNoStraightQuotesAndKeepsDiacritics()
    {
        for (const Message &message : readTranslations(QStringLiteral("cs")).messages) {
            if (message.source.contains(QLatin1Char('"')))
                QVERIFY2(!message.translation.contains(QLatin1Char('"')),
                         qPrintable(message.key() + QStringLiteral(": use Czech quotes „ “")));
        }
    }

    void usedTextsAreInTheTranslationFiles()
    {
        const QSet<QString> used = textsInSources();
        QVERIFY(!used.isEmpty());
        for (const QString &language : {QStringLiteral("cs"), QStringLiteral("en")}) {
            const QSet<QString> translated = keys(readTranslations(language));
            QCOMPARE(used - translated, QSet<QString>()); // text missing from the .ts: run update_translations
        }
    }

    void translationFilesHaveNoStaleMessages()
    {
        const QSet<QString> used = textsInSources();
        for (const QString &language : {QStringLiteral("cs"), QStringLiteral("en")}) {
            const QSet<QString> translated = keys(readTranslations(language));
            QCOMPARE(translated - used, QSet<QString>()); // text no longer used: run update_translations
        }
    }
};

QTEST_GUILESS_MAIN(TstTranslations)
#include "tst_translations.moc"

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QtTest>

#include "aboutinfo.h"

// The data of the About screen (SPEC.MD 3.6): the versions, the addresses of Qt and the bundled legal texts.
// The texts are read from LICENSES/ (the application bundles the same files as resources).

namespace {

QDir projectDir()
{
    return QDir(QFileInfo(QStringLiteral(__FILE__)).absolutePath() + QStringLiteral("/.."));
}

QString readText(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

} // namespace

class TestAboutInfo : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void qtVersionIsTheVersionOfTheKit();
    void appVersionIsTheProjectVersion();
    void qtAddressesNameTheVersion();

    void documentsAreNotEmpty_data();
    void documentsAreNotEmpty();
    void lgplStartsWithItsTitle();
    void gplStartsWithItsTitle();
    void officialTextsAreJoinedToParagraphs();
    void noticesKeepTheirLayout();
    void fontNoticeIsShown();
    void noticesProseIsJoinedAndRulesAreShort();
    void missingDocumentGivesNothing();

    void freewareTermsInBothLanguages();
    void freewareTermsFollowTheLocale();

    void paragraphsAreSplitAtBlankLines();
    void blocksGroupParagraphs();
};

void TestAboutInfo::initTestCase()
{
    AboutInfo::setLicenseDirectory(projectDir().filePath(QStringLiteral("LICENSES")));
}

void TestAboutInfo::qtVersionIsTheVersionOfTheKit()
{
    AboutInfo info;
    QCOMPARE(info.qtVersion(), QString::fromLatin1(QT_VERSION_STR));
    QCOMPARE(info.qtVersion(), QString::fromLatin1(qVersion()));
}

void TestAboutInfo::appVersionIsTheProjectVersion()
{
    const QString cmake = readText(projectDir().filePath(QStringLiteral("CMakeLists.txt")));
    static const QRegularExpression project(QStringLiteral("project\\s*\\(\\s*\\w+\\s+VERSION\\s+([\\d.]+)"));
    const QRegularExpressionMatch match = project.match(cmake);
    QVERIFY2(match.hasMatch(), "no project version in CMakeLists.txt");
    AboutInfo info;
    QCOMPARE(info.appVersion(), match.captured(1));
}

void TestAboutInfo::qtAddressesNameTheVersion()
{
    AboutInfo info;
    const QString version = info.qtVersion();
    const QString majorMinor = version.section(QLatin1Char('.'), 0, 1);
    QCOMPARE(info.qtSourceUrl(),
             QStringLiteral("https://download.qt.io/official_releases/qt/%1/%2/single/qt-everywhere-src-%2.tar.xz")
                 .arg(majorMinor, version));
    QCOMPARE(info.qtModulesUrl(),
             QStringLiteral("https://download.qt.io/official_releases/qt/%1/%2/submodules/").arg(majorMinor, version));
    QCOMPARE(info.qtDownloadUrl(), QStringLiteral("https://www.qt.io/download-open-source"));
}

void TestAboutInfo::documentsAreNotEmpty_data()
{
    QTest::addColumn<AboutInfo::Document>("document");
    QTest::newRow("lgpl") << AboutInfo::Lgpl;
    QTest::newRow("gpl") << AboutInfo::Gpl;
    QTest::newRow("notices") << AboutInfo::ThirdPartyNotices;
    QTest::newRow("font licence") << AboutInfo::FontLicense;
}

void TestAboutInfo::documentsAreNotEmpty()
{
    QFETCH(AboutInfo::Document, document);
    AboutInfo info;
    const QStringList blocks = info.documentBlocks(document);
    QVERIFY2(!blocks.isEmpty(), "the text is missing");
    qsizetype size = 0;
    for (const QString &block : blocks) {
        QVERIFY(!block.trimmed().isEmpty());
        size += block.size();
    }
    QVERIFY2(size > 3000, "the text is (nearly) empty");
}

void TestAboutInfo::lgplStartsWithItsTitle()
{
    AboutInfo info;
    const QStringList blocks = info.documentBlocks(AboutInfo::Lgpl);
    QVERIFY(blocks.first().startsWith(QStringLiteral("GNU LESSER GENERAL PUBLIC LICENSE")));
    QVERIFY(blocks.first().contains(QStringLiteral("Version 3, 29 June 2007")));
}

void TestAboutInfo::gplStartsWithItsTitle()
{
    AboutInfo info;
    const QStringList blocks = info.documentBlocks(AboutInfo::Gpl);
    QVERIFY(blocks.first().startsWith(QStringLiteral("GNU GENERAL PUBLIC LICENSE")));
    QVERIFY(blocks.first().contains(QStringLiteral("Version 3, 29 June 2007")));
}

void TestAboutInfo::officialTextsAreJoinedToParagraphs()
{
    // The official text wraps at 80 columns; on the screen the paragraphs wrap at the width of the phone
    AboutInfo info;
    for (const QString &block : info.documentBlocks(AboutInfo::Gpl)) {
        for (const QString &paragraph : block.split(QStringLiteral("\n\n")))
            QVERIFY2(!paragraph.contains(QLatin1Char('\n')), qPrintable(paragraph.left(60)));
    }
    // ... and nothing is lost: the last words of the text are still there
    QVERIFY(info.documentBlocks(AboutInfo::Gpl).last().contains(QStringLiteral("GNU Lesser General Public License")));
}

void TestAboutInfo::noticesKeepTheirLayout()
{
    AboutInfo info;
    const QStringList blocks = info.documentBlocks(AboutInfo::ThirdPartyNotices);
    QVERIFY(blocks.first().startsWith(QStringLiteral("THIRD-PARTY NOTICES")));
    // The list of components has one line per fact
    QVERIFY(blocks.join(QLatin1Char('\n')).contains(QStringLiteral("  Part of: qtbase\n")));
}

// The handwriting font (SPEC.MD 3.17 point 9): its licence is shown with the copyright line of the author, and the
// third-party notices list it
void TestAboutInfo::fontNoticeIsShown()
{
    AboutInfo info;
    const QString licence = info.documentBlocks(AboutInfo::FontLicense).join(QLatin1Char('\n'));
    QVERIFY(licence.contains(QStringLiteral("Copyright (c) 2010-2012 Patrick Wagesreiter")));
    QVERIFY(licence.contains(QStringLiteral("SIL OPEN FONT LICENSE Version 1.1")));

    const QString notices = info.documentBlocks(AboutInfo::ThirdPartyNotices).join(QLatin1Char('\n'));
    QVERIFY(notices.contains(QStringLiteral("* Patrick Hand")));
    QVERIFY(notices.contains(QStringLiteral("Licence: OFL-1.1")));
}

void TestAboutInfo::noticesProseIsJoinedAndRulesAreShort()
{
    const QString longRule(78, QLatin1Char('='));
    const QString shortRule(40, QLatin1Char('='));
    QCOMPARE(AboutInfo::tidyNoticeParagraph(QStringLiteral("TITLE\n%1\nsome prose\nthat continues").arg(longRule)),
             QStringLiteral("TITLE\n%1\nsome prose that continues").arg(shortRule));
    // Lists keep their lines
    const QString list = QStringLiteral("* name 1.0\n  Part of: qtbase\n  Licence: MIT");
    QCOMPARE(AboutInfo::tidyNoticeParagraph(list), list);
    // A short rule stays as it is
    QCOMPARE(AboutInfo::tidyNoticeParagraph(QStringLiteral("--------------")), QStringLiteral("--------------"));

    AboutInfo info;
    for (const QString &block : info.documentBlocks(AboutInfo::ThirdPartyNotices))
        QVERIFY(!block.contains(QString(41, QLatin1Char('='))));
}

void TestAboutInfo::missingDocumentGivesNothing()
{
    const QString directory = AboutInfo::licenseDirectory();
    AboutInfo::setLicenseDirectory(projectDir().filePath(QStringLiteral("no-such-folder")));
    AboutInfo info;
    QVERIFY(info.documentBlocks(AboutInfo::Lgpl).isEmpty());
    QVERIFY(AboutInfo::freewareTerms(QStringLiteral("en")).isEmpty());
    AboutInfo::setLicenseDirectory(directory);
}

void TestAboutInfo::freewareTermsInBothLanguages()
{
    const QString english = AboutInfo::freewareTerms(QStringLiteral("en"));
    const QString czech = AboutInfo::freewareTerms(QStringLiteral("cs"));
    QVERIFY(english.startsWith(QStringLiteral("Pivníček 2.0 is freeware.")));
    QVERIFY(english.contains(QStringLiteral("GNU LGPL version 3")));
    QVERIFY(!english.contains(QStringLiteral("Podmínky")));
    QVERIFY(czech.startsWith(QStringLiteral("Pivníček 2.0 je freeware.")));
    QVERIFY(czech.contains(QStringLiteral("GNU LGPL verze 3")));
    QVERIFY(!czech.contains(QStringLiteral("is freeware")));
    // The paragraphs are joined, the paragraph breaks stay
    QVERIFY(!english.contains(QStringLiteral("\n \n")));
    QCOMPARE(english.count(QStringLiteral("\n\n")), 2);
    QCOMPARE(czech.count(QStringLiteral("\n\n")), 2);
    // Anything but Czech is English
    QCOMPARE(AboutInfo::freewareTerms(QStringLiteral("de")), english);
}

void TestAboutInfo::freewareTermsFollowTheLocale()
{
    const QLocale saved;
    AboutInfo info;
    QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));
    QCOMPARE(info.freewareTerms(), AboutInfo::freewareTerms(QStringLiteral("cs")));
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
    QCOMPARE(info.freewareTerms(), AboutInfo::freewareTerms(QStringLiteral("en")));
    QLocale::setDefault(saved);
}

void TestAboutInfo::paragraphsAreSplitAtBlankLines()
{
    const QString text = QStringLiteral("  one\n   two\r\n\n\n three\n\n  \nfour\n");
    QCOMPARE(AboutInfo::paragraphs(text, true),
             (QStringList { QStringLiteral("one two"), QStringLiteral("three"), QStringLiteral("four") }));
    QCOMPARE(AboutInfo::paragraphs(text, false),
             (QStringList { QStringLiteral("  one\n   two"), QStringLiteral(" three"), QStringLiteral("four") }));
    QVERIFY(AboutInfo::paragraphs(QString(), true).isEmpty());
}

void TestAboutInfo::blocksGroupParagraphs()
{
    const QStringList paragraphs { QStringLiteral("aaaa"), QStringLiteral("bbbb"), QStringLiteral("cccc") };
    QCOMPARE(AboutInfo::blocks(paragraphs, 100), QStringList { QStringLiteral("aaaa\n\nbbbb\n\ncccc") });
    QCOMPARE(AboutInfo::blocks(paragraphs, 10),
             (QStringList { QStringLiteral("aaaa\n\nbbbb"), QStringLiteral("cccc") }));
    // A paragraph longer than the limit is a block of its own
    QCOMPARE(AboutInfo::blocks({ QStringLiteral("aaaaaaaaaa"), QStringLiteral("b") }, 5),
             (QStringList { QStringLiteral("aaaaaaaaaa"), QStringLiteral("b") }));
    QVERIFY(AboutInfo::blocks({}, 100).isEmpty());
}

QTEST_APPLESS_MAIN(TestAboutInfo)

#include "tst_aboutinfo.moc"

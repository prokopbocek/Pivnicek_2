// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QtTest>

// Licence compliance (SPEC.MD, section 2.5): the free Qt licence (LGPLv3) allows only some Qt modules. This test
// reads the allow-list (tools/qt-module-allowlist.txt) and checks that
//  - every Qt component in a CMakeLists.txt (find_package, Qt6::<name>) is on it,
//  - no QML import and no C++ include uses a denied module,
//  - the checks themselves reject the GPL-only modules (so that they cannot silently stop working),
//  - the licence texts of LICENSES/ exist and are not empty, and are compiled into the application (About screen).

namespace {

struct AllowList
{
    QStringList components;
    QStringList permissions;
    QStringList deny;
};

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

AllowList readAllowList()
{
    AllowList result;
    const QString text = readText(projectDir().filePath(QStringLiteral("tools/qt-module-allowlist.txt")));
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;
        const qsizetype space = line.indexOf(QRegularExpression(QStringLiteral("\\s")));
        if (space < 0)
            continue;
        const QString kind = line.left(space);
        const QString pattern = line.mid(space).trimmed();
        if (kind == QLatin1String("component"))
            result.components.append(pattern);
        else if (kind == QLatin1String("permission"))
            result.permissions.append(pattern);
        else if (kind == QLatin1String("deny"))
            result.deny.append(pattern);
    }
    return result;
}

// Patterns use '*' as a wildcard and ignore case (as in check-apk-libraries.ps1)
bool matchesAny(const QString &name, const QStringList &patterns)
{
    for (const QString &pattern : patterns) {
        QRegularExpression regex(QRegularExpression::wildcardToRegularExpression(pattern),
                                 QRegularExpression::CaseInsensitiveOption);
        if (regex.match(name).hasMatch())
            return true;
    }
    return false;
}

// Qt modules named in a CMakeLists.txt: the COMPONENTS of find_package(Qt6 ...) and the Qt6::<name> targets
QStringList cmakeComponents(const QString &cmakeText)
{
    QStringList result;

    static const QRegularExpression findPackage(QStringLiteral("find_package\\s*\\(\\s*Qt6\\b([^)]*)\\)"),
                                                QRegularExpression::CaseInsensitiveOption);
    auto it = findPackage.globalMatch(cmakeText);
    while (it.hasNext()) {
        const QString arguments = it.next().captured(1);
        const qsizetype start = arguments.indexOf(QStringLiteral("COMPONENTS"));
        if (start < 0)
            continue;
        const QStringList words = arguments.mid(start + 10).split(QRegularExpression(QStringLiteral("\\s+")),
                                                                  Qt::SkipEmptyParts);
        for (const QString &word : words) {
            if (word == QLatin1String("OPTIONAL_COMPONENTS"))
                continue;
            result.append(word);
        }
    }

    static const QRegularExpression target(QStringLiteral("\\bQt6::(\\w+)"));
    auto targets = target.globalMatch(cmakeText);
    while (targets.hasNext())
        result.append(targets.next().captured(1));

    result.removeDuplicates();
    return result;
}

QStringList forbiddenComponents(const QString &cmakeText, const AllowList &allow)
{
    QStringList forbidden;
    for (const QString &component : cmakeComponents(cmakeText)) {
        // A deny entry always wins over an allow entry
        if (matchesAny(component, allow.deny) || !allow.components.contains(component, Qt::CaseInsensitive))
            forbidden.append(component);
    }
    return forbidden;
}

// The permissions that android/AndroidManifest.xml requests itself (an entry with tools:node="remove" asks for nothing)
QStringList manifestPermissions(const QString &manifestText)
{
    QStringList result;
    static const QRegularExpression tag(QStringLiteral("<uses-permission\\b[^>]*>"));
    static const QRegularExpression name(QStringLiteral("android:name=\"([^\"]+)\""));
    auto it = tag.globalMatch(manifestText);
    while (it.hasNext()) {
        const QString element = it.next().captured(0);
        if (element.contains(QLatin1String("tools:node=\"remove\"")))
            continue;
        const QRegularExpressionMatch match = name.match(element);
        if (match.hasMatch())
            result.append(match.captured(1));
    }
    return result;
}

QStringList forbiddenPermissions(const QStringList &permissions, const AllowList &allow)
{
    QStringList forbidden;
    for (const QString &permission : permissions) {
        if (matchesAny(permission, allow.deny) || !matchesAny(permission, allow.permissions))
            forbidden.append(permission);
    }
    return forbidden;
}

// The files of the project that can use Qt modules (the build and test trees are not part of the project)
QStringList projectFiles(const QStringList &nameFilters)
{
    const QString root = QDir::cleanPath(projectDir().absolutePath());
    QStringList result;
    QDirIterator it(root, nameFilters, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const QString relative = path.mid(root.size() + 1);
        if (relative.startsWith(QLatin1String("tmp/")) || relative.startsWith(QLatin1String("bin/"))
            || relative.startsWith(QLatin1String("tools/.spdx-cache/")))
            continue;
        result.append(path);
    }
    return result;
}

} // namespace

class TestLicensing : public QObject
{
    Q_OBJECT

private slots:
    void allowListIsRead();
    void cmakeComponentsAreAllowed();
    void checkRejectsGplOnlyModules_data();
    void checkRejectsGplOnlyModules();
    void checkAcceptsTheUsedModules();
    void denyWinsOverAllow();
    void qmlImportsAreAllowed();
    void cppIncludesAreAllowed();
    void manifestPermissionsAreAllowed();
    void onlyTheNotificationPermissionIsRequested();
    void permissionAuditRejectsOtherPermissions();
    void licenseTextsExist_data();
    void licenseTextsExist();
    void licenseTextsAreBundled_data();
    void licenseTextsAreBundled();
    void lgplTextHasItsTitle();
    void gplTextHasItsTitle();
    void fontIsBundledWithItsLicence();
};

void TestLicensing::allowListIsRead()
{
    const AllowList allow = readAllowList();
    QVERIFY2(allow.components.contains(QStringLiteral("Core")), "the allow-list is missing or empty");
    QVERIFY(allow.components.contains(QStringLiteral("Quick")));
    QVERIFY(!allow.deny.isEmpty());
}

void TestLicensing::cmakeComponentsAreAllowed()
{
    const AllowList allow = readAllowList();
    const QStringList files = projectFiles({ QStringLiteral("CMakeLists.txt") });
    QVERIFY2(files.size() >= 2, "CMakeLists.txt files not found");
    for (const QString &file : files) {
        const QStringList forbidden = forbiddenComponents(readText(file), allow);
        QVERIFY2(forbidden.isEmpty(),
                 qPrintable(QStringLiteral("%1 uses Qt components that are not allowed (tools/qt-module-allowlist.txt, "
                                           "MD files/LICENSING.md 2.5): %2").arg(file, forbidden.join(QLatin1String(", ")))));
    }
}

void TestLicensing::checkRejectsGplOnlyModules_data()
{
    QTest::addColumn<QString>("component");
    for (const char *name : { "Charts", "ChartsQml", "Quick3D", "Quick3DUtils", "Quick3DRuntimeRender",
                              "QuickTimeline", "NetworkAuth", "DataVisualization", "VirtualKeyboard",
                              "Designer", "QmlLint", "Multimedia" })
        QTest::newRow(name) << QString::fromLatin1(name);
}

void TestLicensing::checkRejectsGplOnlyModules()
{
    QFETCH(QString, component);
    const AllowList allow = readAllowList();

    // The check must fail for find_package ...
    const QString findPackage = QStringLiteral("find_package(Qt6 6.9 REQUIRED COMPONENTS Quick %1)").arg(component);
    QCOMPARE(forbiddenComponents(findPackage, allow), QStringList { component });
    // ... also over several lines ...
    const QString multiline = QStringLiteral("find_package(Qt6 6.9 REQUIRED COMPONENTS\n    Core\n    %1\n)").arg(component);
    QCOMPARE(forbiddenComponents(multiline, allow), QStringList { component });
    // ... and for a target in target_link_libraries
    const QString link = QStringLiteral("target_link_libraries(app PRIVATE Qt6::Quick Qt6::%1)").arg(component);
    QCOMPARE(forbiddenComponents(link, allow), QStringList { component });
}

void TestLicensing::checkAcceptsTheUsedModules()
{
    const AllowList allow = readAllowList();
    const QString text = QStringLiteral(
        "find_package(Qt6 6.9 REQUIRED COMPONENTS Quick QuickControls2 Sql LinguistTools)\n"
        "target_link_libraries(app PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Sql Qt6::Svg Qt6::Test)\n");
    QCOMPARE(forbiddenComponents(text, allow), QStringList());
}

void TestLicensing::denyWinsOverAllow()
{
    AllowList allow = readAllowList();
    allow.components.append(QStringLiteral("Charts")); // a mistake in the allow-list must not let it through
    QCOMPARE(forbiddenComponents(QStringLiteral("find_package(Qt6 COMPONENTS Charts)"), allow),
             QStringList { QStringLiteral("Charts") });
}

void TestLicensing::qmlImportsAreAllowed()
{
    const AllowList allow = readAllowList();
    static const QRegularExpression import(QStringLiteral("^\\s*import\\s+(Qt[\\w.]*)"),
                                           QRegularExpression::MultilineOption);
    const QStringList files = projectFiles({ QStringLiteral("*.qml") });
    QVERIFY2(!files.isEmpty(), "no QML files found");
    for (const QString &file : files) {
        auto it = import.globalMatch(readText(file));
        while (it.hasNext()) {
            const QString module = it.next().captured(1);
            QVERIFY2(!matchesAny(module, allow.deny),
                     qPrintable(QStringLiteral("%1 imports %2, which is not allowed (MD files/LICENSING.md 2.5)").arg(file, module)));
        }
    }
    // The check itself
    QVERIFY(matchesAny(QStringLiteral("QtQuick3D"), allow.deny));
    QVERIFY(matchesAny(QStringLiteral("QtCharts"), allow.deny));
    QVERIFY(matchesAny(QStringLiteral("QtQuick.Timeline"), allow.deny));
    QVERIFY(!matchesAny(QStringLiteral("QtQuick.Controls"), allow.deny));
}

void TestLicensing::cppIncludesAreAllowed()
{
    const AllowList allow = readAllowList();
    static const QRegularExpression include(QStringLiteral("^\\s*#\\s*include\\s*<(Qt\\w+)[/>]"),
                                            QRegularExpression::MultilineOption);
    const QStringList files = projectFiles({ QStringLiteral("*.cpp"), QStringLiteral("*.h") });
    QVERIFY2(!files.isEmpty(), "no C++ files found");
    for (const QString &file : files) {
        auto it = include.globalMatch(readText(file));
        while (it.hasNext()) {
            const QString module = it.next().captured(1);
            QVERIFY2(!matchesAny(module, allow.deny),
                     qPrintable(QStringLiteral("%1 includes %2, which is not allowed (MD files/LICENSING.md 2.5)").arg(file, module)));
        }
    }
    QVERIFY(matchesAny(QStringLiteral("QtQuick3D"), allow.deny));
}

void TestLicensing::manifestPermissionsAreAllowed()
{
    const AllowList allow = readAllowList();
    const QString manifest = readText(projectDir().filePath(QStringLiteral("android/AndroidManifest.xml")));
    QVERIFY2(!manifest.isEmpty(), "android/AndroidManifest.xml is missing");
    const QStringList forbidden = forbiddenPermissions(manifestPermissions(manifest), allow);
    QVERIFY2(forbidden.isEmpty(), qPrintable(QStringLiteral("the manifest requests permissions that are not allowed "
                                                            "(tools/qt-module-allowlist.txt): %1")
                                                 .arg(forbidden.join(QLatin1String(", ")))));
}

void TestLicensing::onlyTheNotificationPermissionIsRequested()
{
    // SPEC.MD 3.16: the reminders need POST_NOTIFICATIONS, the application asks for nothing else
    const QString manifest = readText(projectDir().filePath(QStringLiteral("android/AndroidManifest.xml")));
    QCOMPARE(manifestPermissions(manifest), QStringList { QStringLiteral("android.permission.POST_NOTIFICATIONS") });
    QVERIFY(manifest.contains(QLatin1String("cz.prokopbocek.pivnicek2.ReminderReceiver")));
    QVERIFY(QFileInfo::exists(
        projectDir().filePath(QStringLiteral("android/src/cz/prokopbocek/pivnicek2/ReminderReceiver.java"))));
}

void TestLicensing::permissionAuditRejectsOtherPermissions()
{
    const AllowList allow = readAllowList();
    QVERIFY(matchesAny(QStringLiteral("android.permission.POST_NOTIFICATIONS"), allow.permissions));
    const QStringList others = { QStringLiteral("android.permission.INTERNET"),
                                 QStringLiteral("android.permission.ACCESS_NETWORK_STATE"),
                                 QStringLiteral("android.permission.WRITE_EXTERNAL_STORAGE"),
                                 QStringLiteral("android.permission.SCHEDULE_EXACT_ALARM"),
                                 QStringLiteral("android.permission.CAMERA") };
    QCOMPARE(forbiddenPermissions(others, allow), others);
    QCOMPARE(forbiddenPermissions({ QStringLiteral("android.permission.POST_NOTIFICATIONS") }, allow), QStringList());
}

void TestLicensing::licenseTextsExist_data()
{
    QTest::addColumn<QString>("file");
    for (const char *name : { "LGPL-3.0.txt", "GPL-3.0.txt", "FREEWARE.txt", "THIRD_PARTY_NOTICES.txt", "OFL-1.1.txt" })
        QTest::newRow(name) << QString::fromLatin1(name);
}

void TestLicensing::licenseTextsExist()
{
    QFETCH(QString, file);
    const QString text = readText(projectDir().filePath(QStringLiteral("LICENSES/") + file));
    QVERIFY2(text.trimmed().size() > 500, qPrintable(file + QStringLiteral(" is missing or (nearly) empty")));
}

void TestLicensing::licenseTextsAreBundled_data()
{
    QTest::addColumn<QString>("file");
    for (const char *name : { "LGPL-3.0.txt", "GPL-3.0.txt", "FREEWARE.txt", "THIRD_PARTY_NOTICES.txt", "OFL-1.1.txt" })
        QTest::newRow(name) << QString::fromLatin1(name);
}

// The About screen shows the texts from the resources of the application, so they cannot be missing from the package
void TestLicensing::licenseTextsAreBundled()
{
    QFETCH(QString, file);
    const QString cmake = readText(projectDir().filePath(QStringLiteral("CMakeLists.txt")));
    const qsizetype list = cmake.indexOf(QStringLiteral("set(PIVNICEK_LICENSE_FILES"));
    QVERIFY2(list >= 0, "CMakeLists.txt does not bundle the licence texts (PIVNICEK_LICENSE_FILES)");
    const QString files = cmake.mid(list, cmake.indexOf(QLatin1Char(')'), list) - list);
    QVERIFY2(files.contains(file), qPrintable(file + QStringLiteral(" is not compiled into the application")));
    QVERIFY2(cmake.contains(QStringLiteral("${PIVNICEK_LICENSE_RESOURCES}")),
             "the licence texts are not added to the resources of the QML module");
}

void TestLicensing::lgplTextHasItsTitle()
{
    const QString text = readText(projectDir().filePath(QStringLiteral("LICENSES/LGPL-3.0.txt")));
    QVERIFY(text.trimmed().startsWith(QStringLiteral("GNU LESSER GENERAL PUBLIC LICENSE")));
    QVERIFY(text.contains(QStringLiteral("Version 3, 29 June 2007")));
}

void TestLicensing::gplTextHasItsTitle()
{
    const QString text = readText(projectDir().filePath(QStringLiteral("LICENSES/GPL-3.0.txt")));
    QVERIFY(text.trimmed().startsWith(QStringLiteral("GNU GENERAL PUBLIC LICENSE")));
    QVERIFY(text.contains(QStringLiteral("Version 3, 29 June 2007")));
}

// The handwriting font of the total of the beer check (SPEC.MD 3.17 point 9): the file is in the resources, its licence
// (SIL OFL 1.1) carries the copyright line of the author and is part of the notices, and the COPYRIGHT note says that
// the font is not the work of the author of the application
void TestLicensing::fontIsBundledWithItsLicence()
{
    const QString font = QStringLiteral("resources/fonts/PatrickHand-Regular.ttf");
    QFileInfo fontFile(projectDir().filePath(font));
    QVERIFY2(fontFile.exists() && fontFile.size() > 10000, "the handwriting font file is missing");
    QVERIFY(fontFile.size() < 500 * 1024); // a small file

    const QString cmake = readText(projectDir().filePath(QStringLiteral("CMakeLists.txt")));
    QVERIFY2(cmake.contains(font), "the font is not added to the resources of the QML module");
    QVERIFY(cmake.contains(QStringLiteral("${PIVNICEK_FONT_FILE}")));

    const QString licence = readText(projectDir().filePath(QStringLiteral("LICENSES/OFL-1.1.txt")));
    QVERIFY(licence.contains(QStringLiteral("SIL OPEN FONT LICENSE Version 1.1")));
    QVERIFY(licence.contains(QStringLiteral("Copyright (c) 2010-2012 Patrick Wagesreiter")));

    const QString notices = readText(projectDir().filePath(QStringLiteral("LICENSES/THIRD_PARTY_NOTICES.txt")));
    QVERIFY(notices.contains(QStringLiteral("Patrick Hand")));
    QVERIFY(notices.contains(QStringLiteral("--- OFL-1.1 ---")));

    QVERIFY(readText(projectDir().filePath(QStringLiteral("COPYRIGHT"))).contains(QStringLiteral("Patrick Hand")));
}

QTEST_APPLESS_MAIN(TestLicensing)

#include "tst_licensing.moc"

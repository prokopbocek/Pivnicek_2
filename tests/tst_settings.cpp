// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "appsettings.h"
#include "database.h"
#include "testhelpers.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

class TstSettings : public QObject
{
    Q_OBJECT

private slots:
    void init() { QVERIFY(m_dir.isValid()); m_path = m_dir.filePath(QStringLiteral("test.db")); }
    void cleanup() { QFile::remove(m_path); }

    void resolveLanguage_data()
    {
        QTest::addColumn<QString>("system");
        QTest::addColumn<QString>("setting");
        QTest::addColumn<QString>("expected");

        // The system decides: Czech only for a Czech system
        QTest::newRow("cs") << "cs" << "system" << "cs";
        QTest::newRow("cs_CZ") << "cs_CZ" << "system" << "cs";
        QTest::newRow("cs-CZ") << "cs-CZ" << "system" << "cs";
        QTest::newRow("CS_cz") << "CS_cz" << "system" << "cs";
        QTest::newRow("sk") << "sk" << "system" << "en";
        QTest::newRow("sk_SK") << "sk_SK" << "system" << "en";
        QTest::newRow("csb") << "csb" << "system" << "en";
        QTest::newRow("en_US") << "en_US" << "system" << "en";
        QTest::newRow("en_GB") << "en_GB" << "system" << "en";
        QTest::newRow("de") << "de" << "system" << "en";
        QTest::newRow("empty") << "" << "system" << "en";
        QTest::newRow("C") << "C" << "system" << "en";

        // An explicit choice wins
        QTest::newRow("cs, force en") << "cs_CZ" << "en" << "en";
        QTest::newRow("de, force cs") << "de" << "cs" << "cs";
        QTest::newRow("empty, force cs") << "" << "cs" << "cs";
        QTest::newRow("en_US, force cs") << "en_US" << "cs" << "cs";
        QTest::newRow("cs, force cs") << "cs_CZ" << "cs" << "cs";

        // An unknown setting is the system
        QTest::newRow("cs, unknown") << "cs_CZ" << "fr" << "cs";
        QTest::newRow("de, unknown") << "de" << "fr" << "en";
        QTest::newRow("de, empty setting") << "de" << "" << "en";
    }

    void resolveLanguage()
    {
        QFETCH(QString, system);
        QFETCH(QString, setting);
        QFETCH(QString, expected);
        QCOMPARE(AppSettings::resolveLanguage(system, setting), expected);
    }

    void defaultsAreSystem()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        AppSettings settings;
        QCOMPARE(settings.theme(), QStringLiteral("system"));
        QCOMPARE(settings.language(), QStringLiteral("system"));
        QCOMPARE(settings.alcoholMetering(), QStringLiteral("continuous"));
    }

    void alcoholMeteringFallsBackToContinuous()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(TestHelpers::setSetting(db, AppSettings::alcoholMeteringKey(), QStringLiteral("sometimes")));
        AppSettings settings;
        QCOMPARE(settings.alcoholMetering(), AppSettings::continuousValue());

        // An unknown value is not accepted, either
        settings.setAlcoholMetering(AppSettings::immediateValue());
        settings.setAlcoholMetering(QStringLiteral("sometimes"));
        QCOMPARE(settings.alcoholMetering(), AppSettings::continuousValue());
        QCOMPARE(TestHelpers::setting(db, AppSettings::alcoholMeteringKey()), std::optional<QString>(AppSettings::continuousValue()));
    }

    void alcoholMeteringPersistsAndSignalsOnlyARealChange()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            AppSettings settings;
            QSignalSpy spy(&settings, &AppSettings::alcoholMeteringChanged);
            settings.setAlcoholMetering(QStringLiteral("continuous")); // already so
            QCOMPARE(spy.count(), 0);
            settings.setAlcoholMetering(QStringLiteral("immediate"));
            QCOMPARE(spy.count(), 1);
            settings.setAlcoholMetering(QStringLiteral("immediate"));
            QCOMPARE(spy.count(), 1);
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        AppSettings settings;
        QCOMPARE(settings.alcoholMetering(), QStringLiteral("immediate"));
    }

    void notificationsAreOnByDefault()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        AppSettings settings;
        QVERIFY(settings.notifications());
    }

    void anUnknownNotificationsValueMeansOn()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(TestHelpers::setSetting(db, AppSettings::notificationsKey(), QStringLiteral("maybe")));
        AppSettings settings;
        QVERIFY(settings.notifications());
        QVERIFY(AppSettings::notificationsFromValue(QString()));
        QVERIFY(!AppSettings::notificationsFromValue(QStringLiteral("off")));
    }

    void notificationsPersistAndSignalOnlyARealChange()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            AppSettings settings;
            QSignalSpy spy(&settings, &AppSettings::notificationsChanged);
            settings.setNotifications(true); // already so
            QCOMPARE(spy.count(), 0);
            settings.setNotifications(false);
            QCOMPARE(spy.count(), 1);
            settings.setNotifications(false);
            QCOMPARE(spy.count(), 1);
        }
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            AppSettings settings;
            QVERIFY(!settings.notifications());
            settings.setNotifications(true);
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        AppSettings settings;
        QVERIFY(settings.notifications());
    }

    void bothSettingsPersist()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            AppSettings settings;
            QSignalSpy themeSpy(&settings, &AppSettings::themeChanged);
            QSignalSpy languageSpy(&settings, &AppSettings::languageChanged);
            settings.setTheme(QStringLiteral("dark"));
            settings.setLanguage(QStringLiteral("cs"));
            QCOMPARE(settings.theme(), QStringLiteral("dark"));
            QCOMPARE(settings.language(), QStringLiteral("cs"));
            QCOMPARE(themeSpy.count(), 1);
            QCOMPARE(languageSpy.count(), 1);

            // The same value again is not a change
            settings.setTheme(QStringLiteral("dark"));
            settings.setLanguage(QStringLiteral("cs"));
            QCOMPARE(themeSpy.count(), 1);
            QCOMPARE(languageSpy.count(), 1);
        }
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            AppSettings settings;
            QCOMPARE(settings.theme(), QStringLiteral("dark"));
            QCOMPARE(settings.language(), QStringLiteral("cs"));

            // Back to the system: stored, too
            settings.setTheme(QStringLiteral("system"));
            settings.setLanguage(QStringLiteral("en"));
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        AppSettings settings;
        QCOMPARE(settings.theme(), QStringLiteral("system"));
        QCOMPARE(settings.language(), QStringLiteral("en"));
        QCOMPARE(TestHelpers::setting(db, AppSettings::themeKey()), std::optional<QString>(QStringLiteral("system")));
    }

    void unknownStoredValuesFallBackToSystem()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(TestHelpers::setSetting(db, AppSettings::themeKey(), QStringLiteral("blue")));
        QVERIFY(TestHelpers::setSetting(db, AppSettings::languageKey(), QStringLiteral("fr")));
        AppSettings settings;
        QCOMPARE(settings.theme(), QStringLiteral("system"));
        QCOMPARE(settings.language(), QStringLiteral("system"));
    }

    void unknownValuesAreNotAccepted()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        AppSettings settings;
        settings.setTheme(QStringLiteral("light"));
        settings.setLanguage(QStringLiteral("en"));

        // An unknown value means "system"
        QSignalSpy themeSpy(&settings, &AppSettings::themeChanged);
        settings.setTheme(QStringLiteral("blue"));
        settings.setLanguage(QStringLiteral("fr"));
        QCOMPARE(settings.theme(), QStringLiteral("system"));
        QCOMPARE(settings.language(), QStringLiteral("system"));
        QCOMPARE(themeSpy.count(), 1);
        QCOMPARE(TestHelpers::setting(db, AppSettings::themeKey()), std::optional<QString>(QStringLiteral("system")));
        QCOMPARE(TestHelpers::setting(db, AppSettings::languageKey()), std::optional<QString>(QStringLiteral("system")));
    }

    void settingsDoNotTouchTheMenuSeededFlag()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(TestHelpers::setSetting(db, QStringLiteral("menu_seeded"), QStringLiteral("1")));
        AppSettings settings;
        settings.setLanguage(QStringLiteral("cs"));
        QCOMPARE(TestHelpers::setting(db, QStringLiteral("menu_seeded")), std::optional<QString>(QStringLiteral("1")));
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstSettings)
#include "tst_settings.moc"

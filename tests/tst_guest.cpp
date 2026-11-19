// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"
#include "guesteditor.h"

#include <QSignalSpy>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

namespace {

const QString connectionName = QStringLiteral("tst_guest_raw");

// The values of a valid guest dialog; a test replaces the one it checks
struct Values
{
    QString name = QStringLiteral("Anna");
    QVariant age = QStringLiteral("34");
    int gender = GuestEditor::Female;
    QVariant weight = QStringLiteral("62,5");
    QVariant height = QStringLiteral("168");
    QVariant grace = QStringLiteral("15");
    QVariant average = QStringLiteral("25");
    QVariant threshold = QStringLiteral("0,4");

    int validate(const GuestEditor &editor) const
    {
        return editor.validate(name, age, gender, weight, height, grace, average, threshold);
    }
    int save(GuestEditor &editor) const
    {
        return editor.save(name, age, gender, weight, height, grace, average, threshold);
    }
};

} // namespace

class TstGuest : public QObject
{
    Q_OBJECT

private slots:
    void init() { QVERIFY(m_dir.isValid()); m_path = m_dir.filePath(QStringLiteral("test.db")); }
    void cleanup() { QFile::remove(m_path); }

    void validate_data()
    {
        QTest::addColumn<QString>("field");
        QTest::addColumn<QVariant>("value");
        QTest::addColumn<int>("expected");

        const int ok = 0;
        QTest::newRow("name") << "name" << QVariant("Bob") << ok;
        QTest::newRow("name is trimmed, blank is invalid") << "name" << QVariant("   ") << int(GuestEditor::NameInvalid);
        QTest::newRow("empty name") << "name" << QVariant("") << int(GuestEditor::NameInvalid);

        QTest::newRow("age 17") << "age" << QVariant("17") << int(GuestEditor::AgeInvalid);
        QTest::newRow("age 18") << "age" << QVariant("18") << ok;
        QTest::newRow("age 100") << "age" << QVariant("100") << ok;
        QTest::newRow("age 101") << "age" << QVariant("101") << int(GuestEditor::AgeInvalid);
        QTest::newRow("age negative") << "age" << QVariant("-5") << int(GuestEditor::AgeInvalid);
        QTest::newRow("age text") << "age" << QVariant("abc") << int(GuestEditor::AgeInvalid);
        QTest::newRow("age fraction") << "age" << QVariant("30,5") << int(GuestEditor::AgeInvalid);
        QTest::newRow("age empty") << "age" << QVariant("") << int(GuestEditor::AgeInvalid);
        QTest::newRow("age null") << "age" << QVariant() << int(GuestEditor::AgeInvalid);
        QTest::newRow("age as number") << "age" << QVariant(40) << ok;

        QTest::newRow("weight 39.9") << "weight" << QVariant("39,9") << int(GuestEditor::WeightInvalid);
        QTest::newRow("weight 40") << "weight" << QVariant("40") << ok;
        QTest::newRow("weight 400") << "weight" << QVariant("400") << ok;
        QTest::newRow("weight 400.1") << "weight" << QVariant("400,1") << int(GuestEditor::WeightInvalid);
        QTest::newRow("weight comma") << "weight" << QVariant("70,5") << ok;
        QTest::newRow("weight point") << "weight" << QVariant("70.5") << ok;
        QTest::newRow("weight text") << "weight" << QVariant("heavy") << int(GuestEditor::WeightInvalid);
        QTest::newRow("weight with unit") << "weight" << QVariant("70 kg") << int(GuestEditor::WeightInvalid);
        QTest::newRow("weight empty") << "weight" << QVariant("  ") << int(GuestEditor::WeightInvalid);

        QTest::newRow("height 139") << "height" << QVariant("139") << int(GuestEditor::HeightInvalid);
        QTest::newRow("height 140") << "height" << QVariant("140") << ok;
        QTest::newRow("height 220") << "height" << QVariant("220") << ok;
        QTest::newRow("height 221") << "height" << QVariant("221") << int(GuestEditor::HeightInvalid);
        QTest::newRow("height fraction") << "height" << QVariant("180.5") << int(GuestEditor::HeightInvalid);
        QTest::newRow("height empty") << "height" << QVariant("") << int(GuestEditor::HeightInvalid);

        QTest::newRow("grace -1") << "grace" << QVariant("-1") << int(GuestEditor::BeerGraceInvalid);
        QTest::newRow("grace 0") << "grace" << QVariant("0") << ok;
        QTest::newRow("grace 1000") << "grace" << QVariant("1000") << ok;
        QTest::newRow("grace 1001") << "grace" << QVariant("1001") << int(GuestEditor::BeerGraceInvalid);
        QTest::newRow("grace text") << "grace" << QVariant("soon") << int(GuestEditor::BeerGraceInvalid);
        QTest::newRow("grace empty") << "grace" << QVariant("") << int(GuestEditor::BeerGraceInvalid);

        QTest::newRow("average 0") << "average" << QVariant("0") << int(GuestEditor::AvgBeerInvalid);
        QTest::newRow("average 1") << "average" << QVariant("1") << ok;
        QTest::newRow("average 1000") << "average" << QVariant("1000") << ok;
        QTest::newRow("average 1001") << "average" << QVariant("1001") << int(GuestEditor::AvgBeerInvalid);
        QTest::newRow("average fraction") << "average" << QVariant("12,5") << int(GuestEditor::AvgBeerInvalid);
        QTest::newRow("average text") << "average" << QVariant("x") << int(GuestEditor::AvgBeerInvalid);
        QTest::newRow("average empty") << "average" << QVariant("") << int(GuestEditor::AvgBeerInvalid);

        QTest::newRow("threshold -0.1") << "threshold" << QVariant("-0,1") << int(GuestEditor::SobrietyInvalid);
        QTest::newRow("threshold 0") << "threshold" << QVariant("0") << ok;
        QTest::newRow("threshold comma") << "threshold" << QVariant("0,5") << ok;
        QTest::newRow("threshold point") << "threshold" << QVariant("0.5") << ok;
        QTest::newRow("threshold 1") << "threshold" << QVariant("1") << ok;
        QTest::newRow("threshold 1.1") << "threshold" << QVariant("1,1") << int(GuestEditor::SobrietyInvalid);
        QTest::newRow("threshold text") << "threshold" << QVariant("sober") << int(GuestEditor::SobrietyInvalid);
        QTest::newRow("threshold empty") << "threshold" << QVariant("") << int(GuestEditor::SobrietyInvalid);
    }

    void validate()
    {
        QFETCH(QString, field);
        QFETCH(QVariant, value);
        QFETCH(int, expected);

        Values values;
        if (field == QLatin1String("name"))
            values.name = value.toString();
        else if (field == QLatin1String("age"))
            values.age = value;
        else if (field == QLatin1String("weight"))
            values.weight = value;
        else if (field == QLatin1String("height"))
            values.height = value;
        else if (field == QLatin1String("grace"))
            values.grace = value;
        else if (field == QLatin1String("average"))
            values.average = value;
        else
            values.threshold = value;

        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        QCOMPARE(values.validate(editor), expected);
    }

    void validateGender()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        Values values;
        values.gender = GuestEditor::Male;
        QCOMPARE(values.validate(editor), 0);
        values.gender = GuestEditor::Female;
        QCOMPARE(values.validate(editor), 0);
        for (const int gender : {0, 3, 4, -1}) {
            values.gender = gender;
            QCOMPARE(values.validate(editor), int(GuestEditor::GenderInvalid));
        }
    }

    void everythingWrongIsReportedTogether()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        const int all = GuestEditor::NameInvalid | GuestEditor::AgeInvalid | GuestEditor::GenderInvalid
                        | GuestEditor::WeightInvalid | GuestEditor::HeightInvalid | GuestEditor::BeerGraceInvalid
                        | GuestEditor::AvgBeerInvalid | GuestEditor::SobrietyInvalid;
        QCOMPARE(editor.validate(QString(), QVariant("x"), 9, QVariant("y"), QVariant(""), QVariant(), QVariant("0"),
                                 QVariant("2")),
                 all);
    }

    void implicitGuestHasTheDefaults()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);

        const QVariantMap guest = editor.guest();
        QVERIFY(!guest.value(QStringLiteral("name")).toString().isEmpty());
        QCOMPARE(guest.value(QStringLiteral("age")).toInt(), 35);
        QCOMPARE(guest.value(QStringLiteral("gender")).toInt(), int(GuestEditor::Male));
        QCOMPARE(guest.value(QStringLiteral("weightKg")).toDouble(), 75.0);
        QCOMPARE(guest.value(QStringLiteral("heightCm")).toInt(), 180);
        QCOMPARE(guest.value(QStringLiteral("beerGraceMinutes")).toInt(), 10);
        QCOMPARE(guest.value(QStringLiteral("avgBeerMinutes")).toDouble(), 30.0);
        QCOMPARE(guest.value(QStringLiteral("sobrietyThreshold")).toDouble(), 0.3);
        // The defaults themselves pass the check
        QCOMPARE(editor.validate(guest.value(QStringLiteral("name")).toString(), guest.value(QStringLiteral("age")),
                                 guest.value(QStringLiteral("gender")).toInt(), guest.value(QStringLiteral("weightKg")),
                                 guest.value(QStringLiteral("heightCm")), guest.value(QStringLiteral("beerGraceMinutes")),
                                 guest.value(QStringLiteral("avgBeerMinutes")),
                                 guest.value(QStringLiteral("sobrietyThreshold"))),
                 0);
    }

    void saveAndReadBack()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        QSignalSpy changed(&editor, &GuestEditor::guestChanged);

        Values values;
        values.name = QStringLiteral("  Anna ");
        QCOMPARE(values.save(editor), 0);
        QCOMPARE(changed.size(), 1);

        const QVariantMap guest = editor.guest();
        QCOMPARE(guest.value(QStringLiteral("name")).toString(), QStringLiteral("Anna"));
        QCOMPARE(guest.value(QStringLiteral("age")).toInt(), 34);
        QCOMPARE(guest.value(QStringLiteral("gender")).toInt(), int(GuestEditor::Female));
        QCOMPARE(guest.value(QStringLiteral("weightKg")).toDouble(), 62.5);
        QCOMPARE(guest.value(QStringLiteral("heightCm")).toInt(), 168);
        QCOMPARE(guest.value(QStringLiteral("beerGraceMinutes")).toInt(), 15);
        QCOMPARE(guest.value(QStringLiteral("avgBeerMinutes")).toDouble(), 25.0);
        QCOMPARE(guest.value(QStringLiteral("sobrietyThreshold")).toDouble(), 0.4);
    }

    void boundaryValuesAreStoredAsEntered()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);

        Values values;
        values.age = QStringLiteral("18");
        values.weight = QStringLiteral("400");
        values.height = QStringLiteral("140");
        values.grace = QStringLiteral("0");
        values.average = QStringLiteral("1000");
        values.threshold = QStringLiteral("1");
        QCOMPARE(values.save(editor), 0);

        const QVariantMap guest = editor.guest();
        QCOMPARE(guest.value(QStringLiteral("age")).toInt(), 18);
        QCOMPARE(guest.value(QStringLiteral("weightKg")).toDouble(), 400.0);
        QCOMPARE(guest.value(QStringLiteral("heightCm")).toInt(), 140);
        QCOMPARE(guest.value(QStringLiteral("beerGraceMinutes")).toInt(), 0);
        QCOMPARE(guest.value(QStringLiteral("avgBeerMinutes")).toDouble(), 1000.0);
        QCOMPARE(guest.value(QStringLiteral("sobrietyThreshold")).toDouble(), 1.0);
    }

    void invalidValuesAreReplacedByTheirDefaults()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        QSignalSpy changed(&editor, &GuestEditor::guestChanged);

        Values values;
        values.name = QStringLiteral("  ");
        values.age = QStringLiteral("17");
        values.gender = 3;
        values.weight = QStringLiteral("heavy");
        values.height = QStringLiteral("");
        values.grace = QStringLiteral("1001");
        values.average = QStringLiteral("0");
        values.threshold = QStringLiteral("1,5");
        const int all = GuestEditor::NameInvalid | GuestEditor::AgeInvalid | GuestEditor::GenderInvalid
                        | GuestEditor::WeightInvalid | GuestEditor::HeightInvalid | GuestEditor::BeerGraceInvalid
                        | GuestEditor::AvgBeerInvalid | GuestEditor::SobrietyInvalid;
        QCOMPARE(values.save(editor), all);
        QCOMPARE(changed.size(), 1);

        const QVariantMap guest = editor.guest();
        QCOMPARE(guest.value(QStringLiteral("name")).toString(), database.defaultGuestName());
        QCOMPARE(guest.value(QStringLiteral("age")).toInt(), 35);
        QCOMPARE(guest.value(QStringLiteral("gender")).toInt(), int(GuestEditor::Male));
        QCOMPARE(guest.value(QStringLiteral("weightKg")).toDouble(), 75.0);
        QCOMPARE(guest.value(QStringLiteral("heightCm")).toInt(), 180);
        QCOMPARE(guest.value(QStringLiteral("beerGraceMinutes")).toInt(), 10);
        QCOMPARE(guest.value(QStringLiteral("avgBeerMinutes")).toDouble(), 30.0);
        QCOMPARE(guest.value(QStringLiteral("sobrietyThreshold")).toDouble(), 0.3);

        // Saving what the dialog now shows changes nothing and reports nothing replaced (the dialog then closes)
        QCOMPARE(editor.save(guest.value(QStringLiteral("name")).toString(), guest.value(QStringLiteral("age")),
                             guest.value(QStringLiteral("gender")).toInt(), guest.value(QStringLiteral("weightKg")),
                             guest.value(QStringLiteral("heightCm")), guest.value(QStringLiteral("beerGraceMinutes")),
                             guest.value(QStringLiteral("avgBeerMinutes")),
                             guest.value(QStringLiteral("sobrietyThreshold"))),
                 0);
    }

    void onlyTheWrongValueIsReplaced()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);

        Values values;
        values.height = QStringLiteral("300");
        QCOMPARE(values.save(editor), int(GuestEditor::HeightInvalid));

        const QVariantMap guest = editor.guest();
        QCOMPARE(guest.value(QStringLiteral("heightCm")).toInt(), 180);
        QCOMPARE(guest.value(QStringLiteral("name")).toString(), QStringLiteral("Anna"));
        QCOMPARE(guest.value(QStringLiteral("age")).toInt(), 34);
        QCOMPARE(guest.value(QStringLiteral("weightKg")).toDouble(), 62.5);
    }

    void persistsAcrossReopen()
    {
        {
            Database database(m_path);
            QVERIFY(database.open());
            GuestEditor editor(&database);
            Values values;
            values.weight = QStringLiteral("62.5");
            QCOMPARE(values.save(editor), 0);
        }
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);

        const QVariantMap guest = editor.guest();
        QCOMPARE(guest.value(QStringLiteral("name")).toString(), QStringLiteral("Anna"));
        QCOMPARE(guest.value(QStringLiteral("age")).toInt(), 34);
        QCOMPARE(guest.value(QStringLiteral("gender")).toInt(), int(GuestEditor::Female));
        QCOMPARE(guest.value(QStringLiteral("weightKg")).toDouble(), 62.5);
        QCOMPARE(guest.value(QStringLiteral("heightCm")).toInt(), 168);
    }

    void guestIsTheOneOfTheCurrentSession()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        QCOMPARE(Values().save(editor), 0);

        // Closing the session and starting a new one keeps the one guest
        std::optional<Session> session = database.currentSession();
        QVERIFY(session);
        QVERIFY(session->start(CheckType::Standard, QDateTime::currentDateTime()));
        QVERIFY(session->close(QDateTime::currentDateTime()));
        QVERIFY(database.updateSession(*session));
        QVERIFY(database.ensureCurrentSession());

        QCOMPARE(editor.guest().value(QStringLiteral("name")).toString(), QStringLiteral("Anna"));
    }

    void savingAChangedAverageSetsTheEditTime()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        QVERIFY(!database.firstGuest()->avgEditedAt);

        const qint64 before = QDateTime::currentMSecsSinceEpoch();
        QCOMPARE(Values().save(editor), 0); // the shown 30 became 25
        const std::optional<Guest> guest = database.firstGuest();
        QCOMPARE(guest->avgBeerMinutes, 25.0);
        QVERIFY(guest->avgEditedAt);
        QVERIFY(*guest->avgEditedAt >= before && *guest->avgEditedAt <= QDateTime::currentMSecsSinceEpoch());
    }

    void savingTheShownAverageStoresNothing()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        Guest stored = *database.firstGuest();
        stored.avgBeerMinutes = 42.5; // the configured value is not a whole number
        stored.avgEditedAt = 1763400000000;
        QVERIFY(database.updateGuest(stored));

        // The dialog shows the rounded value; saving it leaves the configured value and its time as they are
        Values values;
        values.average = editor.guest().value(QStringLiteral("avgBeerMinutes"));
        QCOMPARE(values.average.toInt(), 43);
        QCOMPARE(values.save(editor), 0);
        QCOMPARE(database.firstGuest()->avgBeerMinutes, 42.5);
        QCOMPARE(database.firstGuest()->avgEditedAt, std::optional<qint64>(1763400000000));

        // Typing the same number as the one shown is the same as not changing it
        values.average = QStringLiteral("43");
        QCOMPARE(values.save(editor), 0);
        QCOMPARE(database.firstGuest()->avgBeerMinutes, 42.5);

        // A different number replaces the value and starts a new calculation
        values.average = QStringLiteral("44");
        QCOMPARE(values.save(editor), 0);
        QCOMPARE(database.firstGuest()->avgBeerMinutes, 44.0);
        QVERIFY(*database.firstGuest()->avgEditedAt > 1763400000000);
    }

    void theDialogShowsTheAverageCalculatedFromTheBeerRecords()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        std::optional<Session> session = database.currentSession();
        QVERIFY(session->start(CheckType::Beer, QDateTime::currentDateTime()));
        QVERIFY(database.updateSession(*session));
        const qint64 checkId = database.currentCheck()->id;
        const auto shown = [&editor] { return editor.guest().value(QStringLiteral("avgBeerMinutes")).toInt(); };
        const auto addBeerAt = [&](qint64 minutes) {
            BeerRecord record;
            record.checkId = checkId;
            record.addedAt = 1763400000000 + minutes * 60 * 1000;
            QVERIFY(database.insertBeerRecord(record) > 0);
        };

        QCOMPARE(shown(), 30); // no record: the configured value
        addBeerAt(0);
        QCOMPARE(shown(), 30); // one record: no interval yet
        addBeerAt(10);
        QCOMPARE(shown(), 20); // (30 + 10) / 2
        addBeerAt(30);
        QCOMPARE(shown(), 15); // the last two intervals: (10 + 20) / 2
        QVERIFY(database.removeLastBeerRecord(checkId));
        QCOMPARE(shown(), 20); // a beer taken back: the average goes back

        // Saving what the dialog shows keeps the configured 30, so the calculation goes on
        Values values;
        values.average = shown();
        QCOMPARE(values.save(editor), 0);
        QCOMPARE(database.firstGuest()->avgBeerMinutes, 30.0);
        QVERIFY(!database.firstGuest()->avgEditedAt);
        QCOMPARE(shown(), 20);

        // An override starts again from the new value: the records before the edit are ignored
        values.average = QStringLiteral("50");
        QCOMPARE(values.save(editor), 0);
        QCOMPARE(shown(), 50);
        const qint64 later = QDateTime::currentMSecsSinceEpoch() + 60 * 1000;
        for (const qint64 time : {later, later + 10 * 60 * 1000}) { // two records after the edit: one interval
            BeerRecord record;
            record.checkId = checkId;
            record.addedAt = time;
            QVERIFY(database.insertBeerRecord(record) > 0);
            if (time == later)
                QCOMPARE(shown(), 50); // one record after the edit: still the starting value
        }
        QCOMPARE(shown(), 30); // (50 + 10) / 2
    }

    // ---- migration 4 -> 5 ----

private:
    // Turns a current database into one of the previous release: the Phase 2 guest table (no new columns), version 4,
    // with one guest row of the given values (SQL literals)
    void makeVersion4Database(const QString &age, int gender, const QString &weight)
    {
        {
            Database database(m_path);
            QVERIFY(database.open());
            QVERIFY(Database::latestSchemaVersion() >= 5);
        }
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QSqlQuery query(raw);
            for (const QString &column : {QStringLiteral("height_cm"), QStringLiteral("avg_beer_minutes"),
                                          QStringLiteral("avg_edited_at"), QStringLiteral("beer_grace_minutes"),
                                          QStringLiteral("sobriety_threshold")}) {
                QVERIFY2(query.exec(QStringLiteral("ALTER TABLE guest DROP COLUMN %1").arg(column)),
                         qPrintable(query.lastError().text()));
            }
            QVERIFY(query.exec(QStringLiteral("DROP TABLE beer_record"))); // version 6
            QVERIFY(query.exec(QStringLiteral("UPDATE guest SET name = 'Old', age = %1, gender = %2, weight_kg = %3")
                                   .arg(age).arg(gender).arg(weight)));
            QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = 4")));
            raw.close();
        }
        QSqlDatabase::removeDatabase(connectionName);
    }

private slots:
    void migrationFromVersion4BringsOldValuesIntoTheNewRanges()
    {
        // A Phase 2 guest: no age, gender "other", weight outside the new range
        makeVersion4Database(QStringLiteral("NULL"), 3, QStringLiteral("501"));
        if (QTest::currentTestFailed())
            return;

        Database database(m_path);
        QVERIFY(database.open());
        QCOMPARE(database.schemaVersion(), Database::latestSchemaVersion());
        const std::optional<Guest> guest = database.firstGuest();
        QVERIFY(guest);
        QCOMPARE(guest->name, QStringLiteral("Old"));
        QCOMPARE(guest->age, 35);
        QCOMPARE(guest->gender, Guest::Gender::Male);
        QCOMPARE(guest->weightKg, 75.0);
        QCOMPARE(guest->heightCm, 180);
        QCOMPARE(guest->beerGraceMinutes, 10);
        QCOMPARE(guest->avgBeerMinutes, 30.0);
        QVERIFY(!guest->avgEditedAt);
        QCOMPARE(guest->sobrietyThreshold, 0.3);
    }

    void migrationFromVersion4MapsTheOldGendersAndRanges_data()
    {
        QTest::addColumn<QString>("age");
        QTest::addColumn<int>("gender");
        QTest::addColumn<QString>("weight");
        QTest::addColumn<int>("expectedAge");
        QTest::addColumn<int>("expectedGender");
        QTest::addColumn<double>("expectedWeight");

        QTest::newRow("not specified") << "40" << 0 << "80" << 40 << 1 << 80.0;
        QTest::newRow("female") << "40" << 2 << "80" << 40 << 2 << 80.0;
        QTest::newRow("unknown number") << "40" << 9 << "80" << 40 << 1 << 80.0;
        QTest::newRow("age 17") << "17" << 1 << "80" << 35 << 1 << 80.0;
        QTest::newRow("age 18") << "18" << 1 << "80" << 18 << 1 << 80.0;
        QTest::newRow("age 100") << "100" << 1 << "80" << 100 << 1 << 80.0;
        QTest::newRow("age 101") << "101" << 1 << "80" << 35 << 1 << 80.0;
        QTest::newRow("weight 39.9") << "40" << 1 << "39.9" << 40 << 1 << 75.0;
        QTest::newRow("weight 40") << "40" << 1 << "40" << 40 << 1 << 40.0;
        QTest::newRow("weight 400") << "40" << 1 << "400" << 40 << 1 << 400.0;
        QTest::newRow("weight 400.1") << "40" << 1 << "400.1" << 40 << 1 << 75.0;
        QTest::newRow("weight not set") << "40" << 1 << "NULL" << 40 << 1 << 75.0;
    }

    void migrationFromVersion4MapsTheOldGendersAndRanges()
    {
        QFETCH(QString, age);
        QFETCH(int, gender);
        QFETCH(QString, weight);
        QFETCH(int, expectedAge);
        QFETCH(int, expectedGender);
        QFETCH(double, expectedWeight);

        makeVersion4Database(age, gender, weight);
        if (QTest::currentTestFailed())
            return;

        Database database(m_path);
        QVERIFY(database.open());
        const std::optional<Guest> guest = database.firstGuest();
        QVERIFY(guest);
        QCOMPARE(guest->age, expectedAge);
        QCOMPARE(int(guest->gender), expectedGender);
        QCOMPARE(guest->weightKg, expectedWeight);
        QCOMPARE(guest->heightCm, 180);
    }

    void migrationFromVersion4KeepsTheSessionsOfTheGuest()
    {
        qint64 sessionId = -1;
        {
            Database database(m_path);
            QVERIFY(database.open());
            Session session = *database.currentSession();
            QVERIFY(session.start(CheckType::Standard, QDateTime(QDate(2026, 11, 15), QTime(20, 0))));
            session.address = QStringLiteral("U Fleků");
            QVERIFY(database.updateSession(session));
            sessionId = session.id;
        }
        makeVersion4Database(QStringLiteral("30"), 2, QStringLiteral("60"));
        if (QTest::currentTestFailed())
            return;

        Database database(m_path);
        QVERIFY(database.open());
        QCOMPARE(database.session(sessionId)->address, QStringLiteral("U Fleků"));
        QCOMPARE(database.session(sessionId)->guestId, database.firstGuest()->id);
        QCOMPARE(database.firstGuest()->age, 30);
        QCOMPARE(database.firstGuest()->gender, Guest::Gender::Female);
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_MAIN(TstGuest)
#include "tst_guest.moc"

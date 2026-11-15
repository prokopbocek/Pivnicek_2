// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"
#include "guesteditor.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

class TstGuest : public QObject
{
    Q_OBJECT

private slots:
    void init() { QVERIFY(m_dir.isValid()); m_path = m_dir.filePath(QStringLiteral("test.db")); }
    void cleanup() { QFile::remove(m_path); }

    void validate_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QVariant>("age");
        QTest::addColumn<int>("gender");
        QTest::addColumn<QVariant>("weight");
        QTest::addColumn<int>("expected");

        const QVariant none;
        QTest::newRow("defaults") << "Guest" << none << 0 << none << 0;
        QTest::newRow("all set") << "Anna" << QVariant("34") << 2 << QVariant("62,5") << 0;
        QTest::newRow("empty optional texts") << "Anna" << QVariant("") << 0 << QVariant("  ") << 0;
        QTest::newRow("name is trimmed, blank is invalid") << "   " << none << 0 << none << int(GuestEditor::NameInvalid);
        QTest::newRow("empty name") << "" << none << 0 << none << int(GuestEditor::NameInvalid);

        QTest::newRow("age 0") << "A" << QVariant("0") << 0 << none << int(GuestEditor::AgeInvalid);
        QTest::newRow("age 1") << "A" << QVariant("1") << 0 << none << 0;
        QTest::newRow("age 120") << "A" << QVariant("120") << 0 << none << 0;
        QTest::newRow("age 121") << "A" << QVariant("121") << 0 << none << int(GuestEditor::AgeInvalid);
        QTest::newRow("age negative") << "A" << QVariant("-5") << 0 << none << int(GuestEditor::AgeInvalid);
        QTest::newRow("age text") << "A" << QVariant("abc") << 0 << none << int(GuestEditor::AgeInvalid);
        QTest::newRow("age fraction") << "A" << QVariant("30,5") << 0 << none << int(GuestEditor::AgeInvalid);
        QTest::newRow("age as number") << "A" << QVariant(40) << 0 << none << 0;

        QTest::newRow("weight 0") << "A" << none << 0 << QVariant("0") << int(GuestEditor::WeightInvalid);
        QTest::newRow("weight 0.9") << "A" << none << 0 << QVariant("0.9") << int(GuestEditor::WeightInvalid);
        QTest::newRow("weight 1") << "A" << none << 0 << QVariant("1") << 0;
        QTest::newRow("weight 500") << "A" << none << 0 << QVariant("500") << 0;
        QTest::newRow("weight 501") << "A" << none << 0 << QVariant("501") << int(GuestEditor::WeightInvalid);
        QTest::newRow("weight comma") << "A" << none << 0 << QVariant("70,5") << 0;
        QTest::newRow("weight point") << "A" << none << 0 << QVariant("70.5") << 0;
        QTest::newRow("weight text") << "A" << none << 0 << QVariant("heavy") << int(GuestEditor::WeightInvalid);
        QTest::newRow("weight with unit") << "A" << none << 0 << QVariant("70 kg") << int(GuestEditor::WeightInvalid);

        QTest::newRow("gender male") << "A" << none << 1 << none << 0;
        QTest::newRow("gender other") << "A" << none << 3 << none << 0;
        QTest::newRow("gender 4") << "A" << none << 4 << none << int(GuestEditor::GenderInvalid);
        QTest::newRow("gender -1") << "A" << none << -1 << none << int(GuestEditor::GenderInvalid);

        QTest::newRow("everything wrong")
            << "" << QVariant("x") << 9 << QVariant("y")
            << int(GuestEditor::NameInvalid | GuestEditor::AgeInvalid | GuestEditor::GenderInvalid
                   | GuestEditor::WeightInvalid);
    }

    void validate()
    {
        QFETCH(QString, name);
        QFETCH(QVariant, age);
        QFETCH(int, gender);
        QFETCH(QVariant, weight);
        QFETCH(int, expected);

        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        QCOMPARE(editor.validate(name, age, gender, weight), expected);
    }

    void implicitGuestHasTheDefaultName()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);

        const QVariantMap guest = editor.guest();
        QVERIFY(!guest.value(QStringLiteral("name")).toString().isEmpty());
        QVERIFY(guest.value(QStringLiteral("age")).isNull());
        QCOMPARE(guest.value(QStringLiteral("gender")).toInt(), int(GuestEditor::NotSpecified));
        QVERIFY(guest.value(QStringLiteral("weightKg")).isNull());
    }

    void saveAndReadBack()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        QSignalSpy changed(&editor, &GuestEditor::guestChanged);

        QVERIFY(editor.save(QStringLiteral("  Anna "), QStringLiteral("34"), GuestEditor::Female,
                            QStringLiteral("62,5")));
        QCOMPARE(changed.size(), 1);

        const QVariantMap guest = editor.guest();
        QCOMPARE(guest.value(QStringLiteral("name")).toString(), QStringLiteral("Anna"));
        QCOMPARE(guest.value(QStringLiteral("age")).toInt(), 34);
        QCOMPARE(guest.value(QStringLiteral("gender")).toInt(), int(GuestEditor::Female));
        QCOMPARE(guest.value(QStringLiteral("weightKg")).toDouble(), 62.5);
    }

    void optionalValuesCanBeCleared()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);

        QVERIFY(editor.save(QStringLiteral("Anna"), QStringLiteral("34"), GuestEditor::Male, QStringLiteral("80")));
        QVERIFY(editor.save(QStringLiteral("Anna"), QStringLiteral(""), GuestEditor::NotSpecified, QStringLiteral("")));

        const QVariantMap guest = editor.guest();
        QVERIFY(guest.value(QStringLiteral("age")).isNull());
        QVERIFY(guest.value(QStringLiteral("weightKg")).isNull());
        QCOMPARE(guest.value(QStringLiteral("gender")).toInt(), int(GuestEditor::NotSpecified));
    }

    void invalidValuesAreRejectedAndNothingChanges()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        QVERIFY(editor.save(QStringLiteral("Anna"), QStringLiteral("34"), GuestEditor::Male, QStringLiteral("80")));
        QSignalSpy changed(&editor, &GuestEditor::guestChanged);

        QVERIFY(!editor.save(QStringLiteral(""), QStringLiteral("34"), GuestEditor::Male, QStringLiteral("80")));
        QVERIFY(!editor.save(QStringLiteral("Bob"), QStringLiteral("121"), GuestEditor::Male, QStringLiteral("80")));
        QVERIFY(!editor.save(QStringLiteral("Bob"), QStringLiteral("30"), GuestEditor::Male, QStringLiteral("501")));
        QCOMPARE(changed.size(), 0);

        const QVariantMap guest = editor.guest();
        QCOMPARE(guest.value(QStringLiteral("name")).toString(), QStringLiteral("Anna"));
        QCOMPARE(guest.value(QStringLiteral("age")).toInt(), 34);
        QCOMPARE(guest.value(QStringLiteral("weightKg")).toDouble(), 80.0);
    }

    void persistsAcrossReopen()
    {
        {
            Database database(m_path);
            QVERIFY(database.open());
            GuestEditor editor(&database);
            QVERIFY(editor.save(QStringLiteral("Anna"), QStringLiteral("34"), GuestEditor::Other,
                                QStringLiteral("62.5")));
        }
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);

        const QVariantMap guest = editor.guest();
        QCOMPARE(guest.value(QStringLiteral("name")).toString(), QStringLiteral("Anna"));
        QCOMPARE(guest.value(QStringLiteral("age")).toInt(), 34);
        QCOMPARE(guest.value(QStringLiteral("gender")).toInt(), int(GuestEditor::Other));
        QCOMPARE(guest.value(QStringLiteral("weightKg")).toDouble(), 62.5);
    }

    void guestIsTheOneOfTheCurrentSession()
    {
        Database database(m_path);
        QVERIFY(database.open());
        GuestEditor editor(&database);
        QVERIFY(editor.save(QStringLiteral("Anna"), QStringLiteral("34"), GuestEditor::Male, QStringLiteral("80")));

        // Closing the session and starting a new one keeps the one guest
        std::optional<Session> session = database.currentSession();
        QVERIFY(session);
        QVERIFY(session->start(CheckType::Standard, QDateTime::currentDateTime()));
        QVERIFY(session->close(QDateTime::currentDateTime()));
        QVERIFY(database.updateSession(*session));
        QVERIFY(database.ensureCurrentSession());

        QCOMPARE(editor.guest().value(QStringLiteral("name")).toString(), QStringLiteral("Anna"));
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_MAIN(TstGuest)
#include "tst_guest.moc"

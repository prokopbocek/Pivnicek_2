// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "item.h"

#include <QtTest>

class TstItem : public QObject
{
    Q_OBJECT

private slots:
    void decimalParsing_data()
    {
        QTest::addColumn<QVariant>("input");
        QTest::addColumn<bool>("ok");
        QTest::addColumn<bool>("hasValue");
        QTest::addColumn<double>("value");

        QTest::newRow("decimal comma") << QVariant(QStringLiteral("4,7")) << true << true << 4.7;
        QTest::newRow("decimal point") << QVariant(QStringLiteral("4.7")) << true << true << 4.7;
        QTest::newRow("integer") << QVariant(QStringLiteral("500")) << true << true << 500.0;
        QTest::newRow("surrounding spaces") << QVariant(QStringLiteral("  52,5 ")) << true << true << 52.5;
        QTest::newRow("thousands separated by a space") << QVariant(QStringLiteral("1 234,5")) << true << true << 1234.5;
        QTest::newRow("non-breaking space") << QVariant(QStringLiteral("1 234")) << true << true << 1234.0;
        QTest::newRow("leading separator") << QVariant(QStringLiteral(",5")) << true << true << 0.5;
        QTest::newRow("trailing separator") << QVariant(QStringLiteral("5.")) << true << true << 5.0;
        QTest::newRow("negative") << QVariant(QStringLiteral("-3,5")) << true << true << -3.5;
        QTest::newRow("number") << QVariant(4.7) << true << true << 4.7;
        QTest::newRow("integer number") << QVariant(500) << true << true << 500.0;

        QTest::newRow("empty text") << QVariant(QString()) << true << false << 0.0;
        QTest::newRow("blank text") << QVariant(QStringLiteral("   ")) << true << false << 0.0;
        QTest::newRow("null") << QVariant() << true << false << 0.0;
        QTest::newRow("typed null") << QVariant(QMetaType::fromType<double>()) << true << false << 0.0;

        QTest::newRow("letters") << QVariant(QStringLiteral("abc")) << false << false << 0.0;
        QTest::newRow("unit") << QVariant(QStringLiteral("4,7%")) << false << false << 0.0;
        QTest::newRow("two separators") << QVariant(QStringLiteral("1,2,3")) << false << false << 0.0;
        QTest::newRow("point and comma") << QVariant(QStringLiteral("1.234,5")) << false << false << 0.0;
        QTest::newRow("only a separator") << QVariant(QStringLiteral(",")) << false << false << 0.0;
        QTest::newRow("exponent") << QVariant(QStringLiteral("1e3")) << false << false << 0.0;
        QTest::newRow("infinity text") << QVariant(QStringLiteral("inf")) << false << false << 0.0;
        QTest::newRow("nan text") << QVariant(QStringLiteral("nan")) << false << false << 0.0;
        QTest::newRow("infinite number") << QVariant(std::numeric_limits<double>::infinity()) << false << false << 0.0;
        QTest::newRow("nan number") << QVariant(std::numeric_limits<double>::quiet_NaN()) << false << false << 0.0;
    }

    void decimalParsing()
    {
        QFETCH(QVariant, input);
        QFETCH(bool, ok);
        QFETCH(bool, hasValue);
        QFETCH(double, value);

        bool parsedOk = false;
        const std::optional<double> result = ItemData::toOptionalDouble(input, &parsedOk);
        QCOMPARE(parsedOk, ok);
        QCOMPARE(result.has_value(), hasValue);
        if (hasValue)
            QCOMPARE(*result, value);
    }

    void integerParsing()
    {
        bool ok = false;
        QCOMPARE(*ItemData::toOptionalInt(QStringLiteral("500"), &ok), 500);
        QVERIFY(ok);
        QCOMPARE(*ItemData::toOptionalInt(330, &ok), 330);
        QVERIFY(ok);
        QCOMPARE(*ItemData::toOptionalInt(QStringLiteral("500,0"), &ok), 500); // whole number written with decimals
        QVERIFY(ok);

        QVERIFY(!ItemData::toOptionalInt(QString(), &ok));
        QVERIFY(ok);
        QVERIFY(!ItemData::toOptionalInt(QStringLiteral("0,5"), &ok));
        QVERIFY(!ok);
        QVERIFY(!ItemData::toOptionalInt(QStringLiteral("abc"), &ok));
        QVERIFY(!ok);
        QVERIFY(!ItemData::toOptionalInt(1e12, &ok)); // does not fit into int
        QVERIFY(!ok);
    }

    void defaultItem()
    {
        const MenuItemData item = MenuItemData::defaults();
        QCOMPARE(item.category, ItemCategory::Beer);
        QCOMPARE(item.name, QStringLiteral("Pilsner Urquell"));
        QCOMPARE(*item.alcohol, 4.7);
        QCOMPARE(*item.volumeMl, 500);
        QVERIFY(!item.price);
        QVERIFY(item.isValid());
    }

    void validity()
    {
        MenuItemData item = MenuItemData::defaults();
        item.name = QString();
        QVERIFY(!item.isValid());
        item = MenuItemData::defaults();
        item.price = -1;
        QVERIFY(!item.isValid());
        item = MenuItemData::defaults();
        item.volumeMl.reset(); // beer needs a volume
        QVERIFY(!item.isValid());
        item = MenuItemData::defaults();
        item.alcohol = 100.1;
        QVERIFY(!item.isValid());
    }

    void foodNormalization()
    {
        MenuItemData item = MenuItemData::defaults();
        item.category = ItemCategory::Food;
        item.name = QStringLiteral("  Guláš ");
        item.normalize();
        QCOMPARE(item.name, QStringLiteral("Guláš"));
        QVERIFY(!item.volumeMl);
        QVERIFY(!item.alcohol);
        QVERIFY(item.isValid());
    }
};

QTEST_GUILESS_MAIN(TstItem)
#include "tst_item.moc"

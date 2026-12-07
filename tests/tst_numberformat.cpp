// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "item.h"
#include "variantconversion.h"
#include "numberformat.h"

#include <QtTest>

class TstNumberFormat : public QObject
{
    Q_OBJECT

private slots:
    void init() { QLocale::setDefault(QLocale::c()); }
    void cleanupTestCase() { QLocale::setDefault(QLocale::c()); }

    void format_data()
    {
        QTest::addColumn<QLocale>("locale");
        QTest::addColumn<double>("value");
        QTest::addColumn<int>("decimals");
        QTest::addColumn<QString>("expected");

        const QLocale cs(QLocale::Czech, QLocale::CzechRepublic);
        const QLocale en(QLocale::English, QLocale::UnitedStates);

        QTest::newRow("cs decimal comma") << cs << 4.7 << 1 << QStringLiteral("4,7");
        QTest::newRow("en decimal point") << en << 4.7 << 1 << QStringLiteral("4.7");
        QTest::newRow("cs two decimals kept") << cs << 4.75 << 2 << QStringLiteral("4,75");
        QTest::newRow("en two decimals kept") << en << 189.5 << 2 << QStringLiteral("189.5");
        QTest::newRow("integer has no separator") << cs << 500.0 << 0 << QStringLiteral("500");
        QTest::newRow("trailing zeros trimmed") << cs << 52.0 << 2 << QStringLiteral("52");
        QTest::newRow("zero") << cs << 0.0 << 1 << QStringLiteral("0");
        QTest::newRow("no digit grouping cs") << cs << 1234.5 << 2 << QStringLiteral("1234,5");
        QTest::newRow("no digit grouping en") << en << 1234567.0 << 0 << QStringLiteral("1234567");
        QTest::newRow("rounded to the decimals") << cs << 4.999 << 1 << QStringLiteral("5");
        QTest::newRow("small value") << en << 0.5 << 1 << QStringLiteral("0.5");
        QTest::newRow("negative zero") << cs << -0.0001 << 1 << QStringLiteral("0");
        QTest::newRow("lossless in the form") << cs << 4.123456 << 6 << QStringLiteral("4,123456");
        QTest::newRow("floating point noise") << en << (0.1 + 0.2) << 6 << QStringLiteral("0.3");
    }

    void format()
    {
        QFETCH(QLocale, locale);
        QFETCH(double, value);
        QFETCH(int, decimals);
        QFETCH(QString, expected);
        QCOMPARE(NumberFormat::format(value, decimals, locale), expected);
    }

    void numberUsesTheDefaultLocale()
    {
        NumberFormat formatter;
        QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));
        QCOMPARE(formatter.number(4.7, 1), QStringLiteral("4,7"));
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        QCOMPARE(formatter.number(4.7, 1), QStringLiteral("4.7"));
    }

    // The total of the beer check (SPEC.MD 3.17 point 9): the price times the beers, at most 2 decimals, no currency
    void totalOfTheBeerCheckInBothLanguages()
    {
        NumberFormat formatter;
        QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));
        QCOMPARE(formatter.number(42.5 * 3, 2), QStringLiteral("127,5"));
        QCOMPARE(formatter.number(40 * 5, 2), QStringLiteral("200"));
        QCOMPARE(formatter.number(39.9 * 3, 2), QStringLiteral("119,7")); // no floating point noise
        QCOMPARE(formatter.number(1234.56 * 50, 2), QStringLiteral("61728")); // no grouping
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        QCOMPARE(formatter.number(42.5 * 3, 2), QStringLiteral("127.5"));
        QCOMPARE(formatter.number(39.9 * 3, 2), QStringLiteral("119.7"));
        QCOMPARE(formatter.number(12.345 * 2, 2), QStringLiteral("24.69"));
    }

    void numberOfEmptyValues()
    {
        NumberFormat formatter;
        QCOMPARE(formatter.number(QVariant(), 2), QString());
        QCOMPARE(formatter.number(QVariant(QMetaType::fromType<double>()), 2), QString());
        QCOMPARE(formatter.number(QStringLiteral("abc"), 2), QString());
        QCOMPARE(formatter.number(QStringLiteral("5"), 2), QStringLiteral("5")); // numbers in text are fine
    }

    void editedValuesRoundTrip()
    {
        // The edit form shows a stored value and parses it back: the value must not change
        NumberFormat formatter;
        const QList<double> values = {4.7, 4.75, 52.0, 189.5, 0.0, 99.99, 100.0, 0.05};
        for (const QLocale &locale : {QLocale(QLocale::Czech, QLocale::CzechRepublic),
                                      QLocale(QLocale::English, QLocale::UnitedStates)}) {
            QLocale::setDefault(locale);
            for (const double value : values) {
                const QString text = formatter.number(value, 6);
                bool ok = false;
                const std::optional<double> parsed = VariantConversion::toOptionalDouble(text, &ok);
                QVERIFY2(ok, qPrintable(text));
                QCOMPARE(*parsed, value);
            }
        }
    }

    void detailsOfBeerFoodAndDrinks()
    {
        // no translator is installed here, so the English source texts are used
        NumberFormat formatter;
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        QCOMPARE(formatter.details(500, 4.7), QStringLiteral("500 ml · 4.7%"));
        QCOMPARE(formatter.details(330, 0), QStringLiteral("330 ml · 0%"));
        QCOMPARE(formatter.details(40, 38), QStringLiteral("40 ml · 38%"));
        QCOMPARE(formatter.details(500, 4.75), QStringLiteral("500 ml · 4.75%"));
        QCOMPARE(formatter.details(QVariant(), QVariant()), QString()); // food
        QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));
        QCOMPARE(formatter.details(500, 4.7), QStringLiteral("500 ml · 4,7%"));
    }

    void datesFollowTheLanguage()
    {
        const QDate date(2026, 11, 17);
        const QDateTime time(date, QTime(9, 5, 7));
        QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));
        QCOMPARE(NumberFormat::formatDate(date), QStringLiteral("17-11-2026"));
        QCOMPARE(NumberFormat::formatDateTime(time, false), QStringLiteral("17-11-2026 09:05"));
        QCOMPARE(NumberFormat::formatDateTime(time, true), QStringLiteral("17-11-2026 09:05:07"));
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        QCOMPARE(NumberFormat::formatDate(date), QStringLiteral("2026-11-17"));
        QCOMPARE(NumberFormat::formatDateTime(time, true), QStringLiteral("2026-11-17 09:05:07"));
        QCOMPARE(NumberFormat::formatDate(QDate()), QString());
        QCOMPARE(NumberFormat::formatDateTime(QDateTime(), false), QString());
    }
};

QTEST_GUILESS_MAIN(TstNumberFormat)
#include "tst_numberformat.moc"

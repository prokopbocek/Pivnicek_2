// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkcalculationservice.h"
#include "entry.h"

#include <QtTest>

namespace {

Entry entry(std::optional<double> price, int count)
{
    Entry result;
    result.item.name = QStringLiteral("Item");
    result.item.price = price;
    result.count = count;
    return result;
}

}

class TstCheckCalculation : public QObject
{
    Q_OBJECT

private slots:
    void anEmptyCheckIsFree() { QCOMPARE(CheckCalculationService::total({}), 0.0); }

    void anEntryIsPriceTimesCount()
    {
        QCOMPARE(CheckCalculationService::entryTotal(entry(45.5, 3)), 136.5);
        QCOMPARE(CheckCalculationService::total({entry(45.5, 3)}), 136.5);
    }

    void anEntryWithoutAPriceCountsZero()
    {
        QCOMPARE(CheckCalculationService::entryTotal(entry(std::nullopt, 4)), 0.0);
        QCOMPARE(CheckCalculationService::total({entry(std::nullopt, 4), entry(50, 2)}), 100.0);
    }

    void aPriceOfZeroCountsZero()
    {
        QCOMPARE(CheckCalculationService::entryTotal(entry(0.0, 5)), 0.0);
        QCOMPARE(CheckCalculationService::total({entry(0.0, 5), entry(30, 1)}), 30.0);
    }

    void severalEntriesAreSummed()
    {
        QCOMPARE(CheckCalculationService::total({entry(50, 2), entry(35, 1), entry(std::nullopt, 7), entry(120, 3)}),
                 100.0 + 35.0 + 360.0);
    }
};

QTEST_GUILESS_MAIN(TstCheckCalculation)
#include "tst_checkcalculation.moc"

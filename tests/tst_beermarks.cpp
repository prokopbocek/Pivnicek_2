// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beermarks.h"

#include <QSet>
#include <QtTest>

class TstBeerMarks : public QObject
{
    Q_OBJECT

private slots:
    void shapeIsInRange()
    {
        for (qint64 check = 1; check <= 5; ++check) {
            for (int index = 0; index < 300; ++index) {
                const int shape = BeerMarks::shape(check, index);
                QVERIFY2(shape >= 0 && shape < BeerMarks::kShapeCount, "shape out of range");
            }
        }
    }

    void shapeIsDeterministic()
    {
        // the same sequence however it is asked for (e.g. after a restart)
        QList<int> first;
        for (int index = 0; index < 200; ++index)
            first << BeerMarks::shape(42, index);
        QList<int> second;
        for (int index = 199; index >= 0; --index)
            second.prepend(BeerMarks::shape(42, index));
        QCOMPARE(first, second);
    }

    void aMarkKeepsItsShapeWhenMoreMarksAreAdded()
    {
        // the shape of a mark depends on the check and on the index of the mark only
        const int shape = BeerMarks::shape(3, 17);
        for (int index = 18; index < 60; ++index)
            BeerMarks::shape(3, index);
        QCOMPARE(BeerMarks::shape(3, 17), shape);
    }

    void allFiveShapesOccur()
    {
        QSet<int> seen;
        for (int index = 0; index < 100; ++index)
            seen.insert(BeerMarks::shape(1, index));
        QCOMPARE(seen.size(), BeerMarks::kShapeCount);
    }

    void theShapesAreSpreadEvenly()
    {
        QList<int> counts(BeerMarks::kShapeCount, 0);
        constexpr int marks = 5000;
        for (int index = 0; index < marks; ++index)
            ++counts[BeerMarks::shape(9, index)];
        for (int shape = 0; shape < BeerMarks::kShapeCount; ++shape) {
            QVERIFY2(counts.at(shape) > marks / BeerMarks::kShapeCount * 0.8, "a shape is too rare");
            QVERIFY2(counts.at(shape) < marks / BeerMarks::kShapeCount * 1.2, "a shape is too common");
        }
    }

    void neighbouringMarksNeverHaveTheSameShape()
    {
        for (qint64 check = 0; check < 20; ++check) {
            for (int index = 1; index < 1000; ++index)
                QVERIFY2(BeerMarks::shape(check, index) != BeerMarks::shape(check, index - 1),
                         "two neighbours have the same shape");
        }
    }

    // Milestone 19: the tally of a very long evening (500 marks) is as good as a short one
    void fiveHundredMarksAreValidAndVaried()
    {
        QSet<int> seen;
        for (int index = 0; index < 500; ++index) {
            const int shape = BeerMarks::shape(42, index);
            QVERIFY(shape >= 0 && shape < BeerMarks::kShapeCount);
            seen.insert(shape);
            if (index > 0)
                QVERIFY(shape != BeerMarks::shape(42, index - 1));
        }
        QCOMPARE(seen.size(), BeerMarks::kShapeCount);
    }

    void differentChecksHaveDifferentPictures()
    {
        QList<int> a;
        QList<int> b;
        for (int index = 0; index < 50; ++index) {
            a << BeerMarks::shape(1, index);
            b << BeerMarks::shape(2, index);
        }
        QVERIFY(a != b);
    }

    void aNegativeIndexIsTheFirstMark()
    {
        QCOMPARE(BeerMarks::shape(5, -3), BeerMarks::shape(5, 0));
    }

    void aMarkIsTwoCentimetres()
    {
        // Screen.pixelDensity is per device-independent pixel: 20 mm of it is 2 cm on the screen
        QVERIFY(qAbs(BeerMarks::markLength(160.0 / 25.4) - 126.0) < 0.1); // 160 dpi, ratio 1
        QCOMPARE(BeerMarks::markLength(5.0), 100.0);
        // 420 dpi with a device pixel ratio of 2.625 (the emulator): 420 / 2.625 / 25.4 = 6.299 px/mm = 126 px
        QVERIFY(qAbs(BeerMarks::markLength(420.0 / 2.625 / 25.4) - 126.0) < 0.1);
        // 400 dpi with a ratio of 2.5: the same 2 cm
        QVERIFY(qAbs(BeerMarks::markLength(400.0 / 2.5 / 25.4) - 126.0) < 0.1);
    }

    void theLengthIsProportionalToTheDensity()
    {
        const double base = BeerMarks::markLength(4.0);
        QCOMPARE(BeerMarks::markLength(8.0), 2 * base);
        QCOMPARE(BeerMarks::markLength(2.0), base / 2);
    }

    void anUnknownDensityGivesZero()
    {
        QCOMPARE(BeerMarks::markLength(0.0), 0.0);
        QCOMPARE(BeerMarks::markLength(-1.0), 0.0);
    }
};

QTEST_GUILESS_MAIN(TstBeerMarks)
#include "tst_beermarks.moc"

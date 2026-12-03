// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beermarks.h"

#include "item.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QtTest>

namespace {

// resources/marks/ of the project
QDir marksDir()
{
    return QDir(QFileInfo(QStringLiteral(__FILE__)).absolutePath() + QStringLiteral("/../resources/marks"));
}

} // namespace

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

    // Milestone 35k: the sets of marks of the three categories
    void everyCategoryHasItsOwnSet()
    {
        QCOMPARE(BeerMarks::markSet(ItemCategory::Beer), BeerMarks::kBars);
        QCOMPARE(BeerMarks::markSet(ItemCategory::Wine), BeerMarks::kVees);
        QCOMPARE(BeerMarks::markSet(ItemCategory::Drink), BeerMarks::kMen);
        QCOMPARE(BeerMarks::markSet(ItemCategory::Food), BeerMarks::kBars);
    }

    void allFiveShapesOccurInEverySet()
    {
        for (const int category : {int(ItemCategory::Beer), int(ItemCategory::Wine), int(ItemCategory::Drink)}) {
            QSet<int> seen;
            for (int index = 0; index < 100; ++index) {
                const int mark = BeerMarks::mark(category, 7, index);
                QCOMPARE(mark / BeerMarks::kShapeCount, BeerMarks::markSet(category));
                seen.insert(mark % BeerMarks::kShapeCount);
            }
            QCOMPARE(seen.size(), BeerMarks::kShapeCount);
        }
    }

    void everyMarkHasAPicture()
    {
        QSet<QString> sources;
        for (int mark = 0; mark < BeerMarks::kSetCount * BeerMarks::kShapeCount; ++mark) {
            const QString source = BeerMarks::source(mark);
            sources.insert(source);
            // the file exists in the resources of the application: qrc:/qt/qml/Pivnicek/marks/<name> is resources/marks/<name>
            const QString name = source.mid(source.lastIndexOf(u'/') + 1);
            QVERIFY2(QFile::exists(marksDir().filePath(name)), qPrintable(name));
        }
        QCOMPARE(sources.size(), BeerMarks::kSetCount * BeerMarks::kShapeCount);
        QCOMPARE(BeerMarks::source(0), QStringLiteral("qrc:/qt/qml/Pivnicek/marks/mark1.svg"));
        QCOMPARE(BeerMarks::source(5), QStringLiteral("qrc:/qt/qml/Pivnicek/marks/wine1.svg"));
        QCOMPARE(BeerMarks::source(14), QStringLiteral("qrc:/qt/qml/Pivnicek/marks/drink5.svg"));
    }

    void barsAreNarrowerThanTheOtherMarks()
    {
        QVERIFY(BeerMarks::aspect(2) < BeerMarks::aspect(7));
        QCOMPARE(BeerMarks::aspect(7), BeerMarks::aspect(12));
    }

    void aCheckHasOneMarkPerCountedUnitEntryAfterEntry()
    {
        const QList<int> marks = BeerMarks::marks({ItemCategory::Beer, ItemCategory::Wine, ItemCategory::Drink},
                                                  {10, 11, 12}, {2, 0, 3});
        QCOMPARE(marks.size(), 5);
        QCOMPARE(marks.at(0), BeerMarks::mark(ItemCategory::Beer, 10, 0));
        QCOMPARE(marks.at(1), BeerMarks::mark(ItemCategory::Beer, 10, 1));
        for (int i = 0; i < 3; ++i)
            QCOMPARE(marks.at(2 + i), BeerMarks::mark(ItemCategory::Drink, 12, i));
        QVERIFY(BeerMarks::marks({}, {}, {}).isEmpty());
    }

    void aMarkKeepsItsPictureWhenAnotherEntryChanges()
    {
        const QList<int> before = BeerMarks::marks({ItemCategory::Beer, ItemCategory::Wine}, {10, 11}, {4, 3});
        // more beers of the first entry, and a new entry in front of the wine: the wine marks stay as they were
        const QList<int> after = BeerMarks::marks({ItemCategory::Beer, ItemCategory::Drink, ItemCategory::Wine}, {10, 12, 11},
                                                  {9, 2, 3});
        QCOMPARE(after.mid(after.size() - 3), before.mid(4));
        QCOMPARE(after.mid(0, 4), before.mid(0, 4));
    }

    void marksAreOrderedByTheTimeOfTheirAdditionOverTheWholeCheck()
    {
        // beer (seed 10) added at 1 and 4, wine (seed 11) at 2, drink (seed 12) at 3 and 5
        const QList<int> marks = BeerMarks::marks({ItemCategory::Beer, ItemCategory::Wine, ItemCategory::Drink}, {10, 11, 12},
                                                  {2, 1, 2}, {{1, 4}, {2}, {3, 5}});
        QCOMPARE(marks,
                 (QList<int>{BeerMarks::mark(ItemCategory::Beer, 10, 0), BeerMarks::mark(ItemCategory::Wine, 11, 0),
                             BeerMarks::mark(ItemCategory::Drink, 12, 0), BeerMarks::mark(ItemCategory::Beer, 10, 1),
                             BeerMarks::mark(ItemCategory::Drink, 12, 1)}));
    }

    void aMarkWithoutARecordComesFirstAndEqualTimesKeepTheOrderOfTheEntries()
    {
        // the beer has one record only (an older version made the other mark); the wine and the drink share a time
        const QList<int> marks = BeerMarks::marks({ItemCategory::Beer, ItemCategory::Wine, ItemCategory::Drink}, {10, 11, 12},
                                                  {2, 1, 1}, {{7}, {5}, {5}});
        QCOMPARE(marks,
                 (QList<int>{BeerMarks::mark(ItemCategory::Beer, 10, 1), BeerMarks::mark(ItemCategory::Wine, 11, 0),
                             BeerMarks::mark(ItemCategory::Drink, 12, 0), BeerMarks::mark(ItemCategory::Beer, 10, 0)}));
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

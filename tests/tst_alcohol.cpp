// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "alcoholcalculationservice.h"
#include "guest.h"
#include "numberformat.h"

#include <QtTest>

#include <cmath>

namespace {

constexpr qint64 minute = 60 * 1000;
constexpr qint64 hour = 60 * minute;

using Gender = AlcoholCalculationService::Gender;

Guest guest(Guest::Gender gender, int age, double weightKg, int heightCm)
{
    Guest result;
    result.gender = gender;
    result.age = age;
    result.weightKg = weightKg;
    result.heightCm = heightCm;
    // The tests of the concentration and of the volume count toward 0; the threshold has its own tests
    result.sobrietyThreshold = 0;
    return result;
}

// An entry of a beer check as the tests describe it: the volume, the alcohol, the counter and the additions
struct Standard
{
    int volumeMl = 0;
    double alcoholPercent = 0;
    int count = 0;
    QList<qint64> recordTimes;
};

Entry entryOf(int volumeMl, double alcoholPercent, int count, const QList<qint64> &additions)
{
    Entry entry;
    entry.item.name = QStringLiteral("Drink");
    entry.item.volumeMl = volumeMl;
    entry.item.alcohol = alcoholPercent;
    entry.count = count;
    entry.additionTimes = additions;
    return entry;
}

// The estimate of a beer check: the primary beer with its additions and the other entries
AlcoholCalculationService::Result estimateOf(const Guest &guest, int beerVolumeMl, double beerAlcoholPercent,
                                           const QList<qint64> &records, double averageMinutes, qint64 nowMs,
                                           AlcoholCalculationService::AlcoholMetering metering
                                           = AlcoholCalculationService::AlcoholMetering::Continuous,
                                           const QList<Standard> &standard = {})
{
    QList<Entry> others;
    for (const Standard &entry : standard)
        others.append(entryOf(entry.volumeMl, entry.alcoholPercent, entry.count, entry.recordTimes));
    return AlcoholCalculationService::estimate(guest, entryOf(beerVolumeMl, beerAlcoholPercent, records.size(), records),
                                               others, averageMinutes, nowMs, metering);
}

bool near(double actual, double expected, double tolerance = 1e-3)
{
    return std::abs(actual - expected) <= tolerance;
}

}

class TstAlcohol : public QObject
{
    Q_OBJECT

private slots:
    void init() { QLocale::setDefault(QLocale::c()); }
    void cleanupTestCase() { QLocale::setDefault(QLocale::c()); }

    void theExampleOfTheDocumentWithWatson()
    {
        // Male, 35, 80 kg, 180 cm, 2000 ml (4 beers), 5 %, drinking for 3 hours. By hand: ethanol 2000 * 0.05 * 0.8 = 80 g;
        // total body water 2.447 - 3.2046 + 19.332 + 26.896 = 45.4704 l; r = 0.56838;
        // 80 / (80 * 0.56838) - 0.15 * 3 = 1.30937 per mille; 1.30937 / 0.15 = 8.7291 hours
        const AlcoholCalculationService::Result result = AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 2000, 5, 3);
        QVERIFY(near(result.alcoholGrams, 80.0));
        QVERIFY2(near(result.concentration, 1.30937), qPrintable(QString::number(result.concentration, 'f', 5)));
        QVERIFY2(near(result.hoursToSober, 8.7291), qPrintable(QString::number(result.hoursToSober, 'f', 4)));
    }

    void theExampleOfTheDocumentWithTheFallbackFactor()
    {
        // Without the height the Widmark factor 0.70 is used: 80 / (80 * 0.7) - 0.45 = 0.97857; 0.97857 / 0.15 = 6.5238 hours
        const AlcoholCalculationService::Result result = AlcoholCalculationService::calculate(Gender::Male, 35, 80, 0, 2000, 5, 3);
        QVERIFY(near(result.alcoholGrams, 80.0));
        QVERIFY2(near(result.concentration, 0.978571, 1e-5), qPrintable(QString::number(result.concentration, 'f', 6)));
        QVERIFY2(near(result.hoursToSober, 6.523810, 1e-4), qPrintable(QString::number(result.hoursToSober, 'f', 6)));

        // A negative height is the same as none
        QCOMPARE(AlcoholCalculationService::calculate(Gender::Male, 35, 80, -1, 2000, 5, 3).concentration, result.concentration);
    }

    void aFemaleCase()
    {
        // Female, 30, 65 kg, 165 cm, 1000 ml, 5 %, 2 hours: ethanol 40 g; total body water
        // -2.097 + 17.6385 + 16.029 = 31.5705 l; r = 0.4857; 40 / (65 * 0.4857) - 0.12 * 2 = 1.02700; 1.027 / 0.12 = 8.5583 h
        const AlcoholCalculationService::Result result = AlcoholCalculationService::calculate(Gender::Female, 30, 65, 165, 1000, 5, 2);
        QVERIFY(near(result.alcoholGrams, 40.0));
        QVERIFY2(near(result.concentration, 1.0270), qPrintable(QString::number(result.concentration, 'f', 5)));
        QVERIFY2(near(result.hoursToSober, 8.5583), qPrintable(QString::number(result.hoursToSober, 'f', 4)));

        // The fallback factor of a woman is 0.60: 40 / (65 * 0.6) - 0.24 = 0.78564
        QVERIFY(near(AlcoholCalculationService::calculate(Gender::Female, 30, 65, 0, 1000, 5, 2).concentration, 0.785641, 1e-5));
    }

    void theAgeOnlyMattersForMenWithWatson()
    {
        const double young = AlcoholCalculationService::calculate(Gender::Male, 20, 80, 180, 1000, 5, 0).concentration;
        const double old = AlcoholCalculationService::calculate(Gender::Male, 80, 80, 180, 1000, 5, 0).concentration;
        QVERIFY(old > young); // less body water, a higher concentration
        QCOMPARE(AlcoholCalculationService::calculate(Gender::Female, 20, 65, 165, 1000, 5, 0).concentration,
                 AlcoholCalculationService::calculate(Gender::Female, 80, 65, 165, 1000, 5, 0).concentration);
    }

    void aDrinkWithoutAlcoholGivesNothing()
    {
        const AlcoholCalculationService::Result result = AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 2000, 0, 1);
        QCOMPARE(result.alcoholGrams, 0.0);
        QCOMPARE(result.concentration, 0.0);
        QCOMPARE(result.hoursToSober, 0.0);
    }

    void theConcentrationNeverFallsBelowZero()
    {
        // One 500 ml beer gives about 0.35 per mille, which the body eliminates in 3 hours: after 10 hours it is not negative
        const AlcoholCalculationService::Result result = AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 500, 5, 10);
        QCOMPARE(result.concentration, 0.0);
        QCOMPARE(result.hoursToSober, 0.0);
    }

    void aWrongWeightDoesNotDivideByZero()
    {
        const AlcoholCalculationService::Result result = AlcoholCalculationService::calculate(Gender::Male, 35, 0, 180, 500, 5, 0);
        QCOMPARE(result.concentration, 0.0);
        QCOMPARE(result.hoursToSober, 0.0);
    }

    void hoursToSoberIsTheConcentrationOverTheEliminationRate()
    {
        const AlcoholCalculationService::Result male = AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 1000, 5, 1);
        QVERIFY(male.concentration > 0);
        QVERIFY(near(male.hoursToSober, male.concentration / 0.15, 1e-9));
        const AlcoholCalculationService::Result female = AlcoholCalculationService::calculate(Gender::Female, 35, 60, 170, 1000, 5, 1);
        QVERIFY(female.concentration > 0);
        QVERIFY(near(female.hoursToSober, female.concentration / 0.12, 1e-9));
    }

    void theSoberTimeCountsTowardTheSobrietyThreshold()
    {
        // The example of the document with the threshold of 0.3 per mille: the concentration stays 1.30937, the time to
        // sober is (1.30937 - 0.3) / 0.15 = 6.7291 hours instead of 8.7291
        const AlcoholCalculationService::Result result =
            AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 2000, 5, 3, 0.3);
        QVERIFY2(near(result.concentration, 1.30937), qPrintable(QString::number(result.concentration, 'f', 5)));
        QVERIFY2(near(result.hoursToSober, 6.7291), qPrintable(QString::number(result.hoursToSober, 'f', 4)));
    }

    void aConcentrationAtOrBelowTheThresholdIsSober()
    {
        // One 500 ml beer right away is about 0.4399 per mille; with a higher threshold there is nothing to wait for
        const AlcoholCalculationService::Result below = AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 500, 5, 0, 1.0);
        QVERIFY(below.concentration > 0);
        QCOMPARE(below.hoursToSober, 0.0);
        // A threshold equal to the concentration is sober too
        const AlcoholCalculationService::Result equal =
            AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 500, 5, 0, below.concentration);
        QCOMPARE(equal.hoursToSober, 0.0);
    }

    void theEstimateUsesTheThresholdOfTheGuest()
    {
        const qint64 now = 1000 * hour;
        const QList<qint64> records{now - 210 * minute, now - 150 * minute, now - 90 * minute, now - 40 * minute};
        Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        g.sobrietyThreshold = 0.3;
        const AlcoholCalculationService::Result estimate = estimateOf(g, 500, 5, records, 30, now);
        const AlcoholCalculationService::Result expected =
            AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 2000, 5, 3.5, 0.3);
        QCOMPARE(estimate.concentration, expected.concentration);
        QCOMPARE(estimate.hoursToSober, expected.hoursToSober);
        // The threshold shortens the wait by threshold / beta but never below 0
        g.sobrietyThreshold = 0;
        QVERIFY(near(estimateOf(g, 500, 5, records, 30, now).hoursToSober,
                     estimate.hoursToSober + 0.3 / 0.15, 1e-9));
    }

    void theConsumedFractionOfTheExampleOfTheDocument()
    {
        // The average is 30 minutes and 5 minutes have elapsed: 1/6 of the beer
        QVERIFY(near(AlcoholCalculationService::consumedFraction(0, 5 * minute, 30), 1.0 / 6, 1e-12));
    }

    void theConsumedFractionIsClamped()
    {
        QCOMPARE(AlcoholCalculationService::consumedFraction(0, 0, 30), 0.0);
        QCOMPARE(AlcoholCalculationService::consumedFraction(0, 30 * minute, 30), 1.0);
        QCOMPARE(AlcoholCalculationService::consumedFraction(0, 31 * minute, 30), 1.0);
        QCOMPARE(AlcoholCalculationService::consumedFraction(0, 100 * hour, 30), 1.0);
        // A beer from the future (the clock was set back) is not consumed at all
        QCOMPARE(AlcoholCalculationService::consumedFraction(10 * minute, 0, 30), 0.0);
        // No usable average: the whole beer
        QCOMPARE(AlcoholCalculationService::consumedFraction(0, 1, 0), 1.0);
    }

    void oneBeerCountsWithItsConsumedFraction()
    {
        const qint64 now = 100 * hour;
        QVERIFY(near(AlcoholCalculationService::consumedVolumeMl({now - 5 * minute}, 500, 30, now), 500.0 / 6, 1e-9));
        QCOMPARE(AlcoholCalculationService::consumedVolumeMl({now - 30 * minute}, 500, 30, now), 500.0);
        QCOMPARE(AlcoholCalculationService::consumedVolumeMl({now}, 500, 30, now), 0.0);
        QCOMPARE(AlcoholCalculationService::consumedVolumeMl({}, 500, 30, now), 0.0);
    }

    void twoBeersOfDifferentAges()
    {
        // 500 ml beers added 15 and 5 minutes ago, average 30 minutes: the older one counts in full, the newest by its
        // fraction: 500 + 500 / 6
        const qint64 now = 100 * hour;
        const QList<qint64> records{now - 15 * minute, now - 5 * minute};
        QVERIFY(near(AlcoholCalculationService::consumedVolumeMl(records, 500, 30, now), 500 + 500.0 / 6, 1e-9));
        // The same beers with the average of 60 minutes: 500 + 500 / 12
        QVERIFY(near(AlcoholCalculationService::consumedVolumeMl(records, 500, 60, now), 500 + 500.0 / 12, 1e-9));
        // Old beers are consumed completely
        QCOMPARE(AlcoholCalculationService::consumedVolumeMl({now - 40 * minute, now - 31 * minute}, 500, 30, now), 1000.0);
    }

    void threeBeersAndTheNewestOlderThanTheAverage()
    {
        const qint64 now = 100 * hour;
        // The newest beer is 10 minutes old, average 30: 2 * 500 + 500 / 3
        const QList<qint64> records{now - 70 * minute, now - 40 * minute, now - 10 * minute};
        QVERIFY(near(AlcoholCalculationService::consumedVolumeMl(records, 500, 30, now), 1000 + 500.0 / 3, 1e-9));
        // The newest beer is older than the average: everything is consumed
        QCOMPARE(AlcoholCalculationService::consumedVolumeMl({now - 70 * minute, now - 50 * minute, now - 40 * minute}, 500, 30, now),
                 1500.0);
    }

    void theOrderOfTheRecordsDoesNotMatterForTheConsumedVolume()
    {
        const qint64 now = 100 * hour;
        const double sorted =
            AlcoholCalculationService::consumedVolumeMl({now - 70 * minute, now - 40 * minute, now - 10 * minute}, 500, 30, now);
        QCOMPARE(AlcoholCalculationService::consumedVolumeMl({now - 10 * minute, now - 70 * minute, now - 40 * minute}, 500, 30, now),
                 sorted);
    }

    void immediateMeteringCountsEveryBeerInFull()
    {
        const qint64 now = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        // Two 500 ml beers: the newest was added 5 minutes ago, the first 65 minutes ago
        const QList<qint64> records{now - 65 * minute, now - 5 * minute};
        const AlcoholCalculationService::Result immediate =
            estimateOf(g, 500, 5, records, 30, now, AlcoholCalculationService::AlcoholMetering::Immediate);
        const AlcoholCalculationService::Result expected = AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 1000, 5, 65.0 / 60);
        QCOMPARE(immediate.alcoholGrams, expected.alcoholGrams);
        QCOMPARE(immediate.concentration, expected.concentration);
        QCOMPARE(immediate.hoursToSober, expected.hoursToSober);

        // A beer that was just added counts at once, while the continuous metering counts nothing yet
        const AlcoholCalculationService::Result justNow =
            estimateOf(g, 500, 5, {now}, 30, now, AlcoholCalculationService::AlcoholMetering::Immediate);
        QCOMPARE(justNow.alcoholGrams, 20.0);
        QVERIFY(justNow.concentration > 0.3);
        QCOMPARE(estimateOf(g, 500, 5, {now}, 30, now).concentration, 0.0);

        // No records: no estimate in any mode
        const AlcoholCalculationService::Result none =
            estimateOf(g, 500, 5, {}, 30, now, AlcoholCalculationService::AlcoholMetering::Immediate);
        QCOMPARE(none.concentration, 0.0);
    }

    void immediateIsNeverBelowContinuousAndTheyMeetWhenTheNewestBeerIsConsumed()
    {
        const qint64 start = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        const QList<qint64> records{start, start + 20 * minute};
        for (const qint64 elapsed : {20, 25, 35, 49, 50, 51, 80, 200}) {
            const qint64 now = start + elapsed * minute;
            const double continuous = estimateOf(g, 500, 5, records, 30, now).concentration;
            const double immediate =
                estimateOf(g, 500, 5, records, 30, now, AlcoholCalculationService::AlcoholMetering::Immediate)
                    .concentration;
            QVERIFY2(immediate >= continuous, qPrintable(QString::number(elapsed)));
            if (elapsed >= 50) // the newest beer (added at 20 minutes) is consumed: the modes are the same
                QCOMPARE(immediate, continuous);
            else
                QVERIFY2(immediate > continuous, qPrintable(QString::number(elapsed)));
        }
    }

    void noRecordsGiveNoEstimate()
    {
        const AlcoholCalculationService::Result result =
            estimateOf(guest(Guest::Gender::Male, 35, 80, 180), 500, 5, {}, 30, 1000 * hour);
        QCOMPARE(result.alcoholGrams, 0.0);
        QCOMPARE(result.concentration, 0.0);
        QCOMPARE(result.hoursToSober, 0.0);
    }

    void theEstimateUsesTheConsumedVolumeAndTheTimeSinceTheFirstBeer()
    {
        // Four 500 ml beers of 5 %, every hour, the last one added a while ago: all are consumed (average 30 minutes), the
        // elimination counts from the first beer (3.5 hours ago)
        const qint64 now = 1000 * hour;
        const QList<qint64> records{now - 210 * minute, now - 150 * minute, now - 90 * minute, now - 40 * minute};
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        const AlcoholCalculationService::Result estimate = estimateOf(g, 500, 5, records, 30, now);
        const AlcoholCalculationService::Result expected = AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 2000, 5, 3.5);
        QCOMPARE(estimate.alcoholGrams, expected.alcoholGrams);
        QCOMPARE(estimate.concentration, expected.concentration);
        QCOMPARE(estimate.hoursToSober, expected.hoursToSober);
        QVERIFY(estimate.concentration > 0.5);

        // The order of the records does not matter
        const QList<qint64> shuffled{records[2], records[0], records[3], records[1]};
        QCOMPARE(estimateOf(g, 500, 5, shuffled, 30, now).concentration, estimate.concentration);
    }

    void aBeerRightAfterAddingCountsAsNothingYet()
    {
        const qint64 now = 1000 * hour;
        const AlcoholCalculationService::Result result =
            estimateOf(guest(Guest::Gender::Male, 35, 80, 180), 500, 5, {now}, 30, now);
        QCOMPARE(result.alcoholGrams, 0.0);
        QCOMPARE(result.concentration, 0.0);
    }

    void aFemaleGuestIsCalculatedAsFemale()
    {
        const qint64 now = 1000 * hour;
        const QList<qint64> records{now - 60 * minute};
        const AlcoholCalculationService::Result result =
            estimateOf(guest(Guest::Gender::Female, 30, 65, 165), 1000, 5, records, 30, now);
        const AlcoholCalculationService::Result expected = AlcoholCalculationService::calculate(Gender::Female, 30, 65, 165, 1000, 5, 1);
        QCOMPARE(result.concentration, expected.concentration);
    }

    void theSoberTimeMovesLaterWhileABeerIsConsumedAndThenStays()
    {
        // The estimate answers "if I stop drinking now": the sober time is t + hoursToSober
        const qint64 start = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        const auto soberAt = [&](qint64 elapsedMs) {
            const qint64 now = start + elapsedMs;
            const AlcoholCalculationService::Result r = estimateOf(g, 500, 5, {start}, 30, now);
            return static_cast<double>(now) + r.hoursToSober * hour;
        };

        QVERIFY(soberAt(10 * minute) > soberAt(0));
        QVERIFY(soberAt(20 * minute) > soberAt(10 * minute));
        QVERIFY(soberAt(30 * minute) > soberAt(20 * minute));
        // Once the beer is consumed the time stays (within a millisecond)
        QVERIFY(std::abs(soberAt(40 * minute) - soberAt(30 * minute)) < 1);
        QVERIFY(std::abs(soberAt(60 * minute) - soberAt(30 * minute)) < 1);
        // A changed average changes how fast the beer is consumed: with a longer average the beer is less consumed at 10 minutes
        const qint64 now = start + 10 * minute;
        QVERIFY(estimateOf(g, 500, 5, {start}, 60, now).concentration
                < estimateOf(g, 500, 5, {start}, 30, now).concentration);
    }

    void theConcentrationOfOneAndFourBeersAfterTheWholeAverage()
    {
        // By hand (male, 35 y, 75 kg default weight, 180 cm): total body water 2.447 - 3.2046 + 19.332 + 25.215 = 43.7894 l,
        // r = 0.583859. One 500 ml beer of 5 % (20 g), 30 minutes after it: 20 / (75 * 0.583859) - 0.075 = 0.38175 per mille
        const qint64 now = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 75, 180);
        const AlcoholCalculationService::Result one = estimateOf(g, 500, 5, {now - 30 * minute}, 30, now);
        QVERIFY2(near(one.concentration, 0.381743, 1e-4), qPrintable(QString::number(one.concentration, 'f', 6)));

        // Four beers, one every 30 minutes, the last one 30 minutes ago: 80 g, 1.5 hours since the first
        const QList<qint64> four{now - 120 * minute, now - 90 * minute, now - 60 * minute, now - 30 * minute};
        const AlcoholCalculationService::Result all = estimateOf(g, 500, 5, four, 30, now);
        QVERIFY2(near(all.concentration, 80 / (75 * 0.583859) - 0.15 * 2.0, 1e-3), qPrintable(QString::number(all.concentration, 'f', 6)));
    }

    // ---- the standard entries of a beer check (SPEC.MD 3.15, milestone 35h) ----

    void standardEntriesCountInFullAndTheirGramsAreSummedBeforeTheFormula()
    {
        // Male, 35, 80 kg, 180 cm. The primary beer (500 ml, 5 %) was added 60 minutes ago and is consumed (30 minutes);
        // a wine of 100 ml and 12 % twice (9.6 g each) and a shot of 40 ml and 40 % (12.8 g) were added 30 minutes ago.
        // The elimination starts at the first record of any entry: the beer, 1 hour ago.
        const qint64 now = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        const QList<Standard> standard{
            {100, 12, 2, {now - 30 * minute, now - 10 * minute}},
            {40, 40, 1, {now - 30 * minute}},
        };
        const AlcoholCalculationService::Result result = estimateOf(
            g, 500, 5, {now - 60 * minute}, 30, now, AlcoholCalculationService::AlcoholMetering::Continuous, standard);
        const double grams = 20.0 + 2 * 9.6 + 12.8; // 52 g
        QVERIFY(near(result.alcoholGrams, grams, 1e-9));
        const AlcoholCalculationService::Result expected =
            AlcoholCalculationService::calculateFromGrams(Gender::Male, 35, 80, 180, grams, 1.0);
        QCOMPARE(result.concentration, expected.concentration);
        QCOMPARE(result.hoursToSober, expected.hoursToSober);
        // The same result by the plain formula: 52 g = 2000 ml of 3.25 %
        QVERIFY(near(result.concentration, AlcoholCalculationService::calculate(Gender::Male, 35, 80, 180, 2000, 3.25, 1).concentration,
                     1e-9));
    }

    void aStandardEntryIsNotSpreadOverTheAverageConsumptionTime()
    {
        // A shot added just now counts in full (the primary beer added just now counts as nothing yet)
        const qint64 now = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        const QList<Standard> standard{{40, 40, 1, {now}}};
        const AlcoholCalculationService::Result result = estimateOf(
            g, 500, 5, {now}, 30, now, AlcoholCalculationService::AlcoholMetering::Continuous, standard);
        QVERIFY(near(result.alcoholGrams, 12.8, 1e-9));
        QVERIFY(result.concentration > 0);
    }

    void theEliminationStartsAtTheFirstRecordOfAnyEntry()
    {
        // The primary beer is 10 minutes old, a wine was added 2 hours ago: 2 hours of elimination
        const qint64 now = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        const QList<Standard> standard{{500, 12, 1, {now - 2 * hour}}};
        const AlcoholCalculationService::Result result = estimateOf(
            g, 500, 5, {now - 10 * minute}, 30, now, AlcoholCalculationService::AlcoholMetering::Continuous, standard);
        const double grams = 500 * 0.12 * 0.8 + 500 * 0.05 * 0.8 * (10.0 / 30);
        QVERIFY(near(result.alcoholGrams, grams, 1e-9));
        QCOMPARE(result.concentration,
                 AlcoholCalculationService::calculateFromGrams(Gender::Male, 35, 80, 180, grams, 2.0).concentration);
    }

    void standardEntriesWithoutThePrimaryRecordsStillCount()
    {
        // A check made before the beer history has no primary records; the standard entry has its own
        const qint64 now = 1000 * hour;
        const Guest g = guest(Guest::Gender::Female, 30, 65, 165);
        const QList<Standard> standard{{500, 5, 2, {now - 30 * minute, now - 20 * minute}}};
        const AlcoholCalculationService::Result result =
            estimateOf(g, 500, 5, {}, 30, now, AlcoholCalculationService::AlcoholMetering::Continuous, standard);
        QVERIFY(near(result.alcoholGrams, 40.0, 1e-9));
        QCOMPARE(result.concentration,
                 AlcoholCalculationService::calculateFromGrams(Gender::Female, 30, 65, 165, 40.0, 0.5).concentration);
    }

    void withoutAnyRecordTheEstimateIsEmptyEvenWithStandardEntries()
    {
        const qint64 now = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        const QList<Standard> standard{{500, 5, 3, {}}};
        const AlcoholCalculationService::Result result =
            estimateOf(g, 500, 5, {}, 30, now, AlcoholCalculationService::AlcoholMetering::Continuous, standard);
        QCOMPARE(result.alcoholGrams, 0.0);
        QCOMPARE(result.concentration, 0.0);
        QCOMPARE(result.hoursToSober, 0.0);
    }

    void immediateMeteringCountsThePrimaryInFullAndAddsTheStandardEntries()
    {
        const qint64 now = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        const QList<Standard> standard{{100, 12, 1, {now - 5 * minute}}};
        const AlcoholCalculationService::Result result = estimateOf(
            g, 500, 5, {now - 10 * minute, now}, 30, now, AlcoholCalculationService::AlcoholMetering::Immediate, standard);
        QVERIFY(near(result.alcoholGrams, 40.0 + 9.6, 1e-9)); // two beers in full and the wine
    }

    void aStandardEntryWithCounterZeroCountsNothing()
    {
        const qint64 now = 1000 * hour;
        const Guest g = guest(Guest::Gender::Male, 35, 80, 180);
        const QList<Standard> standard{{500, 5, 0, {now - 30 * minute}}};
        const AlcoholCalculationService::Result with = estimateOf(
            g, 500, 5, {now - 60 * minute}, 30, now, AlcoholCalculationService::AlcoholMetering::Continuous, standard);
        QCOMPARE(with.alcoholGrams, estimateOf(g, 500, 5, {now - 60 * minute}, 30, now).alcoholGrams);
    }

    void promilleTextFollowsTheLanguage_data()
    {
        QTest::addColumn<QLocale>("locale");
        QTest::addColumn<double>("value");
        QTest::addColumn<QString>("expected");

        const QLocale cs(QLocale::Czech, QLocale::CzechRepublic);
        const QLocale en(QLocale::English, QLocale::UnitedStates);
        QTest::newRow("cs") << cs << 0.45 << QStringLiteral("0,45 ‰");
        QTest::newRow("en") << en << 0.45 << QStringLiteral("0.45 ‰");
        QTest::newRow("cs two decimals are kept") << cs << 1.3 << QStringLiteral("1,30 ‰");
        QTest::newRow("en rounded") << en << 0.456 << QStringLiteral("0.46 ‰");
        QTest::newRow("zero") << en << 0.0 << QStringLiteral("0.00 ‰");
        QTest::newRow("negative is zero") << en << -0.2 << QStringLiteral("0.00 ‰");
    }

    void promilleTextFollowsTheLanguage()
    {
        QFETCH(QLocale, locale);
        QFETCH(double, value);
        QFETCH(QString, expected);
        QLocale::setDefault(locale);
        NumberFormat format;
        QCOMPARE(format.promille(value), expected);
    }

    void countdownText()
    {
        // HH:MM rounded up to whole minutes; 0 only when there is nothing left
        QCOMPARE(NumberFormat::countdown(0), QStringLiteral("00:00"));
        QCOMPARE(NumberFormat::countdown(1), QStringLiteral("00:01"));
        QCOMPARE(NumberFormat::countdown(59 * 1000), QStringLiteral("00:01"));
        QCOMPARE(NumberFormat::countdown(minute), QStringLiteral("00:01"));
        QCOMPARE(NumberFormat::countdown(61 * 1000), QStringLiteral("00:02"));
        QCOMPARE(NumberFormat::countdown(8 * hour + 43 * minute + 29 * 1000), QStringLiteral("08:44"));
        QCOMPARE(NumberFormat::countdown(26 * hour), QStringLiteral("26:00")); // hours are not wrapped at 24
        QCOMPARE(NumberFormat::countdown(100 * hour), QStringLiteral("100:00"));
        QCOMPARE(NumberFormat::countdown(-5000), QStringLiteral("00:00"));
    }
};

QTEST_GUILESS_MAIN(TstAlcohol)

#include "tst_alcohol.moc"

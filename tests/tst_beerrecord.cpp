// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beerhistorymodel.h"
#include "beerrecord.h"

#include <QSignalSpy>
#include <QtTest>

namespace {

constexpr qint64 minute = 60 * 1000;
constexpr qint64 start = 1763400000000; // an arbitrary evening

// Record times at the given minutes after the start
QList<qint64> at(std::initializer_list<double> minutes)
{
    QList<qint64> times;
    for (const double m : minutes)
        times.append(start + qRound64(m * minute));
    return times;
}

double average(double a0, const QList<qint64> &times, std::optional<qint64> editedAt = std::nullopt)
{
    return BeerRecords::averageConsumptionMinutes(a0, editedAt, times);
}

} // namespace

class TstBeerRecord : public QObject
{
    Q_OBJECT

private slots:
    void noOrOneRecordGivesTheStartingValue()
    {
        QCOMPARE(average(30, {}), 30.0);
        QCOMPARE(average(30, at({0})), 30.0);
        QCOMPARE(average(45.5, at({12})), 45.5);
    }

    void twoRecordsGiveTheMeanOfTheStartAndTheInterval()
    {
        QCOMPARE(average(30, at({0, 10})), 20.0); // (30 + 10) / 2
        QCOMPARE(average(30, at({5, 95})), 60.0); // (30 + 90) / 2
    }

    void threeRecordsGiveTheMeanOfTheTwoIntervals()
    {
        QCOMPARE(average(30, at({0, 10, 40})), 20.0); // (10 + 30) / 2
        QCOMPARE(average(999, at({0, 20, 40})), 20.0); // the starting value no longer matters
    }

    void onlyTheLastTwoIntervalsCount()
    {
        QCOMPARE(average(30, at({0, 100, 110, 140})), 20.0); // (10 + 30) / 2, not the 100 before
        QCOMPARE(average(30, at({0, 1, 2, 3, 4, 14, 44})), 20.0);
    }

    void fiveHundredRecords()
    {
        QList<qint64> times;
        for (int i = 0; i < 500; ++i)
            times.append(start + i * 7 * minute);
        QCOMPARE(average(30, times), 7.0);
        // ... and a slowing down at the end is followed
        times.append(times.last() + 13 * minute);
        times.append(times.last() + 17 * minute);
        QCOMPARE(average(30, times), 15.0);
    }

    void secondsAreNotRoundedAway()
    {
        QCOMPARE(average(30, at({0, 1.5, 4.5})), 2.25); // (1.5 + 3) / 2: the seconds count
        QCOMPARE(average(30, at({0, 2.5, 5})), 2.5);
    }

    void theResultIsClamped()
    {
        // a zero interval (two beers at once): at least one minute
        QCOMPARE(average(30, at({0, 0, 0})), 1.0);
        QCOMPARE(average(1, at({0, 0})), 1.0);
        // a 20-hour interval: at most 1000 minutes
        QCOMPARE(average(30, at({0, 1200, 2400})), 1000.0);
        QCOMPARE(average(1000, at({0, 1200})), 1000.0);
        // the starting value itself is also kept in the range
        QCOMPARE(average(5000, {}), 1000.0);
        QCOMPARE(average(0, {}), 1.0);
    }

    void aClockSetBackIsClamped()
    {
        // the second record is "before" the first one: a negative interval
        QCOMPARE(average(30, at({10, 0})), 10.0); // (30 - 10) / 2
        QCOMPARE(average(30, at({10, 0, -10})), 1.0);
    }

    void recordsBeforeTheEditAreIgnored()
    {
        const QList<qint64> times = at({0, 10, 40, 70});
        const std::optional<qint64> editedAt = start + 25 * minute; // between the 2nd and the 3rd record
        // only 40 and 70 count: one interval of 30 minutes
        QCOMPARE(average(60, times, editedAt), 45.0); // (60 + 30) / 2
        // after the next record: the mean of the last two intervals
        QCOMPARE(average(60, times + at({80}), editedAt), 20.0); // (30 + 10) / 2
    }

    void theCalculationStartsAgainFromTheNewStartingValue()
    {
        const QList<qint64> times = at({0, 10, 20});
        QCOMPARE(average(30, times), 10.0);
        // an edit after the last record: no record counts, the new value is the average
        QCOMPARE(average(50, times, start + 21 * minute), 50.0);
        // an edit before all the records changes nothing
        QCOMPARE(average(30, times, start - minute), 10.0);
    }

    void aRecordAtTheEditTimeIsNotAfterIt()
    {
        QCOMPARE(average(30, at({0, 10}), start + 10 * minute), 30.0);
        QCOMPARE(average(30, at({0, 10}), start), 30.0); // only the record of minute 10 counts
    }

    void takingABeerBackChangesTheAverageBack()
    {
        QList<qint64> times = at({0, 10, 40});
        QCOMPARE(average(30, times), 20.0);
        times.removeLast();
        QCOMPARE(average(30, times), 20.0 /* (30 + 10) / 2 */);
        times.removeLast();
        QCOMPARE(average(30, times), 30.0);
        times.removeLast();
        QCOMPARE(average(30, times), 30.0);
    }

    // ---- BeerHistoryModel ----

    void historyListsTheNewestFirst()
    {
        BeerHistoryModel model;
        QCOMPARE(model.count(), 0);
        QCOMPARE(model.newestText(), QString());
        QCOMPARE(model.roleNames().value(BeerHistoryModel::TimeRole), QByteArray("time"));
        QCOMPARE(model.roleNames().value(BeerHistoryModel::TextRole), QByteArray("text"));
        QCOMPARE(model.roleNames().value(BeerHistoryModel::DateTextRole), QByteArray("dateText"));
        QCOMPARE(model.roleNames().value(BeerHistoryModel::TimeTextRole), QByteArray("timeText"));
        QCOMPARE(model.roleNames().value(BeerHistoryModel::NewDayRole), QByteArray("newDay"));

        model.setTimes(at({0, 5, 9}));
        QCOMPARE(model.rowCount(), 3);
        QCOMPARE(model.data(model.index(0, 0), BeerHistoryModel::TimeRole).toDateTime(),
                 QDateTime::fromMSecsSinceEpoch(start + 9 * minute));
        QCOMPARE(model.data(model.index(2, 0), BeerHistoryModel::TimeRole).toDateTime(),
                 QDateTime::fromMSecsSinceEpoch(start));
        QCOMPARE(model.newestText(), BeerHistoryModel::format(start + 9 * minute));
    }

    void historyTextHasTheDateAndTheTimeWithoutSeconds()
    {
        const QDateTime time(QDate(2026, 11, 17), QTime(21, 5, 7)); // local time
        const qint64 ms = time.toMSecsSinceEpoch();
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        QCOMPARE(BeerHistoryModel::format(ms), QStringLiteral("2026-11-17 21:05"));
        QCOMPARE(BeerHistoryModel::formatDatePart(ms), QStringLiteral("2026-11-17"));
        QCOMPARE(BeerHistoryModel::formatTimePart(ms), QStringLiteral("21:05"));
        // Czech: day first
        QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));
        QCOMPARE(BeerHistoryModel::format(ms), QStringLiteral("17-11-2026 21:05"));
        QCOMPARE(BeerHistoryModel::formatDatePart(ms), QStringLiteral("17-11-2026"));
        QCOMPARE(BeerHistoryModel::formatTimePart(ms), QStringLiteral("21:05"));
        QLocale::setDefault(QLocale::c());
    }

    void historyRolesHaveNoSecondsAndMarkTheNewDays()
    {
        const auto ms = [](int day, int hour, int minuteOfHour) {
            return QDateTime(QDate(2026, 11, day), QTime(hour, minuteOfHour, 42)).toMSecsSinceEpoch(); // local time
        };
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
        BeerHistoryModel model;
        // Oldest first: two on the 14th, one at 23:58 and one at 00:03 across midnight, and one three days later
        model.setTimes({ms(14, 20, 0), ms(14, 22, 30), ms(15, 23, 58), ms(16, 0, 3), ms(19, 21, 5)});
        const auto role = [&model](int row, BeerHistoryModel::Role r) { return model.data(model.index(row, 0), r); };

        QCOMPARE(role(0, BeerHistoryModel::TimeTextRole).toString(), QStringLiteral("21:05"));
        QCOMPARE(role(0, BeerHistoryModel::DateTextRole).toString(), QStringLiteral("2026-11-19"));
        QCOMPARE(role(2, BeerHistoryModel::TimeTextRole).toString(), QStringLiteral("23:58"));

        // Newest first: a row is "new" when the older record (the next row) is on another day
        QCOMPARE(role(0, BeerHistoryModel::NewDayRole).toBool(), true); // 19th after the 16th
        QCOMPARE(role(1, BeerHistoryModel::NewDayRole).toBool(), true); // 00:03 after 23:58
        QCOMPARE(role(2, BeerHistoryModel::NewDayRole).toBool(), true); // 15th after the 14th
        QCOMPARE(role(3, BeerHistoryModel::NewDayRole).toBool(), false); // the same day as the older one
        QCOMPARE(role(4, BeerHistoryModel::NewDayRole).toBool(), false); // the oldest record

        // The newest keeps its flag when a record comes or goes
        model.addNewest(ms(19, 22, 0));
        QCOMPARE(role(0, BeerHistoryModel::NewDayRole).toBool(), false);
        QCOMPARE(role(1, BeerHistoryModel::NewDayRole).toBool(), true);
        model.removeNewest();
        QCOMPARE(role(0, BeerHistoryModel::NewDayRole).toBool(), true);

        // The date text follows the language and is announced as changed
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));
        model.refreshTexts();
        QVERIFY(changed.size() >= 1);
        QCOMPARE(role(0, BeerHistoryModel::DateTextRole).toString(), QStringLiteral("19-11-2026"));
        QLocale::setDefault(QLocale::c());
    }

    void historyAddsAndRemovesTheNewest()
    {
        BeerHistoryModel model;
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy counted(&model, &BeerHistoryModel::countChanged);

        model.addNewest(start);
        model.addNewest(start + minute);
        QCOMPARE(model.count(), 2);
        QCOMPARE(inserted.size(), 2);
        QCOMPARE(inserted.last().at(1).toInt(), 0); // at the top of the list
        QCOMPARE(model.newestText(), BeerHistoryModel::format(start + minute));

        model.removeNewest();
        QCOMPARE(model.count(), 1);
        QCOMPARE(removed.size(), 1);
        QCOMPARE(model.newestText(), BeerHistoryModel::format(start));
        model.removeNewest();
        model.removeNewest(); // nothing to remove
        QCOMPARE(model.count(), 0);
        QCOMPARE(removed.size(), 2);
        QCOMPARE(counted.size(), 4);
    }

    void historyWithFiveHundredRecords()
    {
        BeerHistoryModel model;
        QList<qint64> times;
        for (int i = 0; i < 500; ++i)
            times.append(start + i * minute);
        model.setTimes(times);
        QCOMPARE(model.count(), 500);
        QCOMPARE(model.data(model.index(0, 0), BeerHistoryModel::TextRole).toString(),
                 BeerHistoryModel::format(start + 499 * minute));
        QVERIFY(!model.index(500, 0).isValid());
    }
};

QTEST_GUILESS_MAIN(TstBeerRecord)
#include "tst_beerrecord.moc"

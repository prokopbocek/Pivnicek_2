// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkmodel.h"
#include "database.h"
#include "testhelpers.h"
#include "menuitemmodel.h"

#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

namespace {

QStringList names(const CheckModel &model)
{
    QStringList result;
    for (int row = 0; row < model.rowCount(); ++row)
        result << model.data(model.index(row, 0), CheckModel::NameRole).toString();
    return result;
}

int counter(const CheckModel &model, int row)
{
    return model.data(model.index(row, 0), CheckModel::CountRole).toInt();
}

} // namespace

class TstCheckModel : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_path = m_dir.filePath(QStringLiteral("test.db"));
        // Only the test that reads the data back through a new connection needs the file; the others run in memory
        const bool onDisk = QLatin1String(QTest::currentTestFunction()) == QLatin1String("checkIsReadBackByANewInstance");
        m_db = new Database(onDisk ? m_path : Database::memoryPath());
        QVERIFY(m_db->open());
        m_repos = new TestHelpers::RepositoriesScope(*m_db);
        m_menu = new MenuItemModel();
        m_kozel = m_menu->addItem(ItemCategory::Beer, QStringLiteral("Kozel"), 40, 500, 4.0);
        m_cola = m_menu->addItem(ItemCategory::Drink, QStringLiteral("Cola"), 30, 330, 0);
        m_gulas = m_menu->addItem(ItemCategory::Food, QStringLiteral("Guláš"), 150, QVariant(), QVariant());
        QVERIFY(m_kozel > 0 && m_cola > 0 && m_gulas > 0);
    }
    void cleanup()
    {
        delete m_menu;
        delete m_repos;
        delete m_db;
        m_repos = nullptr;
        m_menu = nullptr;
        m_db = nullptr;
        QFile::remove(m_path);
    }

    void startsEmpty()
    {
        CheckModel check(m_db);
        QCOMPARE(check.rowCount(), 0);
        QCOMPARE(check.property("count").toInt(), 0);
    }

    void newEntryStartsWithCounterOne()
    {
        CheckModel check(m_db);
        QSignalSpy inserted(&check, &QAbstractItemModel::rowsInserted);
        QSignalSpy countChanged(&check, &CheckModel::countChanged);

        QVERIFY(check.addMenuItem(m_kozel));
        QCOMPARE(inserted.count(), 1);
        QCOMPARE(countChanged.count(), 1);
        QCOMPARE(check.rowCount(), 1);

        const QModelIndex index = check.index(0, 0);
        QCOMPARE(check.data(index, CheckModel::MenuItemIdRole).toLongLong(), m_kozel);
        QCOMPARE(check.data(index, CheckModel::CategoryRole).toInt(), int(ItemCategory::Beer));
        QCOMPARE(check.data(index, CheckModel::NameRole).toString(), QStringLiteral("Kozel"));
        QCOMPARE(check.data(index, CheckModel::PriceRole).toDouble(), 40.0);
        QCOMPARE(check.data(index, CheckModel::VolumeMlRole).toInt(), 500);
        QCOMPARE(check.data(index, CheckModel::AlcoholRole).toDouble(), 4.0);
        QCOMPARE(check.data(index, CheckModel::CountRole).toInt(), 1);
        QCOMPARE(m_db->checkEntries(m_db->currentCheck()->id).first().count, 1);
        QCOMPARE(check.roleNames().value(CheckModel::CountRole), QByteArray("count"));
    }

    void addingUnknownItemFails()
    {
        CheckModel check(m_db);
        QVERIFY(!check.addMenuItem(m_gulas + 100));
        QCOMPARE(check.rowCount(), 0);
    }

    void sameItemCanBeOnTheCheckRepeatedly()
    {
        CheckModel check(m_db);
        QVERIFY(check.addMenuItem(m_kozel));
        QVERIFY(check.addMenuItem(m_cola));
        QVERIFY(check.addMenuItem(m_kozel));
        QCOMPARE(names(check), (QStringList{QStringLiteral("Kozel"), QStringLiteral("Cola"), QStringLiteral("Kozel")}));
        // independent counters
        QVERIFY(check.increment(0));
        QCOMPARE(counter(check, 0), 2);
        QCOMPARE(counter(check, 2), 1);
    }

    void incrementAndDecrement()
    {
        CheckModel check(m_db);
        check.addMenuItem(m_kozel);
        QSignalSpy changed(&check, &QAbstractItemModel::dataChanged);

        QVERIFY(check.increment(0));
        QVERIFY(check.increment(0));
        QVERIFY(check.increment(0));
        QCOMPARE(counter(check, 0), 4);
        QCOMPARE(changed.count(), 3);
        QCOMPARE(changed.first().at(2).value<QList<int>>(), QList<int>{CheckModel::CountRole});

        QVERIFY(check.decrement(0));
        QCOMPARE(counter(check, 0), 3);
        QCOMPARE(check.rowCount(), 1); // above 0 the entry stays
        QCOMPARE(m_db->checkEntries(m_db->currentCheck()->id).first().count, 3);
    }

    void decrementAtZeroRemovesTheEntry()
    {
        CheckModel check(m_db);
        check.addMenuItem(m_kozel);
        check.addMenuItem(m_cola);
        QCOMPARE(counter(check, 0), 1);
        QVERIFY(check.decrement(0));
        QCOMPARE(counter(check, 0), 0);
        QCOMPARE(check.rowCount(), 2); // 1 -> 0 does not remove the entry

        QSignalSpy removed(&check, &QAbstractItemModel::rowsRemoved);
        QSignalSpy countChanged(&check, &CheckModel::countChanged);
        QVERIFY(check.decrement(0)); // at 0 the entry is removed
        QCOMPARE(removed.count(), 1);
        QCOMPARE(countChanged.count(), 1);
        QCOMPARE(names(check), QStringList{QStringLiteral("Cola")});
        QCOMPARE(m_db->checkEntries(m_db->currentCheck()->id).size(), 1);

        QCOMPARE(counter(check, 0), 1);
        QVERIFY(check.decrement(0)); // 1 -> 0
        QCOMPARE(check.rowCount(), 1);
        QVERIFY(check.decrement(0)); // the last entry too
        QCOMPARE(check.rowCount(), 0);
        QVERIFY(!check.decrement(0)); // nothing left
    }

    void invalidRowsAreRejected()
    {
        CheckModel check(m_db);
        check.addMenuItem(m_kozel);
        QVERIFY(!check.increment(1));
        QVERIFY(!check.increment(-1));
        QVERIFY(!check.decrement(5));
        QVERIFY(!check.decrement(-1));
        QVERIFY(!check.remove(1));
        QCOMPARE(check.rowCount(), 1);
    }

    void removeRow()
    {
        CheckModel check(m_db);
        check.addMenuItem(m_kozel);
        check.addMenuItem(m_cola);
        check.addMenuItem(m_gulas);
        QSignalSpy removed(&check, &QAbstractItemModel::rowsRemoved);
        QSignalSpy countChanged(&check, &CheckModel::countChanged);

        QVERIFY(check.remove(1));
        QCOMPARE(removed.count(), 1);
        QCOMPARE(countChanged.count(), 1);
        QCOMPARE(names(check), (QStringList{QStringLiteral("Kozel"), QStringLiteral("Guláš")}));
        QCOMPARE(m_db->checkEntries(m_db->currentCheck()->id).size(), 2);
    }

    void checkIsReadBackByANewInstance()
    {
        {
            CheckModel check(m_db);
            check.addMenuItem(m_kozel);
            check.addMenuItem(m_gulas);
            check.addMenuItem(m_kozel);
            check.increment(1);
            check.increment(1);
            check.increment(1);
            check.increment(2);
            check.decrement(2); // 2 -> 1
            check.decrement(0); // 1 -> 0
            check.decrement(0); // 0 -> removed
        }
        // a completely new database connection and models, as after an application restart
        delete m_menu;
        delete m_repos;
        delete m_db;
        m_repos = nullptr;
        m_db = new Database(m_path);
        QVERIFY(m_db->open());
        m_repos = new TestHelpers::RepositoriesScope(*m_db);
        m_menu = new MenuItemModel();
        CheckModel check(m_db);

        QCOMPARE(names(check), (QStringList{QStringLiteral("Guláš"), QStringLiteral("Kozel")}));
        QCOMPARE(counter(check, 0), 4);
        QCOMPARE(counter(check, 1), 1);
        QCOMPARE(check.rowCount(), 2);
    }

    void editingMenuItemDoesNotChangeTheCheck()
    {
        CheckModel check(m_db);
        check.addMenuItem(m_kozel);
        QVERIFY(m_menu->updateItem(m_kozel, ItemCategory::Beer, QStringLiteral("Kozel 11"), 99, 500, 4.0));
        QCOMPARE(names(check), QStringList{QStringLiteral("Kozel")});
        QCOMPARE(check.data(check.index(0, 0), CheckModel::PriceRole).toDouble(), 40.0);
        // an item added after the edit has the new values
        check.addMenuItem(m_kozel);
        QCOMPARE(names(check).last(), QStringLiteral("Kozel 11"));
    }

    void deletingMenuItemKeepsTheRow()
    {
        CheckModel check(m_db);
        QObject::connect(m_menu, &MenuItemModel::itemRemoved, &check, &CheckModel::forgetMenuItem);
        check.addMenuItem(m_kozel);
        check.addMenuItem(m_cola);
        QSignalSpy changed(&check, &QAbstractItemModel::dataChanged);

        QVERIFY(m_menu->removeItem(m_kozel));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(names(check), (QStringList{QStringLiteral("Kozel"), QStringLiteral("Cola")}));
        QCOMPARE(check.data(check.index(0, 0), CheckModel::MenuItemIdRole).toLongLong(), -1);
        QCOMPARE(check.data(check.index(1, 0), CheckModel::MenuItemIdRole).toLongLong(), m_cola);
        QVERIFY(check.increment(0)); // the row still works
        QCOMPARE(counter(check, 0), 2);
    }

    // ---- the history of additions of every entry and the beer check as a list of entries (milestone 35g) ----

    void everyEntryHasAHistoryOfAdditions()
    {
        CheckModel check(m_db);
        QVERIFY(check.addMenuItem(m_kozel));
        const qint64 id = check.data(check.index(0, 0), CheckModel::IdRole).toLongLong();
        QCOMPARE(m_db->entryRecordTimes(id).size(), 1); // created with counter 1

        QVERIFY(check.increment(0));
        QVERIFY(check.increment(0));
        QCOMPARE(counter(check, 0), 3);
        const QList<qint64> times = m_db->entryRecordTimes(id);
        QCOMPARE(times.size(), 3);
        QVERIFY(times.at(0) <= times.at(1) && times.at(1) <= times.at(2));

        QVERIFY(check.decrement(0)); // takes the last record back
        QCOMPARE(m_db->entryRecordTimes(id), times.first(2));
        QVERIFY(check.decrement(0));
        QVERIFY(check.decrement(0));
        QCOMPARE(counter(check, 0), 0);
        QVERIFY(m_db->entryRecordTimes(id).isEmpty());

        QVERIFY(check.increment(0));
        QCOMPARE(m_db->entryRecordTimes(id).size(), 1);
        QVERIFY(check.decrement(0));
        QVERIFY(check.decrement(0)); // counter 0: the entry is removed with its records
        QCOMPARE(check.rowCount(), 0);
        QVERIFY(m_db->entryRecordTimes(id).isEmpty());
    }

    void everyEntryHasItsOwnHistory()
    {
        CheckModel check(m_db);
        QVERIFY(check.addMenuItem(m_kozel));
        QVERIFY(check.addMenuItem(m_kozel)); // the same item twice: two entries
        QVERIFY(check.increment(1));
        const qint64 first = check.data(check.index(0, 0), CheckModel::IdRole).toLongLong();
        const qint64 second = check.data(check.index(1, 0), CheckModel::IdRole).toLongLong();
        QCOMPARE(m_db->entryRecordTimes(first).size(), 1);
        QCOMPARE(m_db->entryRecordTimes(second).size(), 2);
        QVERIFY(check.remove(1));
        QVERIFY(m_db->entryRecordTimes(second).isEmpty());
        QCOMPARE(m_db->entryRecordTimes(first).size(), 1);
    }

    void anEntryWithoutRecordsStillCounts()
    {
        // An entry of an earlier version has a counter and no records
        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(m_kozel));
        entry.count = 2;
        const qint64 id = m_db->insertCheckEntry(m_db->currentCheck()->id, entry);
        QVERIFY(id > 0);
        CheckModel check(m_db);
        QVERIFY(check.decrement(0));
        QCOMPARE(counter(check, 0), 1);
        QVERIFY(m_db->entryRecordTimes(id).isEmpty());
        QVERIFY(check.increment(0));
        QCOMPARE(counter(check, 0), 2);
        QCOMPARE(m_db->entryRecordTimes(id).size(), 1);
    }

    void aBeerCheckKeepsItsRulesInTheModel()
    {
        std::optional<Session> session = m_db->currentSession();
        QVERIFY(session->start(CheckType::Beer, QDateTime::currentDateTime()));
        QVERIFY(m_db->updateSession(*session));
        Check beerCheck = *m_db->currentCheck();
        beerCheck.type = CheckType::Beer;
        QVERIFY(TestHelpers::storeBeerCheck(*m_db, beerCheck, *TestHelpers::item(m_kozel), 0));

        CheckModel check(m_db);
        QCOMPARE(names(check), (QStringList{QStringLiteral("Kozel")})); // the primary entry is a row like the others
        const auto refused = [] {
            QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^Database: .*")));
        };
        refused();
        QVERIFY(!check.addMenuItem(m_kozel)); // one entry per item
        refused();
        QVERIFY(!check.addMenuItem(m_gulas)); // no food
        QVERIFY(check.addMenuItem(m_cola));
        QCOMPARE(names(check), (QStringList{QStringLiteral("Kozel"), QStringLiteral("Cola")}));
        QCOMPARE(m_db->currentCheck()->primaryEntryId, check.data(check.index(0, 0), CheckModel::IdRole).toLongLong());

        QVERIFY(check.remove(0)); // the primary entry: the first of the rest takes over
        QCOMPARE(m_db->currentCheck()->primaryEntryId, check.data(check.index(0, 0), CheckModel::IdRole).toLongLong());
        QCOMPARE(TestHelpers::primaryEntry(*m_db, m_db->currentCheck())->item.name, QStringLiteral("Cola"));
        refused();
        QVERIFY(!check.remove(0)); // the last entry cannot be removed
        QCOMPARE(check.rowCount(), 1);
        QVERIFY(check.decrement(0)); // "-" at 1 gives 0
        QCOMPARE(counter(check, 0), 0);
        refused();
        QVERIFY(!check.decrement(0)); // "-" at 0 would remove the last entry: refused
        QCOMPARE(check.rowCount(), 1);
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
    Database *m_db = nullptr;
    TestHelpers::RepositoriesScope *m_repos = nullptr;
    MenuItemModel *m_menu = nullptr;
    qint64 m_kozel = -1;
    qint64 m_cola = -1;
    qint64 m_gulas = -1;
};

QTEST_GUILESS_MAIN(TstCheckModel)
#include "tst_checkmodel.moc"

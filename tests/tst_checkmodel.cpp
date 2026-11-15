// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkmodel.h"
#include "database.h"
#include "menuitemmodel.h"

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
        m_db = new Database(m_path);
        QVERIFY(m_db->open());
        m_menu = new MenuItemModel(m_db);
        m_kozel = m_menu->addItem(ItemCategory::Beer, QStringLiteral("Kozel"), 40, 500, 4.0);
        m_cola = m_menu->addItem(ItemCategory::Drink, QStringLiteral("Cola"), 30, 330, 0);
        m_gulas = m_menu->addItem(ItemCategory::Food, QStringLiteral("Guláš"), 150, QVariant(), QVariant());
        QVERIFY(m_kozel > 0 && m_cola > 0 && m_gulas > 0);
    }
    void cleanup()
    {
        delete m_menu;
        delete m_db;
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

    void newEntryStartsWithCounterZero()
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
        QCOMPARE(check.data(index, CheckModel::CountRole).toInt(), 0);
        QCOMPARE(m_db->checkEntries(m_db->currentCheck()->id).first().count, 0);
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
        QCOMPARE(counter(check, 0), 1);
        QCOMPARE(counter(check, 2), 0);
    }

    void incrementAndDecrement()
    {
        CheckModel check(m_db);
        check.addMenuItem(m_kozel);
        QSignalSpy changed(&check, &QAbstractItemModel::dataChanged);

        QVERIFY(check.increment(0));
        QVERIFY(check.increment(0));
        QVERIFY(check.increment(0));
        QCOMPARE(counter(check, 0), 3);
        QCOMPARE(changed.count(), 3);
        QCOMPARE(changed.first().at(2).value<QList<int>>(), QList<int>{CheckModel::CountRole});

        QVERIFY(check.decrement(0));
        QCOMPARE(counter(check, 0), 2);
        QCOMPARE(check.rowCount(), 1); // above 0 the entry stays
        QCOMPARE(m_db->checkEntries(m_db->currentCheck()->id).first().count, 2);
    }

    void decrementAtZeroRemovesTheEntry()
    {
        CheckModel check(m_db);
        check.addMenuItem(m_kozel);
        check.addMenuItem(m_cola);
        QVERIFY(check.increment(0));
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

    void clearRemovesAllRowsButNotTheConfiguredItems()
    {
        CheckModel check(m_db);
        check.addMenuItem(m_kozel);
        check.addMenuItem(m_cola);
        QSignalSpy removed(&check, &QAbstractItemModel::rowsRemoved);

        QVERIFY(check.clear());
        QCOMPARE(removed.count(), 1);
        QCOMPARE(check.rowCount(), 0);
        QVERIFY(m_db->checkEntries(m_db->currentCheck()->id).isEmpty());
        QCOMPARE(m_menu->rowCount(), 3);
        QVERIFY(check.clear()); // clearing an empty check is fine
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
            check.decrement(2); // 1 -> 0
            check.decrement(0); // 0 -> removed
        }
        // a completely new database connection and models, as after an application restart
        delete m_menu;
        delete m_db;
        m_db = new Database(m_path);
        QVERIFY(m_db->open());
        m_menu = new MenuItemModel(m_db);
        CheckModel check(m_db);

        QCOMPARE(names(check), (QStringList{QStringLiteral("Guláš"), QStringLiteral("Kozel")}));
        QCOMPARE(counter(check, 0), 3);
        QCOMPARE(counter(check, 1), 0);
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
        QCOMPARE(counter(check, 0), 1);
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
    Database *m_db = nullptr;
    MenuItemModel *m_menu = nullptr;
    qint64 m_kozel = -1;
    qint64 m_cola = -1;
    qint64 m_gulas = -1;
};

QTEST_GUILESS_MAIN(TstCheckModel)
#include "tst_checkmodel.moc"

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkmodel.h"
#include "database.h"
#include "testhelpers.h"
#include "sessioncontroller.h"
#include "standardentrymodel.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

namespace {

qint64 insertItem(Database &db, ItemCategory::Value category, const QString &name)
{
    Item item = Item::forNewItem(category);
    item.name = name;
    return TestHelpers::addItem(item);
}

QStringList names(const StandardEntryModel &model)
{
    QStringList result;
    for (int row = 0; row < model.rowCount(); ++row)
        result << model.data(model.index(row, 0), CheckModel::NameRole).toString();
    return result;
}

int counter(const StandardEntryModel &model, int row)
{
    return model.data(model.index(row, 0), CheckModel::CountRole).toInt();
}

} // namespace

// The list of the standard entries under the primary entry of a beer check (SPEC.MD 3.14, milestone 35l)
class TstStandardEntryModel : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_path = m_dir.filePath(QStringLiteral("test.db"));
    }
    void cleanup() { QFile::remove(m_path); }

    void theListHoldsTheEntriesExceptThePrimaryOne()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model;
        SessionController controller(&model);
        StandardEntryModel *list = controller.standardEntries();
        QVERIFY(list);
        QCOMPARE(list->rowCount(), 0);

        const qint64 kozel = insertItem(db, ItemCategory::Beer, QStringLiteral("Kozel"));
        const qint64 wine = insertItem(db, ItemCategory::Wine, QStringLiteral("Red wine"));
        const qint64 rum = insertItem(db, ItemCategory::Drink, QStringLiteral("Rum"));
        QVERIFY(controller.startBeerCheck(kozel));
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(list->rowCount(), 0); // the primary entry is the only entry

        QSignalSpy countChanged(list, &StandardEntryModel::countChanged);
        QVERIFY(model.addMenuItem(wine));
        QVERIFY(model.addMenuItem(rum));
        QCOMPARE(model.rowCount(), 3);
        QCOMPARE(names(*list), (QStringList{QStringLiteral("Red wine"), QStringLiteral("Rum")}));
        QCOMPARE(list->property("count").toInt(), 2);
        QVERIFY(countChanged.count() >= 1);
        QCOMPARE(list->primaryEntryId(), controller.primaryEntryId());
    }

    void theListHasTheCommonRolesOfAnEntry()
    {
        // The roles EntryDisplay reads (milestone 35u1, Q60), by their names
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model;
        SessionController controller(&model);
        StandardEntryModel *list = controller.standardEntries();
        QVERIFY(controller.startBeerCheck(insertItem(db, ItemCategory::Beer, QStringLiteral("Kozel"))));
        QVERIFY(model.addMenuItem(insertItem(db, ItemCategory::Wine, QStringLiteral("Red wine"))));

        const QByteArrayList names = list->roleNames().values();
        for (const char *name : {"entryId", "category", "name", "volumeMl", "alcohol", "count", "primary"})
            QVERIFY2(names.contains(name), name);
        QCOMPARE(list->rowCount(), 1);
        const QModelIndex row = list->index(0, 0);
        QCOMPARE(list->data(row, CheckModel::IdRole).toLongLong(), model.data(model.index(1), CheckModel::IdRole).toLongLong());
        QCOMPARE(list->data(row, CheckModel::PrimaryRole).toBool(), false); // the primary entry is not on the list
        QCOMPARE(model.data(model.index(0), CheckModel::PrimaryRole).toBool(), true);
    }

    void thePlusAndMinusCountTheStandardEntries()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model;
        SessionController controller(&model);
        StandardEntryModel *list = controller.standardEntries();
        QVERIFY(controller.startBeerCheck(insertItem(db, ItemCategory::Beer, QStringLiteral("Kozel"))));
        QVERIFY(model.addMenuItem(insertItem(db, ItemCategory::Wine, QStringLiteral("Red wine"))));
        QVERIFY(model.addMenuItem(insertItem(db, ItemCategory::Drink, QStringLiteral("Rum"))));
        const int beers = controller.beerCount();
        const qint64 check = controller.checkId();

        // The rows of the list are not the rows of the check: the second row of the list is the third entry
        QVERIFY(list->increment(1));
        QCOMPARE(counter(*list, 1), 2);
        QCOMPARE(model.data(model.index(2, 0), CheckModel::CountRole).toInt(), 2);
        QCOMPARE(counter(*list, 0), 1);
        QCOMPARE(controller.beerCount(), beers); // the primary counter is not touched
        QCOMPARE(TestHelpers::checkEntries(check).at(2).count, 2);
        QCOMPARE(TestHelpers::entryRecordTimes(TestHelpers::checkEntries(check).at(2).id).size(), 2); // every "+" is a record (3.14)

        QVERIFY(list->decrement(1));
        QVERIFY(list->decrement(1));
        QCOMPARE(counter(*list, 1), 0);
        QCOMPARE(TestHelpers::entryRecordTimes(TestHelpers::checkEntries(check).at(2).id).size(), 0);

        // "-" stops at 0: the entry is never removed
        QSignalSpy removed(list, &QAbstractItemModel::rowsRemoved);
        QVERIFY(!list->decrement(1));
        QCOMPARE(counter(*list, 1), 0);
        QCOMPARE(list->rowCount(), 2);
        QCOMPARE(model.rowCount(), 3);
        QCOMPARE(removed.count(), 0);

        // wrong rows
        QVERIFY(!list->increment(2));
        QVERIFY(!list->increment(-1));
        QVERIFY(!list->decrement(5));
    }

    void theTotalAndTheAlcoholFollowTheStandardEntries()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model;
        SessionController controller(&model);
        StandardEntryModel *list = controller.standardEntries();
        Item wine = Item::forNewItem(ItemCategory::Wine);
        wine.name = QStringLiteral("Red wine");
        wine.price = 50;
        QVERIFY(controller.startBeerCheck(insertItem(db, ItemCategory::Beer, QStringLiteral("Kozel"))));
        QVERIFY(model.addMenuItem(TestHelpers::addItem(wine)));
        QCOMPARE(controller.beerTotal(), 50.0);
        const double promile = controller.alcoholPromile();
        QVERIFY(promile > 0); // a standard entry counts in full at once

        QVERIFY(list->increment(0));
        QCOMPARE(controller.beerTotal(), 100.0);
        QVERIFY(controller.alcoholPromile() > promile);
        QVERIFY(list->decrement(0));
        QCOMPARE(controller.beerTotal(), 50.0);
    }

    void aNewPrimaryEntryLeavesTheListAndTheOldOneJoinsIt()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model;
        SessionController controller(&model);
        StandardEntryModel *list = controller.standardEntries();
        const qint64 kozel = insertItem(db, ItemCategory::Beer, QStringLiteral("Kozel"));
        const qint64 wine = insertItem(db, ItemCategory::Wine, QStringLiteral("Red wine"));
        QVERIFY(controller.startBeerCheck(kozel));
        QVERIFY(model.addMenuItem(wine));
        QCOMPARE(names(*list), QStringList{QStringLiteral("Red wine")});

        // The wine becomes the primary entry (the check editing dialog): the beer is a standard entry now
        const QList<Entry> entries = TestHelpers::checkEntries(controller.checkId());
        CheckEdit edit;
        edit.primaryEntryId = entries.at(1).id;
        QVERIFY(controller.applyCheckEdit(edit));
        QCOMPARE(controller.primaryEntryId(), entries.at(1).id);
        QCOMPARE(names(*list), QStringList{QStringLiteral("Kozel")});
    }

    void theListIsEmptyForAStandardCheckAndAfterTheSessionEnds()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model;
        SessionController controller(&model);
        StandardEntryModel *list = controller.standardEntries();
        const qint64 kozel = insertItem(db, ItemCategory::Beer, QStringLiteral("Kozel"));
        QVERIFY(controller.startBeerCheck(kozel));
        QVERIFY(model.addMenuItem(insertItem(db, ItemCategory::Wine, QStringLiteral("Red wine"))));
        QCOMPARE(list->rowCount(), 1);
        QVERIFY(controller.newSession());
        QCOMPARE(list->rowCount(), 0); // the fresh session has an empty check
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstStandardEntryModel)
#include "tst_standardentrymodel.moc"

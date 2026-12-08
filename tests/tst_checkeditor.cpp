// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "alcoholcalculationservice.h"
#include "beerhistorymodel.h"
#include "checkeditor.h"
#include "checkmodel.h"
#include "database.h"
#include "testhelpers.h"
#include "menucategorymodel.h"
#include "menuitemmodel.h"
#include "notifier.h"
#include "sessioncontroller.h"

#include <QDateTime>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

// The draft of the check editing dialog and its application to the beer check (SPEC.MD 3.14, milestone 35i)

namespace {

Item item(const QString &name, ItemCategory::Value category = ItemCategory::Beer, double price = 0)
{
    Item data = Item::defaults();
    data.category = category;
    data.name = name;
    if (category == ItemCategory::Wine) {
        data.volumeMl = 100;
        data.alcohol = 12.0;
    }
    if (category == ItemCategory::Food) {
        data.volumeMl.reset();
        data.alcohol.reset();
    }
    if (price > 0)
        data.price = price;
    return data;
}

} // namespace

class TstCheckEditor : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_path = m_dir.filePath(QStringLiteral("test.db"));
        Notifier::cancel();
    }
    void cleanup() { QFile::remove(m_path); }

    void theRolesAreTheCommonRolesOfAnEntry()
    {
        // The roles EntryDisplay reads (milestone 35u1, Q60), by their names
        Fixture f(Database::memoryPath());
        QVERIFY(f.editor.begin());
        const QHash<int, QByteArray> roles = f.editor.roleNames();
        const QByteArrayList names = roles.values();
        for (const char *name : {"entryId", "category", "name", "volumeMl", "alcohol", "count", "primary"})
            QVERIFY2(names.contains(name), name);
        QCOMPARE(roles.value(CheckEditor::IdRole), QByteArray("entryId"));
        QCOMPARE(f.editor.data(f.editor.index(0), CheckEditor::IdRole).toLongLong(), f.kozelEntry);
        // An entry added in the draft has no id yet
        QVERIFY(f.editor.addItem(f.pilsner));
        QCOMPARE(f.editor.data(f.editor.index(1), CheckEditor::IdRole).toLongLong(), qint64(-1));
    }

    void beginCopiesTheBeerCheck()
    {
        Fixture f(Database::memoryPath());
        QVERIFY(f.editor.begin());
        QCOMPARE(f.editor.rowCount(), 1);
        QCOMPARE(f.editor.data(f.editor.index(0), CheckEditor::NameRole).toString(), QStringLiteral("Kozel"));
        QCOMPARE(f.editor.data(f.editor.index(0), CheckEditor::CountRole).toInt(), 3);
        QVERIFY(f.editor.data(f.editor.index(0), CheckEditor::PrimaryRole).toBool());
        QCOMPARE(f.editor.averageText(), QStringLiteral("10")); // the current average (3 records 10 minutes apart), in whole minutes
        QVERIFY(f.editor.averageValid());
        QVERIFY(!f.editor.hasChanges());
        QCOMPARE(f.editor.itemIds(), QList<int>({static_cast<int>(f.kozel)}));
    }

    void thereIsNoDraftWithoutABeerCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model;
        SessionController controller(&model);
        CheckEditor editor(&controller);
        QVERIFY(!editor.begin()); // the new session
        QVERIFY(controller.startStandardCheck());
        QVERIFY(!editor.begin());
    }

    void theDraftChangesNothingBeforeApply()
    {
        Fixture f(Database::memoryPath());
        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.addItem(f.pilsner));
        QVERIFY(f.editor.setPrimary(1));
        f.editor.setAverageText(QStringLiteral("12"));
        QVERIFY(f.editor.hasChanges());

        QCOMPARE(TestHelpers::checkEntries(f.controller.checkId()).size(), 1);
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, f.kozelEntry);
        QCOMPARE(TestHelpers::currentCheck()->avgBeerMinutes, 30.0);
        QVERIFY(!TestHelpers::currentCheck()->avgEditedAt);
        QCOMPARE(f.controller.beerName(), QStringLiteral("Kozel"));

        // Beginning again throws the draft away
        QVERIFY(f.editor.begin());
        QCOMPARE(f.editor.rowCount(), 1);
        QCOMPARE(f.editor.averageText(), QStringLiteral("10"));
        QVERIFY(!f.editor.hasChanges());
    }

    void theRulesOfTheBeerCheckHoldInTheDraft()
    {
        Fixture f(Database::memoryPath());
        QVERIFY(f.editor.begin());

        // One entry per item, no food, no unknown item
        QVERIFY(!f.editor.addItem(f.kozel));
        QVERIFY(!f.editor.addItem(f.goulash));
        QVERIFY(!f.editor.addItem(9999));
        QCOMPARE(f.editor.rowCount(), 1);

        // A new entry has counter 1 and is not the primary one
        QVERIFY(f.editor.addItem(f.pilsner));
        QVERIFY(f.editor.addItem(f.wine));
        QCOMPARE(f.editor.rowCount(), 3);
        QCOMPARE(f.editor.data(f.editor.index(1), CheckEditor::CountRole).toInt(), 1);
        QVERIFY(!f.editor.data(f.editor.index(1), CheckEditor::PrimaryRole).toBool());
        QVERIFY(!f.editor.addItem(f.pilsner));
        QCOMPARE(f.editor.itemIds().size(), 3);

        // Removing an entry before the primary one keeps the primary entry; removing the primary one chooses the first
        QVERIFY(f.editor.setPrimary(2));
        QVERIFY(f.editor.remove(0));
        QVERIFY(f.editor.data(f.editor.index(1), CheckEditor::PrimaryRole).toBool());
        QCOMPARE(f.editor.data(f.editor.index(1), CheckEditor::NameRole).toString(), QStringLiteral("Red wine"));
        QVERIFY(f.editor.remove(1));
        QVERIFY(f.editor.data(f.editor.index(0), CheckEditor::PrimaryRole).toBool());
        QCOMPARE(f.editor.data(f.editor.index(0), CheckEditor::NameRole).toString(), QStringLiteral("Pilsner"));

        // The last entry stays
        QVERIFY(!f.editor.remove(0));
        QCOMPARE(f.editor.rowCount(), 1);
        QVERIFY(!f.editor.remove(5));
        QVERIFY(!f.editor.setPrimary(3));
    }

    void anInvalidAverageBlocksApply()
    {
        Fixture f(Database::memoryPath());
        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.addItem(f.pilsner));
        for (const QString &text : {QString(), QStringLiteral("0"), QStringLiteral("1001"), QStringLiteral("abc"),
                                    QStringLiteral("12.5"), QStringLiteral("-3")}) {
            f.editor.setAverageText(text);
            QVERIFY2(!f.editor.averageValid(), qPrintable(text));
            QVERIFY(!f.editor.apply());
        }
        QCOMPARE(TestHelpers::checkEntries(f.controller.checkId()).size(), 1);

        // The limits and both decimal separators are accepted
        for (const QString &text : {QStringLiteral("1"), QStringLiteral("1000"), QStringLiteral("45"), QStringLiteral("45,0"),
                                    QStringLiteral("45.0")}) {
            f.editor.setAverageText(text);
            QVERIFY2(f.editor.averageValid(), qPrintable(text));
        }
    }

    void changingThePrimaryEntryMovesTheGlassTheHistoryAndTheCounter()
    {
        Fixture f(m_path);
        // The wine has its own records, older than the beers
        const qint64 wine = f.addEntry(f.wine, 2, {f.now - 50 * minute, f.now - 40 * minute});
        QVERIFY(f.controller.beerHistory()->count() == 3);

        QVERIFY(f.editor.begin());
        QCOMPARE(f.editor.rowCount(), 2);
        QVERIFY(f.editor.setPrimary(1));
        QVERIFY(f.editor.hasChanges());
        QCOMPARE(f.editor.changeSummary(), QStringList({QStringLiteral("New primary entry: Red wine")}));
        QSignalSpy changed(&f.controller, &SessionController::changed);
        QVERIFY(f.editor.apply());
        QVERIFY(changed.count() >= 1);
        QVERIFY(!f.editor.hasChanges()); // the draft starts again from the result

        // The old primary entry is a standard entry now, with its counter and records; the check shows the wine
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, wine);
        QCOMPARE(f.controller.beerName(), QStringLiteral("Red wine"));
        QCOMPARE(f.controller.beerCount(), 2);
        QCOMPARE(f.controller.beerHistory()->count(), 2);
        QCOMPARE(f.controller.lastBeerAt(), f.now - 40 * minute);
        QCOMPARE(TestHelpers::entryRecordTimes(f.kozelEntry).size(), 3);
        QCOMPARE(TestHelpers::checkEntries(f.controller.checkId()).size(), 2);

        // A restart reads the same
        Database again(m_path);
        QVERIFY(again.open());
        CheckModel model;
        SessionController restarted(&model);
        QCOMPARE(restarted.beerName(), QStringLiteral("Red wine"));
        QCOMPARE(restarted.beerHistory()->count(), 2);
    }

    void choosingThePrimaryEntryBackIsNoChange()
    {
        Fixture f(Database::memoryPath());
        f.addEntry(f.wine, 1, {});
        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.setPrimary(1));
        QVERIFY(f.editor.hasChanges());
        QVERIFY(f.editor.setPrimary(0));
        QVERIFY(!f.editor.hasChanges());
        QVERIFY(f.editor.changeSummary().isEmpty());
        QVERIFY(f.editor.apply()); // nothing to do
    }

    void anAddedEntryHasCounterOneAndItsFirstRecordAtTheApply()
    {
        Fixture f(Database::memoryPath());
        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.addItem(f.pilsner));
        QCOMPARE(f.editor.changeSummary(), QStringList({QStringLiteral("Add: Pilsner")}));
        const qint64 before = QDateTime::currentMSecsSinceEpoch();
        QVERIFY(f.editor.apply());
        const qint64 after = QDateTime::currentMSecsSinceEpoch();

        const QList<Entry> entries = TestHelpers::checkEntries(f.controller.checkId());
        QCOMPARE(entries.size(), 2);
        QCOMPARE(entries.at(1).item.name, QStringLiteral("Pilsner"));
        QCOMPARE(entries.at(1).count, 1);
        const QList<qint64> records = TestHelpers::entryRecordTimes(entries.at(1).id);
        QCOMPARE(records.size(), 1);
        QVERIFY(records.first() >= before && records.first() <= after);
        // The primary entry is the old one; the model of the check shows both
        QCOMPARE(f.controller.beerName(), QStringLiteral("Kozel"));
        QCOMPARE(f.model.rowCount(), 2);
    }

    void anAddedEntryCanBecomeThePrimaryEntry()
    {
        Fixture f(Database::memoryPath());
        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.addItem(f.wine));
        QVERIFY(f.editor.setPrimary(1));
        QCOMPARE(f.editor.changeSummary(),
                 QStringList({QStringLiteral("Add: Red wine"), QStringLiteral("New primary entry: Red wine")}));
        QVERIFY(f.editor.apply());

        QCOMPARE(f.controller.beerName(), QStringLiteral("Red wine"));
        QCOMPARE(f.controller.beerCount(), 1);
        QCOMPARE(f.controller.beerHistory()->count(), 1); // its first record
        QCOMPARE(f.controller.beerVolumeMl().toInt(), 100);
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, TestHelpers::checkEntries(f.controller.checkId()).at(1).id);
    }

    void removingEntriesRemovesTheirRecordsAndChoosesTheFirstPrimary()
    {
        Fixture f(Database::memoryPath());
        const qint64 wine = f.addEntry(f.wine, 2, {f.now - 20 * minute, f.now - 10 * minute});
        const qint64 pilsner = f.addEntry(f.pilsner, 1, {f.now - 5 * minute});

        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.setPrimary(1)); // the wine
        QVERIFY(f.editor.remove(1));     // ... and it is removed: the first entry (Kozel) is primary
        QVERIFY(f.editor.data(f.editor.index(0), CheckEditor::PrimaryRole).toBool());
        QVERIFY(f.editor.remove(1));     // Pilsner
        QCOMPARE(f.editor.changeSummary(), QStringList({QStringLiteral("Remove: Red wine"), QStringLiteral("Remove: Pilsner")}));
        QVERIFY(f.editor.apply());

        const QList<Entry> entries = TestHelpers::checkEntries(f.controller.checkId());
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().id, f.kozelEntry);
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, f.kozelEntry);
        QVERIFY(TestHelpers::entryRecordTimes(wine).isEmpty());
        QVERIFY(TestHelpers::entryRecordTimes(pilsner).isEmpty());
        QCOMPARE(f.controller.beerName(), QStringLiteral("Kozel"));
    }

    void removingThePrimaryEntryInTheDraftPicksTheFirstOneAtTheApply()
    {
        Fixture f(Database::memoryPath());
        f.addEntry(f.wine, 2, {f.now - 20 * minute});
        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.setPrimary(0));
        QVERIFY(f.editor.remove(0)); // the primary entry: the wine becomes the primary one
        QCOMPARE(f.editor.changeSummary(), QStringList({QStringLiteral("Remove: Kozel"), QStringLiteral("New primary entry: Red wine")}));
        QVERIFY(f.editor.apply());
        QCOMPARE(f.controller.beerName(), QStringLiteral("Red wine"));
        QCOMPARE(TestHelpers::checkEntries(f.controller.checkId()).size(), 1);
    }

    void aRemovedItemCanBeAddedAgainAsANewEntry()
    {
        Fixture f(Database::memoryPath());
        f.addEntry(f.pilsner, 4, {f.now - 5 * minute});
        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.remove(0));            // Kozel
        QVERIFY(f.editor.addItem(f.kozel));     // the same item again: a new entry
        QVERIFY(f.editor.remove(0));            // Pilsner
        QCOMPARE(f.editor.rowCount(), 1);
        QVERIFY(f.editor.apply());

        const QList<Entry> entries = TestHelpers::checkEntries(f.controller.checkId());
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().item.name, QStringLiteral("Kozel"));
        QCOMPARE(entries.first().count, 1); // not the old counter
        QVERIFY(entries.first().id != f.kozelEntry);
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, entries.first().id);
        QCOMPARE(f.controller.beerCount(), 1);
        QCOMPARE(f.controller.beerHistory()->count(), 1);
    }

    void theAverageIsAnOverrideOfTheCheck()
    {
        Fixture f(m_path);
        // Three records 10 minutes apart: the average of the last two intervals is 10
        QVERIFY(f.controller.averageBeerMinutes() > 0);
        QCOMPARE(f.controller.averageBeerMinutes(), 10.0);

        QVERIFY(f.editor.begin());
        QCOMPARE(f.editor.averageText(), QStringLiteral("10"));
        f.editor.setAverageText(QStringLiteral("45"));
        QCOMPARE(f.editor.changeSummary(), QStringList({QStringLiteral("New average consumption time: 45 min")}));
        const qint64 before = QDateTime::currentMSecsSinceEpoch();
        QVERIFY(f.editor.apply());
        const qint64 after = QDateTime::currentMSecsSinceEpoch();

        // The new value is the starting value, and only the records after the edit count: none yet
        const std::optional<Check> check = TestHelpers::currentCheck();
        QCOMPARE(check->avgBeerMinutes, 45.0);
        QVERIFY(check->avgEditedAt);
        QVERIFY(*check->avgEditedAt >= before && *check->avgEditedAt <= after);
        QCOMPARE(f.controller.averageBeerMinutes(), 45.0);
        QCOMPARE(f.editor.averageText(), QStringLiteral("45"));

        // The next beer is the first one that counts: still the starting value, then (45 + d) / 2
        QVERIFY(f.controller.addBeer());
        QCOMPARE(f.controller.averageBeerMinutes(), 45.0);

        // A restart reads the same
        Database again(m_path);
        QVERIFY(again.open());
        CheckModel model;
        SessionController restarted(&model);
        QCOMPARE(restarted.averageBeerMinutes(), 45.0);
    }

    void anUntouchedAverageIsNoOverride()
    {
        Fixture f(Database::memoryPath());
        QVERIFY(f.editor.begin());
        f.editor.setAverageText(QStringLiteral("10"));
        QVERIFY(!f.editor.hasChanges()); // the same value as shown
        QVERIFY(f.editor.addItem(f.pilsner));
        QVERIFY(f.editor.apply());
        QVERIFY(!TestHelpers::currentCheck()->avgEditedAt);
        QCOMPARE(TestHelpers::currentCheck()->avgBeerMinutes, 30.0);
        QCOMPARE(f.controller.averageBeerMinutes(), 10.0); // the records still decide
    }

    void theTotalAndTheAlcoholFollowTheEntries()
    {
        Fixture f(Database::memoryPath());
        const double promileBefore = f.controller.alcoholPromile();
        const double totalBefore = f.controller.beerTotal();
        QVERIFY(totalBefore > 0);

        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.addItem(f.priced)); // 50 per piece, counter 1
        QVERIFY(f.editor.apply());
        QCOMPARE(f.controller.beerTotal(), totalBefore + 50);
        QVERIFY(f.controller.alcoholPromile() > promileBefore); // a standard entry counts in full

        // The old primary entry becomes a standard entry (fully consumed) when another one is chosen
        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.setPrimary(1));
        QVERIFY(f.editor.apply());
        QCOMPARE(f.controller.beerName(), QStringLiteral("Priced"));
        QCOMPARE(f.controller.beerTotal(), totalBefore + 50);
    }

    void theRemindersFollowThePrimaryEntry()
    {
        Fixture f(Database::memoryPath());
        // The reminders of the beers of the check: the last record of the primary entry + the average + the grace period
        const qint64 kozelLast = f.controller.lastBeerAt();
        QVERIFY(!Notifier::scheduledTimes().isEmpty());

        // A wine without records is the primary entry: nothing to remind of
        f.addEntry(f.wine, 0, {});
        QVERIFY(f.editor.begin());
        QVERIFY(f.editor.setPrimary(1));
        QVERIFY(f.editor.apply());
        QVERIFY(f.controller.beerHistory()->count() == 0);
        QVERIFY(Notifier::scheduledTimes().isEmpty());

        // Back to the beer: scheduled again from its last record
        QVERIFY(f.editor.setPrimary(0));
        QVERIFY(f.editor.apply());
        QCOMPARE(f.controller.lastBeerAt(), kozelLast);
        QVERIFY(!Notifier::scheduledTimes().isEmpty());
    }

    void theEditWorksOnABeerCheckWithCounterZero()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model;
        SessionController controller(&model);
        CheckEditor editor(&controller);
        const qint64 kozel = TestHelpers::addItem(item(QStringLiteral("Kozel")));
        const qint64 pilsner = TestHelpers::addItem(item(QStringLiteral("Pilsner")));
        QVERIFY(controller.startBeerCheck(kozel));
        QCOMPARE(controller.beerCount(), 0);

        QVERIFY(editor.begin());
        QVERIFY(editor.addItem(pilsner));
        QVERIFY(editor.setPrimary(1));
        QVERIFY(editor.apply());
        QCOMPARE(controller.beerName(), QStringLiteral("Pilsner"));
        QCOMPARE(controller.beerCount(), 1);
    }

    void applyFailsWithoutChangingAnythingWhenTheCheckEditIsInvalid()
    {
        Fixture f(Database::memoryPath());
        // An edit that breaks a rule of the beer check (a duplicate item) is refused as a whole
        CheckEdit edit;
        edit.averageMinutes = 99;
        edit.addedItems.append(TestHelpers::item(f.kozel).value());
        edit.primaryEntryId = f.kozelEntry;
        QVERIFY(!f.controller.applyCheckEdit(edit));
        QCOMPARE(TestHelpers::checkEntries(f.controller.checkId()).size(), 1);
        QCOMPARE(TestHelpers::currentCheck()->avgBeerMinutes, 30.0);
        QVERIFY(!TestHelpers::currentCheck()->avgEditedAt);

        // Removing every entry is refused as well
        CheckEdit emptied;
        emptied.removedEntryIds.append(f.kozelEntry);
        emptied.primaryEntryId = f.kozelEntry;
        QVERIFY(!f.controller.applyCheckEdit(emptied));
        QCOMPARE(TestHelpers::checkEntries(f.controller.checkId()).size(), 1);
        QCOMPARE(f.controller.beerName(), QStringLiteral("Kozel"));
    }

    void thePickerDoesNotOfferTheItemsOfTheDraft()
    {
        Fixture f(Database::memoryPath());
        MenuItemModel items;
        MenuCategoryModel beers;
        beers.setMenuItemModel(&items);
        beers.setCategory(ItemCategory::Beer);
        QCOMPARE(beers.rowCount(), 3); // Kozel, Pilsner, Priced
        QSignalSpy spy(&beers, &MenuCategoryModel::excludedItemIdsChanged);

        QVERIFY(f.editor.begin());
        beers.setExcludedItemIds(f.editor.itemIds());
        QCOMPARE(spy.count(), 1);
        QCOMPARE(beers.rowCount(), 2);
        QVERIFY(f.editor.addItem(f.pilsner));
        beers.setExcludedItemIds(f.editor.itemIds());
        QCOMPARE(beers.rowCount(), 1);
        beers.setExcludedItemIds({});
        QCOMPARE(beers.rowCount(), 3);
    }

private:
    // A database with a beer check: Kozel (counter 3, three records 10 minutes apart, the last 5 minutes ago), the average
    // 30 minutes, and the items Pilsner, Priced (a beer of the price 50), Red wine and Goulash (food) in the menu
    struct Fixture
    {
        explicit Fixture(const QString &path)
            : db(path)
            , opened(db.open())
            , repos(db)
            , model()
            , controller(&model)
            , editor(&controller)
            , now(QDateTime::currentMSecsSinceEpoch())
        {
            kozel = TestHelpers::addItem(item(QStringLiteral("Kozel"), ItemCategory::Beer, 40));
            pilsner = TestHelpers::addItem(item(QStringLiteral("Pilsner")));
            priced = TestHelpers::addItem(item(QStringLiteral("Priced"), ItemCategory::Beer, 50));
            wine = TestHelpers::addItem(item(QStringLiteral("Red wine"), ItemCategory::Wine));
            goulash = TestHelpers::addItem(item(QStringLiteral("Goulash"), ItemCategory::Food));
            QVERIFY(opened);
            QVERIFY(controller.startBeerCheck(kozel));
            kozelEntry = TestHelpers::currentCheck()->primaryEntryId;
            // Three beers: records written directly, so that the times are known
            QVERIFY(TestHelpers::setBeerCount(controller.checkId(), 3));
            for (const qint64 at : {now - 25 * minute, now - 15 * minute, now - 5 * minute})
                QVERIFY(TestHelpers::insertEntryRecord(kozelEntry, at) >= 0);
            // The controller reads the check again, as at the start of the application
            model.reload();
            controller.refreshAverage();
            reload();
        }

        // Makes the controller read the check again
        void reload()
        {
            CheckEdit nothing;
            nothing.primaryEntryId = kozelEntry;
            QVERIFY(controller.applyCheckEdit(nothing));
        }

        // Adds an entry with a counter and records directly to the database and makes the controller read it
        qint64 addEntry(qint64 itemId, int count, const QList<qint64> &records)
        {
            Entry entry;
            TestHelpers::setItem(entry, TestHelpers::item(itemId).value());
            entry.count = count;
            const qint64 id = TestHelpers::insertCheckEntry(controller.checkId(), entry);
            QTest::qVerify(id >= 0, "id >= 0", "the entry was not stored", __FILE__, __LINE__);
            for (const qint64 at : records)
                QTest::qVerify(TestHelpers::insertEntryRecord(id, at) >= 0, "record", "the record was not stored", __FILE__, __LINE__);
            reload();
            return id;
        }

        Database db;
        bool opened;
        TestHelpers::RepositoriesScope repos;
        CheckModel model;
        SessionController controller;
        CheckEditor editor;
        qint64 now;
        qint64 kozel = -1, pilsner = -1, priced = -1, wine = -1, goulash = -1, kozelEntry = -1;
    };

    static constexpr qint64 minute = 60 * 1000;

    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstCheckEditor)

#include "tst_checkeditor.moc"

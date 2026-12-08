// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beercheckrulesservice.h"
#include "database.h"
#include "repositories.h"
#include "testhelpers.h"

#include <QRegularExpression>
#include <QSignalSpy>
#include <QtTest>

#include <memory>

// The rules of the beer check (milestone 35s2, SPEC.MD 3.8): one test for each rule, on the repositories of a database.

namespace {

void expectWarning()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^BeerCheckRulesService: .*")));
}

Item itemOf(ItemCategory::Value category, const QString &name)
{
    Item item = Item::forNewItem(category);
    item.name = name;
    return item;
}

} // namespace

class TstBeerCheckRules : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_db = std::make_unique<Database>(Database::memoryPath());
        QVERIFY(m_db->open());
        m_scope = std::make_unique<TestHelpers::RepositoriesScope>(*m_db);
        m_repos = &m_scope->repositories();
        const Session session = *TestHelpers::currentSession();
        m_checkId = TestHelpers::guestCheckOf(session.id, session.guestId)->id;
    }
    void cleanup()
    {
        m_scope.reset();
        m_db.reset();
    }

    // ---- the rules on values ----

    void onlyBeerWineAndDrinkAreAccepted()
    {
        QVERIFY(BeerCheckRulesService::acceptsCategory(ItemCategory::Beer));
        QVERIFY(BeerCheckRulesService::acceptsCategory(ItemCategory::Wine));
        QVERIFY(BeerCheckRulesService::acceptsCategory(ItemCategory::Drink));
        QVERIFY(!BeerCheckRulesService::acceptsCategory(ItemCategory::Food));
    }

    void anItemCanBeAddedOnlyOnce()
    {
        Item kozel = itemOf(ItemCategory::Beer, QStringLiteral("Kozel"));
        kozel.id = 7;
        Item pilsner = itemOf(ItemCategory::Beer, QStringLiteral("Pilsner"));
        pilsner.id = 8;
        Item food = itemOf(ItemCategory::Food, QStringLiteral("Food"));
        food.id = 9;
        const QList<Entry> entries{Entry::fromItem(kozel)};

        QVERIFY(!BeerCheckRulesService::canAddItem(entries, kozel));
        QVERIFY(BeerCheckRulesService::canAddItem(entries, pilsner));
        QVERIFY(!BeerCheckRulesService::canAddItem(entries, food));
        QVERIFY(BeerCheckRulesService::containsItem(entries, 7));
        QVERIFY(!BeerCheckRulesService::containsItem(entries, 8));
        QVERIFY(!BeerCheckRulesService::containsItem(entries, -1));
    }

    void theLastEntryCannotBeRemoved()
    {
        QVERIFY(!BeerCheckRulesService::canRemoveEntry(0));
        QVERIFY(!BeerCheckRulesService::canRemoveEntry(1));
        QVERIFY(BeerCheckRulesService::canRemoveEntry(2));
    }

    void removingThePrimaryRowMakesTheFirstRowPrimary()
    {
        QCOMPARE(BeerCheckRulesService::primaryRowAfterRemoval(2, 2), 0);
        QCOMPARE(BeerCheckRulesService::primaryRowAfterRemoval(2, 0), 1); // a row before the primary one
        QCOMPARE(BeerCheckRulesService::primaryRowAfterRemoval(1, 2), 1); // a row after it
    }

    // ---- adding ----

    void aBeerCheckAcceptsOnlyBeerWineAndDrink()
    {
        const qint64 checkId = beerCheck();
        QVERIFY(add(checkId, itemOf(ItemCategory::Beer, QStringLiteral("Beer"))) > 0);
        QVERIFY(add(checkId, itemOf(ItemCategory::Wine, QStringLiteral("Wine"))) > 0);
        QVERIFY(add(checkId, itemOf(ItemCategory::Drink, QStringLiteral("Drink"))) > 0);

        QSignalSpy added(m_repos->entries().notifier(), &RepositoryNotifier::added);
        expectWarning();
        QCOMPARE(add(checkId, itemOf(ItemCategory::Food, QStringLiteral("Food"))), qint64(-1));
        QCOMPARE(m_repos->entries().ofCheck(checkId).size(), 3);
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 3);
        QCOMPARE(added.count(), 0);
    }

    void aBeerCheckHasOneEntryPerItem()
    {
        const qint64 checkId = beerCheck();
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        QVERIFY(add(checkId, *TestHelpers::item(kozel)) > 0);
        expectWarning();
        QCOMPARE(add(checkId, *TestHelpers::item(kozel)), qint64(-1));
        QCOMPARE(m_repos->entries().ofCheck(checkId).size(), 1);
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 1);
    }

    void aStandardCheckHasNoRules()
    {
        const qint64 checkId = standardCheck();
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        QVERIFY(add(checkId, *TestHelpers::item(kozel)) > 0);
        QVERIFY(add(checkId, *TestHelpers::item(kozel)) > 0);
        const qint64 food = add(checkId, itemOf(ItemCategory::Food, QStringLiteral("Food")));
        QVERIFY(food > 0);
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, qint64(-1)); // it has no primary entry
        QVERIFY(BeerCheckRulesService::removeEntry(*m_repos, food));
        for (const auto &entry : m_repos->entries().ofCheck(checkId))
            QVERIFY(BeerCheckRulesService::removeEntry(*m_repos, entry->id)); // also the last one
        QVERIFY(m_repos->entries().ofCheck(checkId).isEmpty());
    }

    void aDeletedItemDoesNotBlockTheBeerCheck()
    {
        const qint64 checkId = beerCheck();
        // Two entries made from items that were deleted have no id to compare
        QVERIFY(add(checkId, itemOf(ItemCategory::Beer, QStringLiteral("Gone 1"))) > 0);
        QVERIFY(add(checkId, itemOf(ItemCategory::Beer, QStringLiteral("Gone 2"))) > 0);
        QCOMPARE(m_repos->entries().ofCheck(checkId).size(), 2);
    }

    void theFirstEntryOfABeerCheckIsThePrimaryEntry()
    {
        const qint64 checkId = beerCheck();
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, qint64(-1));
        QSignalSpy changed(m_repos->checks().notifier(), &RepositoryNotifier::changed);

        const qint64 first = add(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);
        QCOMPARE(TestHelpers::guestCheck(checkId)->primaryEntryId, first);
        QCOMPARE(changed.count(), 1);

        const qint64 second = add(checkId, itemOf(ItemCategory::Wine, QStringLiteral("B")));
        QVERIFY(second > first);
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);
        QCOMPARE(changed.count(), 1); // the primary entry did not change
    }

    void aFailedAddLeavesNoTrace()
    {
        const qint64 checkId = beerCheck();
        Entry entry = Entry::fromItem(itemOf(ItemCategory::Beer, QStringLiteral("A")));
        entry.checkId = checkId;
        entry.itemId = 9999; // an item that does not exist: the foreign key refuses the row
        expectWarningOfDatabase();
        QCOMPARE(BeerCheckRulesService::addEntry(*m_repos, entry), qint64(-1));
        QVERIFY(m_repos->entries().ofCheck(checkId).isEmpty());
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, qint64(-1));
    }

    // ---- removing ----

    void removingThePrimaryEntryMakesTheFirstEntryPrimary()
    {
        const qint64 checkId = beerCheck();
        const qint64 first = add(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        const qint64 second = add(checkId, itemOf(ItemCategory::Wine, QStringLiteral("B")));
        const qint64 third = add(checkId, itemOf(ItemCategory::Drink, QStringLiteral("C")));
        Check copy = *m_repos->checks().get(checkId);
        copy.primaryEntryId = third;
        QVERIFY(m_repos->checks().update(copy));

        QSignalSpy checkChanged(m_repos->checks().notifier(), &RepositoryNotifier::changed);
        QVERIFY(BeerCheckRulesService::removeEntry(*m_repos, third));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);
        QCOMPARE(TestHelpers::guestCheck(checkId)->primaryEntryId, first);
        QCOMPARE(checkChanged.count(), 1);

        // Removing an entry that is not the primary one leaves the primary entry alone
        QVERIFY(BeerCheckRulesService::removeEntry(*m_repos, second));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);
        QCOMPARE(checkChanged.count(), 1);

        // and the first of the remaining entries takes over when the primary entry goes
        const qint64 fourth = add(checkId, itemOf(ItemCategory::Beer, QStringLiteral("D")));
        QVERIFY(BeerCheckRulesService::removeEntry(*m_repos, first));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, fourth);
        QCOMPARE(TestHelpers::guestCheck(checkId)->primaryEntryId, fourth);
    }

    void theLastEntryOfABeerCheckCannotBeRemoved()
    {
        const qint64 checkId = beerCheck();
        const qint64 only = add(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        QSignalSpy removed(m_repos->entries().notifier(), &RepositoryNotifier::removed);
        expectWarning();
        QVERIFY(!BeerCheckRulesService::removeEntry(*m_repos, only));
        QVERIFY(m_repos->entries().get(only));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, only);
        QCOMPARE(removed.count(), 0);
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 1);
    }

    void anEntryThatDoesNotExistIsNotRemoved()
    {
        QVERIFY(!BeerCheckRulesService::removeEntry(*m_repos, 9999));
    }

    // ---- updating ----

    void anEntryCannotTakeAnItemThatIsOnTheBeerCheckAlready()
    {
        const qint64 checkId = beerCheck();
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        const qint64 pilsner = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Pilsner")));
        const qint64 first = add(checkId, *TestHelpers::item(kozel));
        const qint64 second = add(checkId, *TestHelpers::item(pilsner));
        QVERIFY(first > 0 && second > 0);

        Entry copy = *m_repos->entries().get(second);
        copy.itemId = kozel;
        copy.item = *TestHelpers::item(kozel);
        expectWarning();
        QVERIFY(!BeerCheckRulesService::updateEntry(*m_repos, copy));
        QCOMPARE(m_repos->entries().get(second)->itemId, pilsner);
        QCOMPARE(TestHelpers::checkEntries(checkId).at(1).itemId, pilsner);

        // The reference to the item can be cut, then the same item can be added again
        Entry forgotten = *m_repos->entries().get(first);
        forgotten.itemId = -1;
        QVERIFY(BeerCheckRulesService::updateEntry(*m_repos, forgotten));
        QCOMPARE(m_repos->entries().get(first)->itemId, qint64(-1));
        QCOMPARE(m_repos->entries().get(first)->item.name, QStringLiteral("Kozel"));
        QVERIFY(add(checkId, *TestHelpers::item(kozel)) > 0);
    }

    void anEntryOfABeerCheckKeepsItsCategoryRules()
    {
        const qint64 checkId = beerCheck();
        const qint64 id = add(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        Entry copy = *m_repos->entries().get(id);
        copy.item.category = ItemCategory::Food;
        expectWarning();
        QVERIFY(!BeerCheckRulesService::updateEntry(*m_repos, copy));
        QCOMPARE(m_repos->entries().get(id)->item.category, ItemCategory::Beer);

        // The counter and the additions are not a matter of the rules
        copy = *m_repos->entries().get(id);
        copy.count = 5;
        copy.additionTimes = {1, 2};
        QVERIFY(BeerCheckRulesService::updateEntry(*m_repos, copy));
        QCOMPARE(m_repos->entries().get(id)->count, 5);
    }

    // ---- the changes of the check editing dialog as a whole ----

    void changesAddRemoveAndChoseThePrimaryEntry()
    {
        const qint64 checkId = beerCheck();
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        const qint64 pilsner = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Pilsner")));
        const qint64 first = add(checkId, *TestHelpers::item(kozel));

        BeerCheckRulesService::EntryChanges changes;
        changes.addedItems.append(*TestHelpers::item(pilsner));
        changes.primaryAddedIndex = 0;
        changes.removedEntryIds.append(first);
        changes.additionTime = 1234;
        QVERIFY(BeerCheckRulesService::applyChanges(*m_repos, checkId, changes));

        const auto entries = m_repos->entries().ofCheck(checkId);
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first()->itemId, pilsner);
        QCOMPARE(entries.first()->additionTimes, (QList<qint64>{1234}));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, entries.first()->id);
        QCOMPARE(TestHelpers::guestCheck(checkId)->primaryEntryId, entries.first()->id);
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 1);
    }

    void aRemovedItemCanBeAddedAgainInTheSameChange()
    {
        const qint64 checkId = beerCheck();
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        const qint64 first = add(checkId, *TestHelpers::item(kozel));

        BeerCheckRulesService::EntryChanges changes;
        changes.removedEntryIds.append(first);
        changes.addedItems.append(*TestHelpers::item(kozel));
        changes.primaryAddedIndex = 0;
        QVERIFY(BeerCheckRulesService::applyChanges(*m_repos, checkId, changes));
        QCOMPARE(m_repos->entries().ofCheck(checkId).size(), 1);
        QVERIFY(!m_repos->entries().contains(first));
    }

    void aChangeThatBreaksARuleChangesNothing()
    {
        const qint64 checkId = beerCheck();
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        const qint64 pilsner = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Pilsner")));
        const qint64 first = add(checkId, *TestHelpers::item(kozel));
        const qint64 second = add(checkId, *TestHelpers::item(pilsner));

        // A duplicate item
        BeerCheckRulesService::EntryChanges duplicate;
        duplicate.addedItems.append(*TestHelpers::item(kozel));
        duplicate.primaryEntryId = first;
        expectWarning();
        QVERIFY(!BeerCheckRulesService::applyChanges(*m_repos, checkId, duplicate));

        // Food
        BeerCheckRulesService::EntryChanges food;
        food.addedItems.append(itemOf(ItemCategory::Food, QStringLiteral("Food")));
        food.primaryEntryId = first;
        expectWarning();
        QVERIFY(!BeerCheckRulesService::applyChanges(*m_repos, checkId, food));

        // Every entry removed
        BeerCheckRulesService::EntryChanges emptied;
        emptied.removedEntryIds = {first, second};
        emptied.primaryEntryId = first;
        expectWarning();
        QVERIFY(!BeerCheckRulesService::applyChanges(*m_repos, checkId, emptied));

        // The primary entry is removed, not replaced
        BeerCheckRulesService::EntryChanges noPrimary;
        noPrimary.removedEntryIds = {first};
        noPrimary.primaryEntryId = first;
        expectWarning();
        QVERIFY(!BeerCheckRulesService::applyChanges(*m_repos, checkId, noPrimary));

        // An entry that is not on the check
        BeerCheckRulesService::EntryChanges foreign;
        foreign.removedEntryIds = {9999};
        foreign.primaryEntryId = first;
        expectWarning();
        QVERIFY(!BeerCheckRulesService::applyChanges(*m_repos, checkId, foreign));

        QCOMPARE(m_repos->entries().ofCheck(checkId).size(), 2);
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 2);
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);
    }

    void aStandardCheckHasNoChangesOfTheRules()
    {
        BeerCheckRulesService::EntryChanges changes;
        expectWarning();
        QVERIFY(!BeerCheckRulesService::applyChanges(*m_repos, standardCheck(), changes));
    }

    // ---- transactions ----

    void theWritesJoinTheTransactionThatIsActive()
    {
        const qint64 checkId = beerCheck();
        {
            Repositories::Transaction transaction = m_repos->transaction();
            QVERIFY(transaction.isActive());
            QVERIFY(add(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A"))) > 0);
            QVERIFY(m_repos->inTransaction()); // the service did not commit the transaction of its caller
            // the transaction ends without commit()
        }
        QVERIFY(!m_repos->inTransaction());
        QVERIFY(m_repos->entries().ofCheck(checkId).isEmpty());
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, qint64(-1));
        QVERIFY(TestHelpers::checkEntries(checkId).isEmpty());
    }

private:
    static void expectWarningOfDatabase() { QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^Database: .*"))); }

    qint64 standardCheck() { return changeType(CheckType::Standard); }
    qint64 beerCheck() { return changeType(CheckType::Beer); }
    qint64 changeType(CheckType type)
    {
        Check copy = *m_repos->checks().get(m_checkId);
        copy.type = type;
        return m_repos->checks().update(copy) ? m_checkId : -1;
    }
    // Adds an entry of the item with the counter 1 through the rules
    qint64 add(qint64 checkId, const Item &item)
    {
        Entry entry = Entry::fromItem(item, 1);
        entry.checkId = checkId;
        return BeerCheckRulesService::addEntry(*m_repos, entry);
    }

    std::unique_ptr<Database> m_db;
    std::unique_ptr<TestHelpers::RepositoriesScope> m_scope;
    Repositories *m_repos = nullptr;
    qint64 m_checkId = -1;
};

QTEST_GUILESS_MAIN(TstBeerCheckRules)
#include "tst_beercheckrules.moc"

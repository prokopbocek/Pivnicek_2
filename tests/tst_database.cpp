// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"
#include "testhelpers.h"
#include "legacyschema.h"

#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

namespace {

Item beer(const QString &name = QStringLiteral("Pilsner Urquell"))
{
    Item item = Item::defaults();
    item.name = name;
    return item;
}

Item food(const QString &name = QStringLiteral("Svíčková"))
{
    Item item;
    item.category = ItemCategory::Food;
    item.name = name;
    item.price = 189.0;
    return item;
}

// The check of the current session: every database has one
qint64 currentCheckId(const Database &db)
{
    const std::optional<Check> check = TestHelpers::currentCheck();
    return check ? check->id : -1;
}

Item wine(const QString &name = QStringLiteral("Red wine"))
{
    Item item;
    item.category = ItemCategory::Wine;
    item.name = name;
    item.volumeMl = 100;
    item.alcohol = 13;
    return item;
}

const QDateTime evening(QDate(2026, 11, 20), QTime(20, 0));
const QString connectionName = QStringLiteral("tst-database-raw");

// Starts the current session as a beer check whose primary entry is the item (with the counter); returns the id of the check
qint64 startBeerCheck(Database &db, const Item &item, int count = 0)
{
    std::optional<Session> session = TestHelpers::currentSession();
    if (!session || !session->start(CheckType::Beer, evening) || !TestHelpers::updateSession(*session))
        return -1;
    std::optional<Check> check = TestHelpers::currentCheck();
    if (!check)
        return -1;
    check->type = CheckType::Beer;
    return TestHelpers::storeBeerCheck(*check, item, count) ? check->id : -1;
}

// Starts the current session as a standard check; returns the id of the check
qint64 startStandardCheck(Database &db)
{
    std::optional<Session> session = TestHelpers::currentSession();
    if (!session || !session->start(CheckType::Standard, evening) || !TestHelpers::updateSession(*session))
        return -1;
    std::optional<Check> check = TestHelpers::currentCheck();
    if (!check)
        return -1;
    check->type = CheckType::Standard;
    return TestHelpers::updateGuestCheck(*check) ? check->id : -1;
}

// Closes the current session and creates the next one
bool closeCurrentSession(Database &db)
{
    std::optional<Session> session = TestHelpers::currentSession();
    return session && session->close(evening.addSecs(3600)) && TestHelpers::updateSession(*session) && TestHelpers::ensureCurrentSession();
}

// A write that the rules of the beer check refuse (BeerCheckRulesService)
void expectRuleWarning()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^BeerCheckRulesService: .*")));
}

void expectWarning()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^Database: .*")));
}

} // namespace

class TstDatabase : public QObject
{
    Q_OBJECT

private slots:
    void init() { QVERIFY(m_dir.isValid()); m_path = m_dir.filePath(QStringLiteral("test.db")); }
    void cleanup() { QFile::remove(m_path); }

    void createsDatabaseWithLatestSchema()
    {
        Database db(m_path);
        QVERIFY(!db.isOpen());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(db.isOpen());
        QVERIFY(QFile::exists(m_path));
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());
        QVERIFY(TestHelpers::items().isEmpty());
        QVERIFY(TestHelpers::checkEntries(currentCheckId(db)).isEmpty());
    }

    void createsMissingDirectory()
    {
        const QString nested = m_dir.filePath(QStringLiteral("a/b/test.db"));
        Database db(nested);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(QFile::exists(nested));
    }

    void dataSurvivesReopen()
    {
        qint64 itemId = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            itemId = TestHelpers::addItem(beer());
            QVERIFY(itemId > 0);
            Entry entry;
            TestHelpers::setItem(entry, *TestHelpers::item(itemId));
            entry.count = 3;
            QVERIFY(TestHelpers::insertCheckEntry(currentCheckId(db), entry) > 0);
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QCOMPARE(TestHelpers::items().size(), 1);
        QCOMPARE(TestHelpers::items().first().name, QStringLiteral("Pilsner Urquell"));
        QCOMPARE(TestHelpers::checkEntries(currentCheckId(db)).size(), 1);
        QCOMPARE(TestHelpers::checkEntries(currentCheckId(db)).first().count, 3);
        QCOMPARE(TestHelpers::checkEntries(currentCheckId(db)).first().itemId, itemId);
    }

    void rejectsDatabaseFromNewerVersion()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
        }
        const QString name = QStringLiteral("tst-newer-schema");
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QSqlQuery query(raw);
            QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = %1").arg(Database::latestSchemaVersion() + 1)));
        }
        QSqlDatabase::removeDatabase(name);

        Database db(m_path);
        expectWarning();
        QVERIFY(!db.open());
        QVERIFY(!db.isOpen());
        QVERIFY(!db.lastError().isEmpty());
    }

    void rejectsDatabaseOlderThanTheFirstRelease()
    {
        const QString name = QStringLiteral("tst-older-schema");
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QSqlQuery query(raw);
            QVERIFY(query.exec(QStringLiteral("CREATE TABLE menu_item (id INTEGER PRIMARY KEY)")));
            QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = 6")));
        }
        QSqlDatabase::removeDatabase(name);

        Database db(m_path);
        expectWarning();
        QVERIFY(!db.open());
        QVERIFY(!db.isOpen());
        QVERIFY(!db.lastError().isEmpty());
    }

    void menuItemRoundTrip()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Item item = beer();
        item.price = 54.5;
        const qint64 id = TestHelpers::addItem(item);
        QVERIFY(id > 0);

        const std::optional<Item> loaded = TestHelpers::item(id);
        QVERIFY(loaded);
        QCOMPARE(loaded->id, id);
        QCOMPARE(loaded->category, ItemCategory::Beer);
        QCOMPARE(loaded->name, QStringLiteral("Pilsner Urquell"));
        QCOMPARE(*loaded->price, 54.5);
        QCOMPARE(*loaded->volumeMl, 500);
        QCOMPARE(*loaded->alcohol, 4.7);
    }

    void emptyValuesAreStoredAsNull()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = TestHelpers::addItem(beer()); // the default item has no price
        const Item loaded = *TestHelpers::item(id);
        QVERIFY(!loaded.price);

        Item dish = food();
        dish.price.reset();
        const Item loadedFood = *TestHelpers::item(TestHelpers::addItem(dish));
        QVERIFY(!loadedFood.price);
        QVERIFY(!loadedFood.volumeMl);
        QVERIFY(!loadedFood.alcohol);
        QCOMPARE(loadedFood.name, QStringLiteral("Svíčková")); // diacritics survive
    }

    void updateAndRemoveMenuItem()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = TestHelpers::addItem(beer());
        Item item = *TestHelpers::item(id);
        item.name = QStringLiteral("Kozel");
        item.price = 45.0;
        QVERIFY(TestHelpers::updateItem(item));
        QCOMPARE(TestHelpers::item(id)->name, QStringLiteral("Kozel"));
        QCOMPARE(*TestHelpers::item(id)->price, 45.0);

        QVERIFY(TestHelpers::removeItem(id));
        QVERIFY(!TestHelpers::item(id));
        QVERIFY(TestHelpers::items().isEmpty());
    }

    void changingMissingMenuItemFails()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Item item = beer();
        item.id = 12345;
        QVERIFY(!TestHelpers::updateItem(item));
        QVERIFY(!TestHelpers::removeItem(12345));
    }

    void checkEntriesKeepInsertionOrder()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const QStringList names = {QStringLiteral("C"), QStringLiteral("A"), QStringLiteral("B")};
        for (const QString &name : names) {
            Entry entry;
            TestHelpers::setItem(entry, beer(name));
            QVERIFY(TestHelpers::insertCheckEntry(currentCheckId(db), entry) > 0);
        }
        const QList<Entry> entries = TestHelpers::checkEntries(currentCheckId(db));
        QCOMPARE(entries.size(), 3);
        for (int i = 0; i < 3; ++i)
            QCOMPARE(entries.at(i).item.name, names.at(i));
    }

    void checkEntriesAreRemovedFromTheMiddleWithoutReordering()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QList<qint64> ids;
        for (const char *name : {"A", "B", "C"}) {
            Entry entry;
            TestHelpers::setItem(entry, beer(QString::fromLatin1(name)));
            ids.append(TestHelpers::insertCheckEntry(currentCheckId(db), entry));
        }
        QVERIFY(TestHelpers::removeCheckEntry(ids.at(1)));
        Entry another;
        TestHelpers::setItem(another, beer(QStringLiteral("D")));
        QVERIFY(TestHelpers::insertCheckEntry(currentCheckId(db), another) > 0);

        const QList<Entry> entries = TestHelpers::checkEntries(currentCheckId(db));
        QCOMPARE(entries.size(), 3);
        QCOMPARE(entries.at(0).item.name, QStringLiteral("A"));
        QCOMPARE(entries.at(1).item.name, QStringLiteral("C"));
        QCOMPARE(entries.at(2).item.name, QStringLiteral("D"));
    }

    void checkEntryCounter()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Entry entry;
        TestHelpers::setItem(entry, beer());
        const qint64 id = TestHelpers::insertCheckEntry(currentCheckId(db), entry);
        QVERIFY(TestHelpers::setCheckEntryCount(id, 7));
        QCOMPARE(TestHelpers::checkEntries(currentCheckId(db)).first().count, 7);
        QVERIFY(TestHelpers::setCheckEntryCount(id, 0)); // zero is allowed, the row stays
        QCOMPARE(TestHelpers::checkEntries(currentCheckId(db)).first().count, 0);
        expectWarning();
        QVERIFY(!TestHelpers::setCheckEntryCount(id, -1));
        QCOMPARE(TestHelpers::checkEntries(currentCheckId(db)).first().count, 0);
    }

    void deletingMenuItemKeepsCheckSnapshot()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 itemId = TestHelpers::addItem(beer());
        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(itemId));
        entry.count = 2;
        QVERIFY(TestHelpers::insertCheckEntry(currentCheckId(db), entry) > 0);

        QVERIFY(TestHelpers::removeItem(itemId));
        const QList<Entry> entries = TestHelpers::checkEntries(currentCheckId(db));
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().itemId, -1);
        QCOMPARE(entries.first().item.name, QStringLiteral("Pilsner Urquell"));
        QCOMPARE(entries.first().count, 2);
    }

    void editingMenuItemChangesTheEntryOfAnOpenCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 itemId = TestHelpers::addItem(beer());
        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(itemId));
        QVERIFY(TestHelpers::insertCheckEntry(currentCheckId(db), entry) > 0);

        Item edited = *TestHelpers::item(itemId);
        edited.name = QStringLiteral("Kozel");
        QVERIFY(TestHelpers::updateItem(edited));
        QCOMPARE(TestHelpers::checkEntries(currentCheckId(db)).first().item.name, QStringLiteral("Kozel"));
        QCOMPARE(TestHelpers::checkEntries(currentCheckId(db)).first().itemId, itemId);
    }

    // ---- entries with a history of additions and the beer check as a list of entries (milestone 35g) ----

    void theRecordsOfAnEntryAreKeptInOrderAndDeletedWithIt()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Entry entry;
        TestHelpers::setItem(entry, beer());
        const qint64 entryId = TestHelpers::insertCheckEntry(currentCheckId(db), entry);
        QVERIFY(entryId > 0);
        QVERIFY(TestHelpers::entryRecordTimes(entryId).isEmpty());

        QVERIFY(TestHelpers::insertEntryRecord(entryId, 3000) > 0);
        QVERIFY(TestHelpers::insertEntryRecord(entryId, 1000) > 0); // the order is the order of adding, not of the times
        QVERIFY(TestHelpers::insertEntryRecord(entryId, 2000) > 0);
        QCOMPARE(TestHelpers::entryRecordTimes(entryId), QList<qint64>({3000, 1000, 2000}));
        QVERIFY(TestHelpers::removeLastEntryRecord(entryId));
        QCOMPARE(TestHelpers::entryRecordTimes(entryId), QList<qint64>({3000, 1000}));

        QVERIFY(TestHelpers::removeCheckEntry(entryId));
        QVERIFY(TestHelpers::entryRecordTimes(entryId).isEmpty());
        QVERIFY(TestHelpers::removeLastEntryRecord(entryId)); // nothing to take back is not an error
    }

    void theRecordsOfASessionAreDeletedWithIt()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 checkId = startBeerCheck(db, beer(), 1);
        QVERIFY(checkId > 0);
        const qint64 primary = TestHelpers::currentCheck()->primaryEntryId;
        QVERIFY(primary > 0);
        QVERIFY(TestHelpers::insertEntryRecord(primary, 1000) > 0);
        QVERIFY(TestHelpers::removeSession(TestHelpers::currentSession()->id));
        QVERIFY(TestHelpers::entryRecordTimes(primary).isEmpty());
        QVERIFY(TestHelpers::checkEntries(checkId).isEmpty());
    }

    void aBeerCheckHasItsBeerAsThePrimaryEntry()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 itemId = TestHelpers::addItem(beer(QStringLiteral("Kozel")));
        const qint64 checkId = startBeerCheck(db, *TestHelpers::item(itemId), 2);
        QVERIFY(checkId > 0);

        const Check check = *TestHelpers::currentCheck();
        QCOMPARE(check.type, CheckType::Beer);
        QVERIFY(check.primaryEntryId > 0);
        const QList<Entry> entries = TestHelpers::checkEntries(checkId);
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().id, check.primaryEntryId);
        QCOMPARE(entries.first().checkId, checkId);
        QCOMPARE(entries.first().itemId, itemId);
        QCOMPARE(entries.first().item.name, QStringLiteral("Kozel"));
        QCOMPARE(entries.first().count, 2);

        // Writing the check again does not add an entry or change the primary one
        Check again = check;
        again.avgBeerMinutes = 40;
        QVERIFY(TestHelpers::updateGuestCheck(again));
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 1);
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, check.primaryEntryId);
        QCOMPARE(TestHelpers::currentCheck()->avgBeerMinutes, 40.0);

        // The counter and the records are those of the primary entry
        QVERIFY(TestHelpers::setBeerCount(checkId, 6));
        QCOMPARE(TestHelpers::checkEntries(checkId).first().count, 6);
        BeerRecord record;
        record.checkId = checkId;
        record.addedAt = 1234;
        QVERIFY(TestHelpers::insertBeerRecord(record) > 0);
        QCOMPARE(TestHelpers::entryRecordTimes(check.primaryEntryId), QList<qint64>({1234}));
        QCOMPARE(TestHelpers::beerRecordTimes(checkId), QList<qint64>({1234}));
        QVERIFY(TestHelpers::removeLastBeerRecord(checkId));
        QVERIFY(TestHelpers::beerRecordTimes(checkId).isEmpty());
    }

    void aBeerCheckWithoutAPrimaryEntryHasNoRecords()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        std::optional<Session> session = TestHelpers::currentSession();
        QVERIFY(session->start(CheckType::Beer, evening));
        QVERIFY(TestHelpers::updateSession(*session));
        Check check = *TestHelpers::currentCheck();
        check.type = CheckType::Beer;
        QVERIFY(TestHelpers::updateGuestCheck(check));
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, qint64(-1));
        QVERIFY(TestHelpers::beerRecordTimes(check.id).isEmpty());
        QVERIFY(TestHelpers::removeLastBeerRecord(check.id));
        BeerRecord record;
        record.checkId = check.id;
        QVERIFY(TestHelpers::insertBeerRecord(record) < 0);
        QVERIFY(!TestHelpers::setBeerCount(check.id, 1));
    }

    void aBeerCheckAcceptsOnlyBeerWineAndDrink()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 checkId = startBeerCheck(db, beer());
        QVERIFY(checkId > 0);

        Entry entry;
        TestHelpers::setItem(entry, wine());
        QVERIFY(TestHelpers::insertCheckEntry(checkId, entry) > 0);
        entry.item.category = ItemCategory::Drink;
        entry.item.name = QStringLiteral("Cola");
        QVERIFY(TestHelpers::insertCheckEntry(checkId, entry) > 0);
        TestHelpers::setItem(entry, food());
        expectRuleWarning();
        QCOMPARE(TestHelpers::insertCheckEntry(checkId, entry), qint64(-1));
        QCOMPARE(TestHelpers::checkEntryCount(checkId), 3);

        // The standard check takes everything
        QVERIFY(closeCurrentSession(db));
        const qint64 standardId = startStandardCheck(db);
        QVERIFY(standardId > 0);
        QVERIFY(TestHelpers::insertCheckEntry(standardId, entry) > 0);
        TestHelpers::setItem(entry, wine());
        QVERIFY(TestHelpers::insertCheckEntry(standardId, entry) > 0);
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, qint64(-1)); // a standard check has no primary entry
    }

    void aBeerCheckHasOneEntryPerItem()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 kozelId = TestHelpers::addItem(beer(QStringLiteral("Kozel")));
        const qint64 wineId = TestHelpers::addItem(wine());
        const qint64 checkId = startBeerCheck(db, *TestHelpers::item(kozelId));
        QVERIFY(checkId > 0);

        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(kozelId)); // the primary item again
        expectRuleWarning();
        QCOMPARE(TestHelpers::insertCheckEntry(checkId, entry), qint64(-1));
        TestHelpers::setItem(entry, *TestHelpers::item(wineId));
        QVERIFY(TestHelpers::insertCheckEntry(checkId, entry) > 0);
        expectRuleWarning();
        QCOMPARE(TestHelpers::insertCheckEntry(checkId, entry), qint64(-1));
        QCOMPARE(TestHelpers::checkEntryCount(checkId), 2);

        // Another beer check may have the same items
        QVERIFY(closeCurrentSession(db));
        const qint64 secondId = startBeerCheck(db, *TestHelpers::item(kozelId));
        QVERIFY(secondId > 0);
        QCOMPARE(TestHelpers::checkEntryCount(secondId), 1);

        // The standard check allows duplicates (3.3)
        QVERIFY(closeCurrentSession(db));
        const qint64 standardId = startStandardCheck(db);
        QVERIFY(standardId > 0);
        QVERIFY(TestHelpers::insertCheckEntry(standardId, entry) > 0);
        QVERIFY(TestHelpers::insertCheckEntry(standardId, entry) > 0);
    }

    void theFirstEntryOfABeerCheckIsItsPrimaryEntry()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        std::optional<Session> session = TestHelpers::currentSession();
        QVERIFY(session->start(CheckType::Beer, evening));
        QVERIFY(TestHelpers::updateSession(*session));
        Check check = *TestHelpers::currentCheck();
        check.type = CheckType::Beer;
        QVERIFY(TestHelpers::updateGuestCheck(check));

        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(TestHelpers::addItem(beer(QStringLiteral("Kozel")))));
        const qint64 first = TestHelpers::insertCheckEntry(check.id, entry);
        QVERIFY(first > 0);
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, first);
        QCOMPARE(TestHelpers::checkEntries(check.id).first().item.name, QStringLiteral("Kozel"));

        TestHelpers::setItem(entry, wine());
        entry.itemId = -1;
        const qint64 second = TestHelpers::insertCheckEntry(check.id, entry);
        QVERIFY(second > 0);
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, first); // the first one stays primary
    }

    void removingThePrimaryEntryMakesTheFirstEntryPrimary()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 checkId = startBeerCheck(db, *TestHelpers::item(TestHelpers::addItem(beer(QStringLiteral("A")))));
        QVERIFY(checkId > 0);
        const qint64 a = TestHelpers::currentCheck()->primaryEntryId;
        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(TestHelpers::addItem(beer(QStringLiteral("B")))));
        const qint64 b = TestHelpers::insertCheckEntry(checkId, entry);
        TestHelpers::setItem(entry, *TestHelpers::item(TestHelpers::addItem(wine())));
        const qint64 c = TestHelpers::insertCheckEntry(checkId, entry);
        QVERIFY(b > 0 && c > 0);

        // Removing an entry that is not primary leaves the primary entry as it is
        QVERIFY(TestHelpers::removeCheckEntry(b));
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, a);

        // Removing the primary entry selects the first entry of the rest
        QVERIFY(TestHelpers::setPrimaryEntry(checkId, c));
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, c);
        QCOMPARE(TestHelpers::primaryEntry(TestHelpers::currentCheck())->item.name, QStringLiteral("Red wine")); // the check follows the primary entry
        QVERIFY(TestHelpers::removeCheckEntry(c));
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, a);
        QCOMPARE(TestHelpers::primaryEntry(TestHelpers::currentCheck())->item.name, QStringLiteral("A"));

        // ... until one entry is left: that one cannot be removed
        TestHelpers::setItem(entry, *TestHelpers::item(TestHelpers::addItem(beer(QStringLiteral("D")))));
        const qint64 d = TestHelpers::insertCheckEntry(checkId, entry);
        QVERIFY(TestHelpers::removeCheckEntry(a));
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, d);
        expectRuleWarning();
        QVERIFY(!TestHelpers::removeCheckEntry(d));
        QCOMPARE(TestHelpers::checkEntryCount(checkId), 1);
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, d);
    }

    void theOrderOfTheEntriesDecidesTheNewPrimaryEntry()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 checkId = startBeerCheck(db, *TestHelpers::item(TestHelpers::addItem(beer(QStringLiteral("A")))));
        QVERIFY(checkId > 0);
        const qint64 a = TestHelpers::currentCheck()->primaryEntryId;
        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(TestHelpers::addItem(beer(QStringLiteral("B")))));
        const qint64 b = TestHelpers::insertCheckEntry(checkId, entry);
        TestHelpers::setItem(entry, *TestHelpers::item(TestHelpers::addItem(beer(QStringLiteral("C")))));
        const qint64 c = TestHelpers::insertCheckEntry(checkId, entry);

        QVERIFY(TestHelpers::setPrimaryEntry(checkId, c));
        QVERIFY(TestHelpers::removeCheckEntry(c));
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, a); // the first entry of the check, not the next one
        QVERIFY(TestHelpers::removeCheckEntry(a));
        QCOMPARE(TestHelpers::currentCheck()->primaryEntryId, b);
    }

    void thePrimaryEntryMustBeAnEntryOfTheBeerCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 firstCheck = startBeerCheck(db, beer(QStringLiteral("A")));
        QVERIFY(firstCheck > 0);
        const qint64 other = TestHelpers::currentCheck()->primaryEntryId;
        QVERIFY(closeCurrentSession(db));
        const qint64 secondCheck = startBeerCheck(db, beer(QStringLiteral("B")));
        QVERIFY(secondCheck > 0);

        expectWarning();
        QVERIFY(!TestHelpers::setPrimaryEntry(secondCheck, other)); // an entry of another check
        expectWarning();
        QVERIFY(!TestHelpers::setPrimaryEntry(secondCheck, 99999));
        QVERIFY(TestHelpers::setPrimaryEntry(secondCheck, TestHelpers::currentCheck()->primaryEntryId)); // no change is fine

        QVERIFY(closeCurrentSession(db));
        const qint64 standardId = startStandardCheck(db);
        QVERIFY(standardId > 0);
        Entry entry;
        TestHelpers::setItem(entry, beer());
        const qint64 row = TestHelpers::insertCheckEntry(standardId, entry);
        expectWarning();
        QVERIFY(!TestHelpers::setPrimaryEntry(standardId, row)); // a standard check has no primary entry
    }

    void theLastBeerIsThePrimaryItemOfTheLastBeerCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 guestId = TestHelpers::firstGuest()->id;
        const qint64 kozel = TestHelpers::addItem(beer(QStringLiteral("Kozel")));
        const qint64 red = TestHelpers::addItem(wine());
        QVERIFY(!TestHelpers::lastBeer(guestId));
        QVERIFY(startBeerCheck(db, *TestHelpers::item(kozel)) > 0);
        QCOMPARE(TestHelpers::lastBeer(guestId)->id, kozel);
        QVERIFY(closeCurrentSession(db));
        QVERIFY(startBeerCheck(db, *TestHelpers::item(red)) > 0);
        QCOMPARE(TestHelpers::lastBeer(guestId)->id, red); // a wine is a primary item as well
        const qint64 checkId = TestHelpers::currentCheck()->id;
        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(kozel));
        const qint64 second = TestHelpers::insertCheckEntry(checkId, entry);
        QVERIFY(TestHelpers::setPrimaryEntry(checkId, second));
        QCOMPARE(TestHelpers::lastBeer(guestId)->id, kozel); // follows the primary entry
    }

    // ---- migration 8 -> 9 ----

    void migrationToVersion9MakesThePrimaryEntryOfEveryBeerCheck()
    {
        qint64 recordedCheck = -1;
        qint64 plainCheck = -1;
        qint64 standardCheck = -1;
        qint64 emptyCheck = -1;
        qint64 kozelId = -1;
        QList<qint64> times;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(Database::latestSchemaVersion() >= 9);
            Item kozelItem = beer(QStringLiteral("Kozel"));
            kozelItem.price = 39.5;
            kozelId = TestHelpers::addItem(kozelItem);

            // A closed standard check with two entries
            standardCheck = startStandardCheck(db);
            QVERIFY(standardCheck > 0);
            Entry entry;
            TestHelpers::setItem(entry, beer(QStringLiteral("Pilsner")));
            entry.count = 4;
            QVERIFY(TestHelpers::insertCheckEntry(standardCheck, entry) > 0);
            TestHelpers::setItem(entry, food());
            entry.count = 0;
            QVERIFY(TestHelpers::insertCheckEntry(standardCheck, entry) > 0);
            QVERIFY(closeCurrentSession(db));

            // A closed beer check with 3 beers and their records
            const Item kozel = *TestHelpers::item(kozelId);
            recordedCheck = startBeerCheck(db, kozel, 3);
            QVERIFY(recordedCheck > 0);
            times = {1763400000000, 1763400900000, 1763401800000};
            for (const qint64 time : times) {
                BeerRecord record;
                record.checkId = recordedCheck;
                record.addedAt = time;
                QVERIFY(TestHelpers::insertBeerRecord(record) > 0);
            }
            QVERIFY(closeCurrentSession(db));

            // A closed beer check of Phase 2: beers without records
            plainCheck = startBeerCheck(db, beer(QStringLiteral("Budvar")), 2);
            QVERIFY(plainCheck > 0);
            QVERIFY(closeCurrentSession(db));

            // The running session: a beer check that has no beer yet
            std::optional<Session> running = TestHelpers::currentSession();
            QVERIFY(running->start(CheckType::Beer, evening));
            QVERIFY(TestHelpers::updateSession(*running));
            emptyCheck = currentCheckId(db);
            Check empty = *TestHelpers::currentCheck();
            empty.type = CheckType::Beer;
            QVERIFY(TestHelpers::updateGuestCheck(empty));
        }
        // Back to the schema of version 8
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QVERIFY(downgradeBeerChecksToVersion8(raw));
            QSqlQuery query(raw);
            QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = 8")));
            // The fixture really has the old layout: the beer is in the columns of the check, not among its entries
            QVERIFY(query.exec(QStringLiteral("SELECT name, beer_count FROM guest_check WHERE id = %1").arg(recordedCheck)));
            QVERIFY(query.next());
            QCOMPARE(query.value(0).toString(), QStringLiteral("Kozel"));
            QCOMPARE(query.value(1).toInt(), 3);
            QVERIFY(query.exec(QStringLiteral("SELECT COUNT(*) FROM check_entry WHERE check_id = %1").arg(recordedCheck)));
            QVERIFY(query.next());
            QCOMPARE(query.value(0).toInt(), 0);
            query.finish();
            raw.close();
        }
        QSqlDatabase::removeDatabase(connectionName);

        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());

        // The beer check with records: one primary entry with the counter, the snapshot and the records
        const std::optional<Check> recorded = TestHelpers::guestCheck(recordedCheck);
        QVERIFY(recorded);
        QCOMPARE(recorded->type, CheckType::Beer);
        QVERIFY(recorded->primaryEntryId > 0);
        const QList<Entry> recordedEntries = TestHelpers::checkEntries(recordedCheck);
        QCOMPARE(recordedEntries.size(), 1);
        QCOMPARE(recordedEntries.first().itemId, kozelId);
        QCOMPARE(recordedEntries.first().item.name, QStringLiteral("Kozel"));
        QCOMPARE(*recordedEntries.first().item.price, 39.5);
        QCOMPARE(*recordedEntries.first().item.volumeMl, 500);
        QCOMPARE(recordedEntries.first().item.category, ItemCategory::Beer);
        const QList<Entry> entries = TestHelpers::checkEntries(recordedCheck);
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().id, recorded->primaryEntryId);
        QCOMPARE(entries.first().count, 3);
        QCOMPARE(TestHelpers::entryRecordTimes(recorded->primaryEntryId), times);
        QCOMPARE(TestHelpers::beerRecordTimes(recordedCheck), times);

        // Beers without records stay without records
        const std::optional<Check> plain = TestHelpers::guestCheck(plainCheck);
        QVERIFY(plain && plain->primaryEntryId > 0);
        QCOMPARE(TestHelpers::checkEntries(plainCheck).first().count, 2);
        QCOMPARE(TestHelpers::checkEntries(plainCheck).first().item.name, QStringLiteral("Budvar"));
        QCOMPARE(TestHelpers::checkEntryCount(plainCheck), 1);
        QVERIFY(TestHelpers::beerRecordTimes(plainCheck).isEmpty());

        // The standard check keeps its entries and has no primary entry and no records
        const std::optional<Check> standard = TestHelpers::guestCheck(standardCheck);
        QVERIFY(standard);
        QCOMPARE(standard->primaryEntryId, qint64(-1));
        const QList<Entry> rows = TestHelpers::checkEntries(standardCheck);
        QCOMPARE(rows.size(), 2);
        QCOMPARE(rows.at(0).count, 4);
        QCOMPARE(rows.at(1).item.name, QStringLiteral("Svíčková"));
        QVERIFY(TestHelpers::entryRecordTimes(rows.at(0).id).isEmpty());

        // A beer check without a beer has no entry and no primary entry
        const std::optional<Check> empty = TestHelpers::guestCheck(emptyCheck);
        QVERIFY(empty);
        QCOMPARE(empty->type, CheckType::Beer);
        QCOMPARE(empty->primaryEntryId, qint64(-1));
        QCOMPARE(TestHelpers::checkEntryCount(emptyCheck), 0);

        // The upgraded checks work with the rules: the first entry added to the empty one becomes its primary entry
        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(kozelId));
        const qint64 added = TestHelpers::insertCheckEntry(emptyCheck, entry);
        QVERIFY(added > 0);
        QCOMPARE(TestHelpers::guestCheck(emptyCheck)->primaryEntryId, added);
        QCOMPARE(TestHelpers::lastBeer(TestHelpers::firstGuest()->id)->id, kozelId);
    }

    void migrationToVersion9LeavesTheOldColumnsAndTables()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(startBeerCheck(db, beer(), 1) > 0);
        }
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QSqlQuery query(raw);
            // Nothing of version 8 is dropped: the columns of the check and the table of the old records stay
            QVERIFY(query.exec(QStringLiteral("SELECT name, beer_count, price, volume_ml, alcohol, menu_item_id, category "
                                              "FROM guest_check")));
            QVERIFY(query.exec(QStringLiteral("SELECT check_id, added_at FROM beer_record")));
            QVERIFY(query.exec(QStringLiteral("SELECT entry_id, added_at FROM entry_record")));
            query.finish();
            raw.close();
        }
        QSqlDatabase::removeDatabase(connectionName);
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstDatabase)
#include "tst_database.moc"

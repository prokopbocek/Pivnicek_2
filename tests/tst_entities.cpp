// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "databasemapping.h"
#include "database.h"
#include "testhelpers.h"

#include <QDirIterator>
#include <QTemporaryDir>
#include <QtTest>

#include <type_traits>

// The entity classes (milestone 35p, SPEC.MD 4): plain copyable value classes without database or QML code, and the mapping
// between them and the tables.

namespace {

template<typename T>
constexpr bool isPlainValue = std::is_copy_constructible_v<T> && std::is_copy_assignable_v<T> && std::is_move_constructible_v<T>
    && std::is_default_constructible_v<T>;

static_assert(isPlainValue<Options>);
static_assert(isPlainValue<Guest>);
static_assert(isPlainValue<Session>);
static_assert(isPlainValue<Check>);
static_assert(isPlainValue<Entry>);
static_assert(isPlainValue<Category>);
static_assert(isPlainValue<Item>);
static_assert(isPlainValue<Location>);
static_assert(isPlainValue<ItemValues>);

QString entitiesDir()
{
    return QFileInfo(QStringLiteral(__FILE__)).absolutePath() + QStringLiteral("/../src/Entities");
}

Item kozel()
{
    Item item = Item::defaults();
    item.name = QStringLiteral("Kozel");
    item.price = 39.5;
    return item;
}

} // namespace

class TstEntities : public QObject
{
    Q_OBJECT

private slots:
    void init() { QVERIFY(m_dir.isValid()); m_path = m_dir.filePath(QStringLiteral("test.db")); }
    void cleanup() { QFile::remove(m_path); }

    // ---- what an entity must not contain (Q55) ----

    void entityFilesIncludeNoSqlNorQmlHeaders()
    {
        const QStringList forbidden = {QStringLiteral("QSql"), QStringLiteral("QtSql"), QStringLiteral("QtQuick"),
                                       QStringLiteral("QtQml"), QStringLiteral("qqml"), QStringLiteral("QQml"),
                                       QStringLiteral("QVariant"), QStringLiteral("QJS")};
        int files = 0;
        QDirIterator it(entitiesDir(), {QStringLiteral("*.h"), QStringLiteral("*.cpp")}, QDir::Files);
        while (it.hasNext()) {
            QFile file(it.next());
            QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
            ++files;
            const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
            for (const QString &line : lines) {
                if (!line.trimmed().startsWith(QLatin1String("#include")))
                    continue;
                for (const QString &word : forbidden)
                    QVERIFY2(!line.contains(word), qPrintable(file.fileName() + QStringLiteral(": ") + line));
            }
        }
        QVERIFY(files >= 10); // the files were found
    }

    void entitiesReferToEachOtherOnlyById()
    {
        // The links are ids (a changed value would not compile)
        Entry entry;
        static_assert(std::is_same_v<decltype(entry.checkId), qint64>);
        static_assert(std::is_same_v<decltype(entry.itemId), qint64>);
        Check check;
        static_assert(std::is_same_v<decltype(check.sessionId), qint64>);
        static_assert(std::is_same_v<decltype(check.guestId), qint64>);
        static_assert(std::is_same_v<decltype(check.primaryEntryId), qint64>);
        Session session;
        static_assert(std::is_same_v<decltype(session.guestId), qint64>);
        QCOMPARE(Options().id, Options::constantId);
        QCOMPARE(Options::constantId, qint64(1));
    }

    // ---- the entities themselves ----

    void aModifiedCopyLeavesTheOriginalAlone()
    {
        const Item item = kozel();
        Item copy = item;
        copy.name = QStringLiteral("Budvar");
        copy.price.reset();
        QCOMPARE(item.name, QStringLiteral("Kozel"));
        QCOMPARE(*item.price, 39.5);

        Entry entry = Entry::fromItem(item, 3);
        Entry other = entry;
        other.additionTimes.append(5);
        other.count = 4;
        QVERIFY(entry.additionTimes.isEmpty());
        QCOMPARE(entry.count, 3);
    }

    void anEntryFromAnItemRefersToItByIdAndKeepsItsValues()
    {
        Item item = kozel();
        item.id = 7;
        const Entry entry = Entry::fromItem(item, 2);
        QCOMPARE(entry.itemId, qint64(7));
        QCOMPARE(entry.count, 2);
        QCOMPARE(entry.item.name, QStringLiteral("Kozel"));
        QCOMPARE(entry.checkId, qint64(-1));
        const Item back = entry.asItem();
        QCOMPARE(back.id, qint64(7));
        QCOMPARE(back.name, QStringLiteral("Kozel"));
        QCOMPARE(*back.price, 39.5);
    }

    void aCategoryHasTheStoredValueAsItsIdAndARank()
    {
        const QList<Category> all = Category::all();
        QCOMPARE(all.size(), 4);
        // Shown as beer, drink, wine, food; the ids are the stored values
        QCOMPARE(all.at(0).id, qint64(0));
        QCOMPARE(all.at(1).id, qint64(1));
        QCOMPARE(all.at(2).id, qint64(3));
        QCOMPARE(all.at(3).id, qint64(2));
        for (int i = 0; i < all.size(); ++i)
            QCOMPARE(all.at(i).rank, i);
        QCOMPARE(Category::of(ItemCategory::Wine).value(), ItemCategory::Wine);
        QVERIFY(Category::isValidId(3));
        QVERIFY(!Category::isValidId(4));
    }

    // ---- the mapping to the tables ----

    void anItemSurvivesTheMapping()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = TestHelpers::addItem(kozel());
        QVERIFY(id > 0);
        const Item read = *TestHelpers::item(id);
        QCOMPARE(read.id, id);
        QCOMPARE(read.name, QStringLiteral("Kozel"));
        QCOMPARE(read.category, ItemCategory::Beer);
        QCOMPARE(*read.price, 39.5);
        QCOMPARE(*read.volumeMl, 500);
        QCOMPARE(*read.alcohol, 4.7);

        Item changed = read;
        changed.price.reset();
        changed.category = ItemCategory::Wine;
        QVERIFY(TestHelpers::updateItem(changed));
        QVERIFY(!TestHelpers::item(id)->price);
        QCOMPARE(TestHelpers::item(id)->category, ItemCategory::Wine);
    }

    void anEntrySurvivesTheMappingWithItsAdditionTimes()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 itemId = TestHelpers::addItem(kozel());
        const qint64 checkId = TestHelpers::currentCheck()->id;
        Entry entry = Entry::fromItem(*TestHelpers::item(itemId), 3);
        const qint64 id = TestHelpers::insertCheckEntry(checkId, entry);
        QVERIFY(id > 0);
        QVERIFY(TestHelpers::insertEntryRecord(id, 3000) > 0);
        QVERIFY(TestHelpers::insertEntryRecord(id, 1000) > 0);
        Entry second = Entry::fromItem(*TestHelpers::item(itemId), 1);
        const qint64 secondId = TestHelpers::insertCheckEntry(checkId, second);
        QVERIFY(secondId > 0);

        const QList<Entry> entries = TestHelpers::checkEntries(checkId);
        QCOMPARE(entries.size(), 2);
        QCOMPARE(entries.at(0).id, id);
        QCOMPARE(entries.at(0).checkId, checkId);
        QCOMPARE(entries.at(0).itemId, itemId);
        QCOMPARE(entries.at(0).count, 3);
        QCOMPARE(entries.at(0).position, 1);
        QCOMPARE(entries.at(0).item.name, QStringLiteral("Kozel"));
        QCOMPARE(*entries.at(0).item.price, 39.5);
        QCOMPARE(entries.at(0).additionTimes, QList<qint64>({3000, 1000})); // in the order of the additions
        QCOMPARE(entries.at(1).position, 2);
        QVERIFY(entries.at(1).additionTimes.isEmpty()); // no record: the list is empty
    }

    void aGuestASessionAndACheckSurviveTheMapping()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);

        Guest guest = *TestHelpers::firstGuest();
        guest.name = QStringLiteral("Franta");
        guest.age = 41;
        guest.gender = Guest::Gender::Female;
        guest.weightKg = 62.5;
        guest.heightCm = 171;
        guest.beerGraceMinutes = 7;
        guest.avgBeerMinutes = 25;
        guest.avgEditedAt = 1763400000000;
        guest.sobrietyThreshold = 0.5;
        QVERIFY(TestHelpers::updateGuest(guest));
        const Guest readGuest = *TestHelpers::guest(guest.id);
        QCOMPARE(readGuest.name, QStringLiteral("Franta"));
        QCOMPARE(readGuest.age, 41);
        QCOMPARE(readGuest.gender, Guest::Gender::Female);
        QCOMPARE(readGuest.weightKg, 62.5);
        QCOMPARE(readGuest.heightCm, 171);
        QCOMPARE(readGuest.beerGraceMinutes, 7);
        QCOMPARE(readGuest.avgBeerMinutes, 25.0);
        QCOMPARE(readGuest.avgEditedAt, std::optional<qint64>(1763400000000));
        QCOMPARE(readGuest.sobrietyThreshold, 0.5);

        Session session = *TestHelpers::currentSession();
        QVERIFY(session.start(CheckType::Beer, QDateTime(QDate(2026, 11, 20), QTime(20, 0))));
        session.address = QStringLiteral("U Fleků");
        QVERIFY(TestHelpers::updateSession(session));
        const Session readSession = *TestHelpers::session(session.id);
        QCOMPARE(readSession.name, session.name);
        QCOMPARE(readSession.date, QDate(2026, 11, 20));
        QCOMPARE(readSession.address, QStringLiteral("U Fleků"));
        QCOMPARE(readSession.state, SessionState::Active);
        QCOMPARE(readSession.guestId, guest.id);
        QCOMPARE(readSession.startedAt, session.startedAt);
        QVERIFY(!readSession.closedAt.isValid());

        Check check = *TestHelpers::currentCheck();
        QCOMPARE(check.sessionId, session.id);
        QCOMPARE(check.guestId, guest.id);
        check.type = CheckType::Beer;
        check.avgBeerMinutes = 33;
        check.avgEditedAt = 1763400000000;
        QVERIFY(TestHelpers::storeBeerCheck(check, kozel(), 2));
        const Check readCheck = *TestHelpers::guestCheck(check.id);
        QCOMPARE(readCheck.type, CheckType::Beer);
        QCOMPARE(readCheck.avgBeerMinutes, 33.0);
        QCOMPARE(readCheck.avgEditedAt, std::optional<qint64>(1763400000000));
        QCOMPARE(readCheck.primaryEntryId, check.primaryEntryId);
        QVERIFY(readCheck.primaryEntryId > 0);
    }

    void aLocationSurvivesTheMapping()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = TestHelpers::addLocation(QStringLiteral("U Fleků"));
        QVERIFY(id > 0);
        Location location = TestHelpers::locations().first();
        QCOMPARE(location.id, id);
        QCOMPARE(location.name, QStringLiteral("U Fleků"));
        location.name = QStringLiteral("U Zlatého tygra");
        QVERIFY(TestHelpers::updateLocation(location));
        QCOMPARE(TestHelpers::locations().first().name, QStringLiteral("U Zlatého tygra"));
    }

    void optionsAreReadFromAndWrittenToTheSettingRows()
    {
        // A database without settings gives the defaults
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            const Options defaults = Repositories::instance().options().current();
            QCOMPARE(defaults.id, qint64(1));
            QCOMPARE(defaults.theme, QStringLiteral("system"));
            QCOMPARE(defaults.language, QStringLiteral("system"));
            QCOMPARE(defaults.alcoholMetering, QStringLiteral("continuous"));
            QVERIFY(defaults.notifications);
            QCOMPARE(defaults.lastLocationId, qint64(-1));
            QCOMPARE(defaults.lastBeerItemId, qint64(-1));
            QVERIFY(!defaults.menuSeeded);
            QVERIFY(!defaults.wineSeeded);

            Options options;
            options.theme = QStringLiteral("dark");
            options.language = QStringLiteral("cs");
            options.alcoholMetering = QStringLiteral("immediate");
            options.notifications = false;
            options.lastLocationId = 4;
            options.lastBeerItemId = 9;
            options.menuSeeded = true;
            options.wineSeeded = true;
            QVERIFY(Repositories::instance().options().update(options));
        }
        // ... and what was written survives a restart, under the keys the rest of the application reads
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const Options read = Repositories::instance().options().current();
        QCOMPARE(read.theme, QStringLiteral("dark"));
        QCOMPARE(read.language, QStringLiteral("cs"));
        QCOMPARE(read.alcoholMetering, QStringLiteral("immediate"));
        QVERIFY(!read.notifications);
        QCOMPARE(read.lastLocationId, qint64(4));
        QCOMPARE(read.lastBeerItemId, qint64(9));
        QVERIFY(read.menuSeeded);
        QVERIFY(read.wineSeeded);
        QCOMPARE(TestHelpers::setting(db, DatabaseMapping::themeKey()), std::optional<QString>(QStringLiteral("dark")));
        QCOMPARE(TestHelpers::setting(db, DatabaseMapping::lastLocationKey()), std::optional<QString>(QStringLiteral("4")));
        QCOMPARE(TestHelpers::setting(db, DatabaseMapping::notificationsKey()), std::optional<QString>(QStringLiteral("off")));

        // A flag that is cleared and an id that is cleared leave no row
        Options cleared = read;
        cleared.menuSeeded = false;
        cleared.lastBeerItemId = -1;
        QVERIFY(Repositories::instance().options().update(cleared));
        QVERIFY(!TestHelpers::setting(db, DatabaseMapping::menuSeededKey()));
        QVERIFY(!TestHelpers::setting(db, DatabaseMapping::lastBeerKey()));
        QVERIFY(TestHelpers::setting(db, DatabaseMapping::wineSeededKey()));
    }

    void unknownOrDamagedOptionRowsGiveTheDefaults()
    {
        const Options options = DatabaseMapping::optionsFromRows({
            {DatabaseMapping::lastLocationKey(), QStringLiteral("abc")},
            {DatabaseMapping::lastBeerKey(), QStringLiteral("-5")},
            {DatabaseMapping::notificationsKey(), QStringLiteral("maybe")},
        });
        QCOMPARE(options.lastLocationId, qint64(-1));
        QCOMPARE(options.lastBeerItemId, qint64(-1));
        QVERIFY(options.notifications); // only "off" switches it off
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstEntities)
#include "tst_entities.moc"

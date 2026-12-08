// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"
#include "testhelpers.h"
#include "menuitemmodel.h"
#include "menuseeder.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

namespace {

const QString connectionName = QStringLiteral("tst_menuseeder_fixture");

Item findItem(const QList<Item> &items, const QString &name)
{
    for (const Item &item : items) {
        if (item.name == name)
            return item;
    }
    return {};
}

// Turns a database seeded by this version into the one of the previous release: the wine items and the wine flag
// are deleted (the Database object must be closed)
void makeItLookPreWine(const QString &path, bool deleteOtherItems = false)
{
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        db.setDatabaseName(path);
        QVERIFY(db.open());
        QSqlQuery query(db);
        QVERIFY2(query.exec(QStringLiteral("DELETE FROM setting WHERE key = 'wine_seeded'")),
                 qPrintable(query.lastError().text()));
        QVERIFY2(query.exec(deleteOtherItems ? QStringLiteral("DELETE FROM menu_item")
                                             : QStringLiteral("DELETE FROM menu_item WHERE category = 3")),
                 qPrintable(query.lastError().text()));
        db.close();
    }
    QSqlDatabase::removeDatabase(connectionName);
}

} // namespace

class TstMenuSeeder : public QObject
{
    Q_OBJECT

private slots:
    void init() { QVERIFY(m_dir.isValid()); m_path = m_dir.filePath(QStringLiteral("test.db")); }
    void cleanup() { QFile::remove(m_path); }

    void freshDatabaseGetsTheFourteenItems()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(!TestHelpers::setting(db, MenuSeeder::seededSetting()));
        QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
        QVERIFY(TestHelpers::setting(db, MenuSeeder::seededSetting()));
        QVERIFY(TestHelpers::setting(db, MenuSeeder::wineSeededSetting()));

        const QList<Item> items = TestHelpers::items();
        QCOMPARE(items.size(), 14);
        int beers = 0, drinks = 0, wines = 0, foods = 0;
        for (const Item &item : items) {
            QVERIFY(item.isValid());
            QVERIFY(!item.price); // the price stays empty
            beers += item.category == ItemCategory::Beer;
            drinks += item.category == ItemCategory::Drink;
            wines += item.category == ItemCategory::Wine;
            foods += item.category == ItemCategory::Food;
        }
        QCOMPARE(beers, 2);
        QCOMPARE(drinks, 4);
        QCOMPARE(wines, 2);
        QCOMPARE(foods, 6);

        const Item red = findItem(items, QStringLiteral("Červené víno"));
        QCOMPARE(red.category, ItemCategory::Wine);
        QCOMPARE(red.volumeMl, std::optional<int>(100));
        QCOMPARE(red.alcohol, std::optional<double>(13.0));
        const Item white = findItem(items, QStringLiteral("Bílé víno"));
        QCOMPARE(white.category, ItemCategory::Wine);
        QCOMPARE(white.volumeMl, std::optional<int>(100));
        QCOMPARE(white.alcohol, std::optional<double>(11.0));

        const Item large = findItem(items, QStringLiteral("Pilsner Urquell Velký"));
        QCOMPARE(large.category, ItemCategory::Beer);
        QCOMPARE(large.volumeMl, std::optional<int>(500));
        QCOMPARE(large.alcohol, std::optional<double>(4.7));
        const Item small = findItem(items, QStringLiteral("Pilsner Urquell Malý"));
        QCOMPARE(small.volumeMl, std::optional<int>(300));
        const Item green = findItem(items, QStringLiteral("Zelená Malá"));
        QCOMPARE(green.category, ItemCategory::Drink);
        QCOMPARE(green.volumeMl, std::optional<int>(20));
        QCOMPARE(green.alcohol, std::optional<double>(19.0));
        const Item rum = findItem(items, QStringLiteral("Rum Velký"));
        QCOMPARE(rum.volumeMl, std::optional<int>(40));
        QCOMPARE(rum.alcohol, std::optional<double>(37.5));
        const Item goulash = findItem(items, QStringLiteral("Guláš"));
        QCOMPARE(goulash.category, ItemCategory::Food);
        QVERIFY(!goulash.volumeMl);
        QVERIFY(!goulash.alcohol);
    }

    void namesFollowTheLanguageOfTheFirstStart()
    {
        QStringList english;
        for (const Item &item : MenuSeeder::items(QStringLiteral("en")))
            english << item.name;
        QVERIFY(english.contains(QStringLiteral("Pilsner Urquell Large")));
        QVERIFY(english.contains(QStringLiteral("Goulash")));
        QVERIFY(english.contains(QStringLiteral("Red wine")));
        QVERIFY(english.contains(QStringLiteral("White wine")));
        QVERIFY(!english.contains(QStringLiteral("Červené víno")));
        QVERIFY(english.contains(QStringLiteral("Fried cheese (Smažák)")));
        QVERIFY(!english.contains(QStringLiteral("Guláš")));

        // Anything that is not Czech gets English
        QCOMPARE(MenuSeeder::items(QStringLiteral("de")).first().name, QStringLiteral("Pilsner Urquell Large"));
        QCOMPARE(MenuSeeder::items(QStringLiteral("cs")).first().name, QStringLiteral("Pilsner Urquell Velký"));
        QCOMPARE(MenuSeeder::items(QStringLiteral("cs")).size(), MenuSeeder::items(QStringLiteral("en")).size());

        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(MenuSeeder::seed(QStringLiteral("en")));
        QVERIFY(findItem(TestHelpers::items(), QStringLiteral("Goulash")).id > 0);
    }

    void secondStartDoesNotDuplicate()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
        QVERIFY(MenuSeeder::seed(QStringLiteral("en"))); // not even in another language
        QCOMPARE(TestHelpers::items().size(), 14);
    }

    void deletedItemsDoNotComeBack()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
            MenuItemModel model;
            QCOMPARE(model.rowCount(), 14);
            QVERIFY(model.removeItem(model.get(0).value(QStringLiteral("id")).toLongLong()));
            QCOMPARE(model.rowCount(), 13);
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
        QCOMPARE(TestHelpers::items().size(), 13);
    }

    // A menu that an earlier version seeded (flag set, no wine flag) gets the two wine items, once
    void upgradedMenuGetsTheWineItemsOnce()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
        }
        makeItLookPreWine(m_path); // the database of the previous release: no wine items, no wine flag
        if (QTest::currentTestFailed())
            return;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(MenuSeeder::seed(QStringLiteral("en")));
            const QList<Item> items = TestHelpers::items();
            QCOMPARE(items.size(), 14);
            QCOMPARE(findItem(items, QStringLiteral("Red wine")).category, ItemCategory::Wine);
            QCOMPARE(findItem(items, QStringLiteral("White wine")).alcohol, std::optional<double>(11.0));
            QVERIFY(TestHelpers::setting(db, MenuSeeder::wineSeededSetting()));

            // The user deletes them: they do not come back
            for (const Item &item : items) {
                if (item.category == ItemCategory::Wine)
                    QVERIFY(TestHelpers::removeItem(item.id));
            }
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(MenuSeeder::seed(QStringLiteral("en")));
        QCOMPARE(TestHelpers::items().size(), 12);
    }

    void upgradedMenuWithoutItemsGetsOnlyTheWineItems()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
        }
        makeItLookPreWine(m_path, true);
        if (QTest::currentTestFailed())
            return;
        // The user emptied the menu on purpose; the upgrade adds only the two wine items, once
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
        QCOMPARE(TestHelpers::items().size(), 2);
    }

    void deletingEveryItemKeepsTheMenuEmpty()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
            const QList<Item> items = TestHelpers::items();
            for (const Item &item : items)
                QVERIFY(TestHelpers::removeItem(item.id));
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
        QVERIFY(TestHelpers::items().isEmpty());
    }

    void seededMenuIsOrderedLargeBeforeSmallInBothLanguages()
    {
        for (const QString &language : {QStringLiteral("cs"), QStringLiteral("en")}) {
            Database db(Database::memoryPath());
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(MenuSeeder::seed(language));
            MenuItemModel model;
            QStringList names;
            for (int row = 0; row < model.rowCount(); ++row)
                names << model.data(model.index(row), MenuItemModel::NameRole).toString();

            const bool cs = language == QStringLiteral("cs");
            const auto before = [&names](const QString &first, const QString &second) {
                return names.indexOf(first) >= 0 && names.indexOf(first) < names.indexOf(second);
            };
            QVERIFY(before(cs ? QStringLiteral("Pilsner Urquell Velký") : QStringLiteral("Pilsner Urquell Large"),
                           cs ? QStringLiteral("Pilsner Urquell Malý") : QStringLiteral("Pilsner Urquell Small")));
            QVERIFY(before(cs ? QStringLiteral("Zelená Velká") : QStringLiteral("Zelená Large"),
                           cs ? QStringLiteral("Zelená Malá") : QStringLiteral("Zelená Small")));
            QVERIFY(before(cs ? QStringLiteral("Rum Velký") : QStringLiteral("Rum Large"),
                           cs ? QStringLiteral("Rum Malý") : QStringLiteral("Rum Small")));
            // the first beer of the menu (the default one of the beer selection) is the large Pilsner Urquell
            QCOMPARE(names.first(), cs ? QStringLiteral("Pilsner Urquell Velký") : QStringLiteral("Pilsner Urquell Large"));
        }
    }

    void seededItemsAreOrdinaryItems()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(MenuSeeder::seed(QStringLiteral("cs")));
        MenuItemModel model;
        QCOMPARE(model.rowCount(), 14);
        const qint64 id = findItem(TestHelpers::items(), QStringLiteral("Steak")).id;
        QVERIFY(model.updateItem(id, ItemCategory::Food, QStringLiteral("Svíčková"), 189, QVariant(), QVariant()));
        QCOMPARE(findItem(TestHelpers::items(), QStringLiteral("Svíčková")).price, std::optional<double>(189.0));
    }

    void settingsAreStoredAndReplaced()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(!TestHelpers::setting(db, QStringLiteral("theme")));
            QVERIFY(TestHelpers::setSetting(db, QStringLiteral("theme"), QStringLiteral("dark")));
            QVERIFY(TestHelpers::setSetting(db, QStringLiteral("theme"), QStringLiteral("light")));
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QCOMPARE(TestHelpers::setting(db, QStringLiteral("theme")), std::optional<QString>(QStringLiteral("light")));
    }

    void rolledBackTransactionChangesNothing()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        {
            Repositories::Transaction transaction = Repositories::instance().transaction();
            QVERIFY(transaction.isActive());
            QVERIFY(TestHelpers::setSetting(db, QStringLiteral("a"), QStringLiteral("1")));
            QVERIFY(TestHelpers::addItem(Item::defaults()) > 0);
        } // rolled back
        QVERIFY(!TestHelpers::setting(db, QStringLiteral("a")));
        QVERIFY(TestHelpers::items().isEmpty());
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstMenuSeeder)
#include "tst_menuseeder.moc"

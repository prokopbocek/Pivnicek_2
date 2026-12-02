// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"
#include "menuitemmodel.h"
#include "menuseeder.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

namespace {

qint64 currentCheckId(const Database &db)
{
    const std::optional<GuestCheck> check = db.currentCheck();
    return check ? check->id : -1;
}

const QString connectionName = QStringLiteral("tst_menuseeder_fixture");

MenuItemData findItem(const QList<MenuItemData> &items, const QString &name)
{
    for (const MenuItemData &item : items) {
        if (item.name == name)
            return item;
    }
    return {};
}

// Creates a database of schema version 1 (Phase 1) with one item and one check entry, as the previous release wrote it.
void createPhase1Database(const QString &path)
{
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        db.setDatabaseName(path);
        QVERIFY(db.open());
        QSqlQuery query(db);
        const QStringList statements = {
            QStringLiteral("CREATE TABLE menu_item (id INTEGER PRIMARY KEY AUTOINCREMENT, category INTEGER NOT NULL, "
                           "name TEXT NOT NULL, price REAL, volume_ml INTEGER, alcohol REAL)"),
            QStringLiteral("CREATE TABLE check_entry (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "menu_item_id INTEGER REFERENCES menu_item(id) ON DELETE SET NULL, category INTEGER NOT NULL, "
                           "name TEXT NOT NULL, price REAL, volume_ml INTEGER, alcohol REAL, "
                           "count INTEGER NOT NULL DEFAULT 1, position INTEGER NOT NULL)"),
            QStringLiteral("CREATE INDEX check_entry_position ON check_entry(position)"),
            QStringLiteral("INSERT INTO menu_item (category, name, price, volume_ml, alcohol) "
                           "VALUES (0, 'Kozel', 40, 500, 4.0)"),
            QStringLiteral("INSERT INTO check_entry (menu_item_id, category, name, price, volume_ml, alcohol, count, "
                           "position) VALUES (1, 0, 'Kozel', 40, 500, 4.0, 3, 1)"),
            QStringLiteral("PRAGMA user_version = 1"),
        };
        for (const QString &statement : statements)
            QVERIFY2(query.exec(statement), qPrintable(query.lastError().text()));
        db.close();
    }
    QSqlDatabase::removeDatabase(connectionName);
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
        Database db(m_path);
        QVERIFY(db.open());
        QVERIFY(!db.setting(MenuSeeder::seededSetting()));
        QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        QVERIFY(db.setting(MenuSeeder::seededSetting()));
        QVERIFY(db.setting(MenuSeeder::wineSeededSetting()));

        const QList<MenuItemData> items = db.menuItems();
        QCOMPARE(items.size(), 14);
        int beers = 0, drinks = 0, wines = 0, foods = 0;
        for (const MenuItemData &item : items) {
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

        const MenuItemData red = findItem(items, QStringLiteral("Červené víno"));
        QCOMPARE(red.category, ItemCategory::Wine);
        QCOMPARE(red.volumeMl, std::optional<int>(100));
        QCOMPARE(red.alcohol, std::optional<double>(13.0));
        const MenuItemData white = findItem(items, QStringLiteral("Bílé víno"));
        QCOMPARE(white.category, ItemCategory::Wine);
        QCOMPARE(white.volumeMl, std::optional<int>(100));
        QCOMPARE(white.alcohol, std::optional<double>(11.0));

        const MenuItemData large = findItem(items, QStringLiteral("Pilsner Urquell Velký"));
        QCOMPARE(large.category, ItemCategory::Beer);
        QCOMPARE(large.volumeMl, std::optional<int>(500));
        QCOMPARE(large.alcohol, std::optional<double>(4.7));
        const MenuItemData small = findItem(items, QStringLiteral("Pilsner Urquell Malý"));
        QCOMPARE(small.volumeMl, std::optional<int>(300));
        const MenuItemData green = findItem(items, QStringLiteral("Zelená Malá"));
        QCOMPARE(green.category, ItemCategory::Drink);
        QCOMPARE(green.volumeMl, std::optional<int>(20));
        QCOMPARE(green.alcohol, std::optional<double>(19.0));
        const MenuItemData rum = findItem(items, QStringLiteral("Rum Velký"));
        QCOMPARE(rum.volumeMl, std::optional<int>(40));
        QCOMPARE(rum.alcohol, std::optional<double>(37.5));
        const MenuItemData goulash = findItem(items, QStringLiteral("Guláš"));
        QCOMPARE(goulash.category, ItemCategory::Food);
        QVERIFY(!goulash.volumeMl);
        QVERIFY(!goulash.alcohol);
    }

    void namesFollowTheLanguageOfTheFirstStart()
    {
        QStringList english;
        for (const MenuItemData &item : MenuSeeder::items(QStringLiteral("en")))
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

        Database db(m_path);
        QVERIFY(db.open());
        QVERIFY(MenuSeeder::seed(db, QStringLiteral("en")));
        QVERIFY(findItem(db.menuItems(), QStringLiteral("Goulash")).id > 0);
    }

    void secondStartDoesNotDuplicate()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        }
        Database db(m_path);
        QVERIFY(db.open());
        QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        QVERIFY(MenuSeeder::seed(db, QStringLiteral("en"))); // not even in another language
        QCOMPARE(db.menuItems().size(), 14);
    }

    void deletedItemsDoNotComeBack()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
            MenuItemModel model(&db);
            QCOMPARE(model.rowCount(), 14);
            QVERIFY(model.removeItem(model.get(0).value(QStringLiteral("id")).toLongLong()));
            QCOMPARE(model.rowCount(), 13);
        }
        Database db(m_path);
        QVERIFY(db.open());
        QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        QCOMPARE(db.menuItems().size(), 13);
    }

    // A menu that an earlier version seeded (flag set, no wine flag) gets the two wine items, once
    void upgradedMenuGetsTheWineItemsOnce()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        }
        makeItLookPreWine(m_path); // the database of the previous release: no wine items, no wine flag
        if (QTest::currentTestFailed())
            return;
        {
            Database db(m_path);
            QVERIFY(db.open());
            QVERIFY(MenuSeeder::seed(db, QStringLiteral("en")));
            const QList<MenuItemData> items = db.menuItems();
            QCOMPARE(items.size(), 14);
            QCOMPARE(findItem(items, QStringLiteral("Red wine")).category, ItemCategory::Wine);
            QCOMPARE(findItem(items, QStringLiteral("White wine")).alcohol, std::optional<double>(11.0));
            QVERIFY(db.setting(MenuSeeder::wineSeededSetting()));

            // The user deletes them: they do not come back
            for (const MenuItemData &item : items) {
                if (item.category == ItemCategory::Wine)
                    QVERIFY(db.removeMenuItem(item.id));
            }
        }
        Database db(m_path);
        QVERIFY(db.open());
        QVERIFY(MenuSeeder::seed(db, QStringLiteral("en")));
        QCOMPARE(db.menuItems().size(), 12);
    }

    void upgradedMenuWithoutItemsGetsOnlyTheWineItems()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        }
        makeItLookPreWine(m_path, true);
        if (QTest::currentTestFailed())
            return;
        // The user emptied the menu on purpose; the upgrade adds only the two wine items, once
        Database db(m_path);
        QVERIFY(db.open());
        QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        QCOMPARE(db.menuItems().size(), 2);
    }

    void deletingEveryItemKeepsTheMenuEmpty()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
            const QList<MenuItemData> items = db.menuItems();
            for (const MenuItemData &item : items)
                QVERIFY(db.removeMenuItem(item.id));
        }
        Database db(m_path);
        QVERIFY(db.open());
        QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        QVERIFY(db.menuItems().isEmpty());
    }

    void seededMenuIsOrderedLargeBeforeSmallInBothLanguages()
    {
        for (const QString &language : {QStringLiteral("cs"), QStringLiteral("en")}) {
            QFile::remove(m_path);
            Database db(m_path);
            QVERIFY(db.open());
            QVERIFY(MenuSeeder::seed(db, language));
            MenuItemModel model(&db);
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
        Database db(m_path);
        QVERIFY(db.open());
        QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        MenuItemModel model(&db);
        QCOMPARE(model.rowCount(), 14);
        const qint64 id = findItem(db.menuItems(), QStringLiteral("Steak")).id;
        QVERIFY(model.updateItem(id, ItemCategory::Food, QStringLiteral("Svíčková"), 189, QVariant(), QVariant()));
        QCOMPARE(findItem(db.menuItems(), QStringLiteral("Svíčková")).price, std::optional<double>(189.0));
    }

    void upgradeFromPhase1KeepsTheItemsAndIsNotSeeded()
    {
        createPhase1Database(m_path);
        if (QTest::currentTestFailed())
            return;

        Database db(m_path);
        QVERIFY(db.open());
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());
        QVERIFY(Database::latestSchemaVersion() >= 2);
        // The migration 1 -> 2 keeps the old data
        QCOMPARE(db.menuItems().size(), 1);
        QCOMPARE(db.checkEntries(currentCheckId(db)).size(), 1);
        QCOMPARE(db.checkEntries(currentCheckId(db)).first().count, 3);

        QVERIFY(MenuSeeder::seed(db, QStringLiteral("cs")));
        QCOMPARE(db.menuItems().size(), 1);
        QCOMPARE(db.menuItems().first().name, QStringLiteral("Kozel"));
        QVERIFY(db.setting(MenuSeeder::seededSetting())); // it got the flags
        QVERIFY(db.setting(MenuSeeder::wineSeededSetting()));
    }

    void settingsAreStoredAndReplaced()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            QVERIFY(!db.setting(QStringLiteral("theme")));
            QVERIFY(db.setSetting(QStringLiteral("theme"), QStringLiteral("dark")));
            QVERIFY(db.setSetting(QStringLiteral("theme"), QStringLiteral("light")));
        }
        Database db(m_path);
        QVERIFY(db.open());
        QCOMPARE(db.setting(QStringLiteral("theme")), std::optional<QString>(QStringLiteral("light")));
    }

    void rolledBackTransactionChangesNothing()
    {
        Database db(m_path);
        QVERIFY(db.open());
        QVERIFY(db.beginTransaction());
        QVERIFY(db.setSetting(QStringLiteral("a"), QStringLiteral("1")));
        QVERIFY(db.insertMenuItem(MenuItemData::defaults()) > 0);
        db.rollbackTransaction();
        QVERIFY(!db.setting(QStringLiteral("a")));
        QVERIFY(db.menuItems().isEmpty());
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstMenuSeeder)
#include "tst_menuseeder.moc"

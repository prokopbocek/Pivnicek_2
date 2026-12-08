// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"
#include "testhelpers.h"
#include "menucategorymodel.h"
#include "menuitemmodel.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

namespace {

QStringList names(const MenuItemModel &model)
{
    QStringList result;
    for (int row = 0; row < model.rowCount(); ++row)
        result << model.data(model.index(row, 0), MenuItemModel::NameRole).toString();
    return result;
}

} // namespace

class TstMenuItemModel : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_path = m_dir.filePath(QStringLiteral("test.db"));
        // Only the test that reads the data back through a new connection needs the file; the others run in memory
        const bool onDisk = QLatin1String(QTest::currentTestFunction()) == QLatin1String("dataIsReadBackByANewInstance");
        m_db = new Database(onDisk ? m_path : Database::memoryPath());
        QVERIFY(m_db->open());
        m_repos = new TestHelpers::RepositoriesScope(*m_db);
    }
    void cleanup()
    {
        delete m_repos;
        delete m_db;
        m_repos = nullptr;
        m_db = nullptr;
        QFile::remove(m_path);
    }

    void startsEmpty()
    {
        MenuItemModel model;
        QCOMPARE(model.rowCount(), 0);
        QCOMPARE(model.property("count").toInt(), 0);
    }

    void newItemDefaultsFollowTheCategory()
    {
        MenuItemModel model;
        const QVariantMap beer = model.itemDefaults(ItemCategory::Beer);
        QCOMPARE(beer.value(QStringLiteral("category")).toInt(), int(ItemCategory::Beer));
        QVERIFY(beer.value(QStringLiteral("name")).toString().isEmpty());
        QCOMPARE(beer.value(QStringLiteral("volumeMl")).toInt(), 500);
        QCOMPARE(beer.value(QStringLiteral("alcohol")).toDouble(), 5.0);
        QVERIFY(beer.value(QStringLiteral("price")).isNull());

        const QVariantMap drink = model.itemDefaults(ItemCategory::Drink);
        QCOMPARE(drink.value(QStringLiteral("category")).toInt(), int(ItemCategory::Drink));
        QVERIFY(drink.value(QStringLiteral("name")).toString().isEmpty());
        QCOMPARE(drink.value(QStringLiteral("volumeMl")).toInt(), 40);
        QCOMPARE(drink.value(QStringLiteral("alcohol")).toDouble(), 40.0);
        QVERIFY(drink.value(QStringLiteral("price")).isNull());

        const QVariantMap wine = model.itemDefaults(ItemCategory::Wine);
        QCOMPARE(wine.value(QStringLiteral("category")).toInt(), int(ItemCategory::Wine));
        QVERIFY(wine.value(QStringLiteral("name")).toString().isEmpty());
        QCOMPARE(wine.value(QStringLiteral("volumeMl")).toInt(), 100);
        QCOMPARE(wine.value(QStringLiteral("alcohol")).toDouble(), 12.0);
        QVERIFY(wine.value(QStringLiteral("price")).isNull());

        const QVariantMap food = model.itemDefaults(ItemCategory::Food);
        QVERIFY(food.value(QStringLiteral("name")).toString().isEmpty());
        QVERIFY(food.value(QStringLiteral("volumeMl")).isNull());
        QVERIFY(food.value(QStringLiteral("alcohol")).isNull());
        QVERIFY(food.value(QStringLiteral("price")).isNull());
    }

    void addItemExposesAllRoles()
    {
        MenuItemModel model;
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy countChanged(&model, &MenuItemModel::countChanged);

        const qint64 id = model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), 42.5, 500, 4.0);
        QVERIFY(id > 0);
        QCOMPARE(inserted.count(), 1);
        QCOMPARE(countChanged.count(), 1);
        QCOMPARE(model.rowCount(), 1);

        const QModelIndex index = model.index(0, 0);
        QCOMPARE(model.data(index, MenuItemModel::IdRole).toLongLong(), id);
        QCOMPARE(model.data(index, MenuItemModel::CategoryRole).toInt(), int(ItemCategory::Beer));
        QCOMPARE(model.data(index, MenuItemModel::NameRole).toString(), QStringLiteral("Kozel"));
        QCOMPARE(model.data(index, MenuItemModel::PriceRole).toDouble(), 42.5);
        QCOMPARE(model.data(index, MenuItemModel::VolumeMlRole).toInt(), 500);
        QCOMPARE(model.data(index, MenuItemModel::AlcoholRole).toDouble(), 4.0);
        QCOMPARE(model.roleNames().value(MenuItemModel::VolumeMlRole), QByteArray("volumeMl"));
    }

    void priceMayBeEmpty()
    {
        MenuItemModel model;
        QVERIFY(model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0) > 0);
        QVERIFY(model.addItem(ItemCategory::Drink, QStringLiteral("Cola"), QString(), 330, 0) > 0);
        QVERIFY(model.data(model.index(0, 0), MenuItemModel::PriceRole).isNull());
        QVERIFY(model.data(model.index(1, 0), MenuItemModel::PriceRole).isNull());
    }

    void foodIgnoresVolumeAndAlcohol()
    {
        MenuItemModel model;
        const qint64 id = model.addItem(ItemCategory::Food, QStringLiteral("Guláš"), 150, 500, 4.7);
        QVERIFY(id > 0);
        const QVariantMap item = model.get(0);
        QVERIFY(item.value(QStringLiteral("volumeMl")).isNull());
        QVERIFY(item.value(QStringLiteral("alcohol")).isNull());
        // also in the database
        QVERIFY(!TestHelpers::item(id)->volumeMl);
        QVERIFY(!TestHelpers::item(id)->alcohol);
        // food does not need the values at all
        QVERIFY(model.addItem(ItemCategory::Food, QStringLiteral("Řízek"), 170, QVariant(), QVariant()) > 0);
    }

    void rejectsInvalidValues()
    {
        MenuItemModel model;
        const QString name = QStringLiteral("Kozel");
        QCOMPARE(model.addItem(ItemCategory::Beer, QString(), 40, 500, 4.0), -1);                 // no name
        QCOMPARE(model.addItem(ItemCategory::Beer, QStringLiteral("   "), 40, 500, 4.0), -1);     // blank name
        QCOMPARE(model.addItem(ItemCategory::Beer, name, -1, 500, 4.0), -1);                      // negative price
        QCOMPARE(model.addItem(ItemCategory::Beer, name, 40, 0, 4.0), -1);                        // zero volume
        QCOMPARE(model.addItem(ItemCategory::Beer, name, 40, QVariant(), 4.0), -1);               // no volume
        QCOMPARE(model.addItem(ItemCategory::Beer, name, 40, 500, QVariant()), -1);               // no alcohol
        QCOMPARE(model.addItem(ItemCategory::Beer, name, 40, 0.5, 4.0), -1);                      // fractional ml
        QCOMPARE(model.addItem(ItemCategory::Beer, name, 40, 500, 100.5), -1);                    // alcohol > 100
        QCOMPARE(model.addItem(ItemCategory::Beer, name, 40, 500, -1), -1);                       // alcohol < 0
        QCOMPARE(model.addItem(ItemCategory::Beer, name, QStringLiteral("abc"), 500, 4.0), -1);   // not a number
        QCOMPARE(model.addItem(7, name, 40, 500, 4.0), -1);                                       // unknown category
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(TestHelpers::items().isEmpty());
    }

    void nameIsTrimmed()
    {
        MenuItemModel model;
        QVERIFY(model.addItem(ItemCategory::Beer, QStringLiteral("  Kozel \n"), 40, 500, 4.0) > 0);
        QCOMPARE(names(model), QStringList{QStringLiteral("Kozel")});
    }

    void numbersMayComeAsText()
    {
        MenuItemModel model;
        QVERIFY(model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QStringLiteral("42.5"),
                              QStringLiteral("500"), QStringLiteral("4.0")) > 0);
        QCOMPARE(model.data(model.index(0, 0), MenuItemModel::PriceRole).toDouble(), 42.5);
        QCOMPARE(model.data(model.index(0, 0), MenuItemModel::VolumeMlRole).toInt(), 500);
    }

    void sortsByCategoryThenName()
    {
        MenuItemModel model;
        model.addItem(ItemCategory::Food, QStringLiteral("Guláš"), 150, QVariant(), QVariant());
        model.addItem(ItemCategory::Drink, QStringLiteral("Cola"), 40, 330, 0);
        model.addItem(ItemCategory::Beer, QStringLiteral("kozel"), 40, 500, 4.0);
        model.addItem(ItemCategory::Beer, QStringLiteral("Budvar"), 45, 500, 5.0);
        model.addItem(ItemCategory::Drink, QStringLiteral("Becherovka"), 60, 40, 38);
        model.addItem(ItemCategory::Beer, QStringLiteral("Pilsner Urquell"), 50, 500, 4.7);

        const QStringList expected = {
            QStringLiteral("Budvar"), QStringLiteral("kozel"), QStringLiteral("Pilsner Urquell"), // beer, case ignored
            QStringLiteral("Becherovka"), QStringLiteral("Cola"),                                  // drinks
            QStringLiteral("Guláš"),                                                               // food
        };
        QCOMPARE(names(model), expected);
    }

    void largeVariantPrecedesTheSmallOne()
    {
        MenuItemModel model;
        model.addItem(ItemCategory::Beer, QStringLiteral("Pilsner Urquell Malý"), QVariant(), 300, 4.7);
        model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0);
        model.addItem(ItemCategory::Beer, QStringLiteral("Pilsner Urquell Velký"), QVariant(), 500, 4.7);
        model.addItem(ItemCategory::Beer, QStringLiteral("Budvar small"), QVariant(), 300, 5.0);
        model.addItem(ItemCategory::Beer, QStringLiteral("Budvar LARGE"), QVariant(), 500, 5.0);
        model.addItem(ItemCategory::Drink, QStringLiteral("Zelená Malá"), QVariant(), 20, 19);
        model.addItem(ItemCategory::Drink, QStringLiteral("Zelená Velká"), QVariant(), 40, 19);
        model.addItem(ItemCategory::Drink, QStringLiteral("Rum Malý"), QVariant(), 20, 37.5);
        model.addItem(ItemCategory::Drink, QStringLiteral("Rum Velký"), QVariant(), 40, 37.5);

        const QStringList expected = {
            QStringLiteral("Budvar LARGE"), QStringLiteral("Budvar small"), QStringLiteral("Kozel"),
            QStringLiteral("Pilsner Urquell Velký"), QStringLiteral("Pilsner Urquell Malý"),
            QStringLiteral("Rum Velký"), QStringLiteral("Rum Malý"),
            QStringLiteral("Zelená Velká"), QStringLiteral("Zelená Malá"),
        };
        QCOMPARE(names(model), expected);
    }

    void aNameWithoutASizeWordIsSortedByItsName()
    {
        MenuItemModel model;
        model.addItem(ItemCategory::Beer, QStringLiteral("Pilsner Urquell Malý"), QVariant(), 300, 4.7);
        model.addItem(ItemCategory::Beer, QStringLiteral("Pilsner Urquell Velký"), QVariant(), 500, 4.7);
        model.addItem(ItemCategory::Beer, QStringLiteral("Pilsner Urquell"), QVariant(), 400, 4.7);
        model.addItem(ItemCategory::Beer, QStringLiteral("Pilsner Urquell 12"), QVariant(), 400, 4.7);
        model.addItem(ItemCategory::Beer, QStringLiteral("Velký"), QVariant(), 500, 4.0); // only a size word: a name

        const QStringList expected = {
            QStringLiteral("Pilsner Urquell"), QStringLiteral("Pilsner Urquell Velký"),
            QStringLiteral("Pilsner Urquell Malý"), QStringLiteral("Pilsner Urquell 12"), QStringLiteral("Velký"),
        };
        QCOMPARE(names(model), expected);
    }

    void editingTheNameMovesTheItemNextToItsOtherSize()
    {
        MenuItemModel model;
        model.addItem(ItemCategory::Beer, QStringLiteral("Kozel Velký"), QVariant(), 500, 4.0);
        model.addItem(ItemCategory::Beer, QStringLiteral("Lobkowicz"), QVariant(), 500, 4.0);
        const qint64 id = model.addItem(ItemCategory::Beer, QStringLiteral("Zlatopramen"), QVariant(), 300, 4.0);
        QVERIFY(model.updateItem(id, ItemCategory::Beer, QStringLiteral("Kozel Malý"), QVariant(), 300, 4.0));
        QCOMPARE(names(model), (QStringList{QStringLiteral("Kozel Velký"), QStringLiteral("Kozel Malý"),
                                            QStringLiteral("Lobkowicz")}));
    }

    void sortsCzechAlphabetically()
    {
        QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));
        MenuItemModel model;
        model.addItem(ItemCategory::Drink, QStringLiteral("Džus"), 30, 250, 0);
        model.addItem(ItemCategory::Drink, QStringLiteral("Čaj"), 30, 250, 0);
        model.addItem(ItemCategory::Drink, QStringLiteral("Cola"), 30, 250, 0);
        model.addItem(ItemCategory::Drink, QStringLiteral("Dobrá"), 30, 250, 0);
        QLocale::setDefault(QLocale::c());
        // Czech alphabet: C < Č < D, and "Dobrá" < "Džus"
        QCOMPARE(names(model), (QStringList{QStringLiteral("Cola"), QStringLiteral("Čaj"),
                                            QStringLiteral("Dobrá"), QStringLiteral("Džus")}));
    }

    void updateChangesValuesAndKeepsOrder()
    {
        MenuItemModel model;
        const qint64 id = model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), 40, 500, 4.0);
        model.addItem(ItemCategory::Beer, QStringLiteral("Pilsner"), 50, 500, 4.7);
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        QSignalSpy moved(&model, &QAbstractItemModel::rowsMoved);

        QVERIFY(model.updateItem(id, ItemCategory::Beer, QStringLiteral("Kozel 11"), 44, 500, 4.0));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(moved.count(), 0);
        QCOMPARE(model.data(model.index(0, 0), MenuItemModel::NameRole).toString(), QStringLiteral("Kozel 11"));
        QCOMPARE(TestHelpers::item(id)->name, QStringLiteral("Kozel 11"));
        QCOMPARE(*TestHelpers::item(id)->price, 44.0);
    }

    void updateMovesTheRowWhenTheOrderChanges()
    {
        MenuItemModel model;
        const qint64 a = model.addItem(ItemCategory::Beer, QStringLiteral("A"), 40, 500, 4.0);
        model.addItem(ItemCategory::Beer, QStringLiteral("B"), 40, 500, 4.0);
        model.addItem(ItemCategory::Beer, QStringLiteral("C"), 40, 500, 4.0);
        QSignalSpy moved(&model, &QAbstractItemModel::rowsMoved);

        // down
        QVERIFY(model.updateItem(a, ItemCategory::Beer, QStringLiteral("D"), 40, 500, 4.0));
        QCOMPARE(moved.count(), 1);
        QCOMPARE(names(model), (QStringList{QStringLiteral("B"), QStringLiteral("C"), QStringLiteral("D")}));
        QCOMPARE(model.indexOfId(a), 2);
        // up
        QVERIFY(model.updateItem(a, ItemCategory::Beer, QStringLiteral("A"), 40, 500, 4.0));
        QCOMPARE(names(model), (QStringList{QStringLiteral("A"), QStringLiteral("B"), QStringLiteral("C")}));
        QCOMPARE(model.indexOfId(a), 0);
        // to another category
        QVERIFY(model.updateItem(a, ItemCategory::Food, QStringLiteral("A"), 40, QVariant(), QVariant()));
        QCOMPARE(names(model), (QStringList{QStringLiteral("B"), QStringLiteral("C"), QStringLiteral("A")}));
        QVERIFY(!TestHelpers::item(a)->volumeMl);
    }

    void updateRejectsInvalidValuesAndUnknownIds()
    {
        MenuItemModel model;
        const qint64 id = model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), 40, 500, 4.0);
        QVERIFY(!model.updateItem(id, ItemCategory::Beer, QString(), 40, 500, 4.0));
        QVERIFY(!model.updateItem(id + 100, ItemCategory::Beer, QStringLiteral("X"), 40, 500, 4.0));
        QCOMPARE(names(model), QStringList{QStringLiteral("Kozel")});
        QCOMPARE(TestHelpers::item(id)->name, QStringLiteral("Kozel"));
    }

    void removeItem()
    {
        MenuItemModel model;
        const qint64 a = model.addItem(ItemCategory::Beer, QStringLiteral("A"), 40, 500, 4.0);
        model.addItem(ItemCategory::Beer, QStringLiteral("B"), 40, 500, 4.0);
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy itemRemoved(&model, &MenuItemModel::itemRemoved);

        QVERIFY(model.removeItem(a));
        QCOMPARE(removed.count(), 1);
        QCOMPARE(itemRemoved.count(), 1);
        QCOMPARE(itemRemoved.first().first().toLongLong(), a);
        QCOMPARE(names(model), QStringList{QStringLiteral("B")});
        QVERIFY(!TestHelpers::item(a));
        QVERIFY(!model.removeItem(a)); // already gone
    }

    void getReturnsMapOrEmpty()
    {
        MenuItemModel model;
        model.addItem(ItemCategory::Drink, QStringLiteral("Cola"), 30, 330, 0);
        const QVariantMap item = model.get(0);
        QCOMPARE(item.value(QStringLiteral("name")).toString(), QStringLiteral("Cola"));
        QCOMPARE(item.value(QStringLiteral("volumeMl")).toInt(), 330);
        QVERIFY(model.get(1).isEmpty());
        QVERIFY(model.get(-1).isEmpty());
    }

    void validateReportsTheWrongFields()
    {
        MenuItemModel model;
        using M = MenuItemModel;
        const int beer = ItemCategory::Beer;
        QCOMPARE(model.validate(beer, QStringLiteral("Kozel"), QStringLiteral("42,5"), QStringLiteral("500"),
                                QStringLiteral("4,0")), 0);
        QCOMPARE(model.validate(beer, QStringLiteral("Kozel"), QString(), QStringLiteral("500"),
                                QStringLiteral("4.0")), 0); // empty price is fine
        QCOMPARE(model.validate(beer, QString(), 40, 500, 4.0), int(M::NameInvalid));
        QCOMPARE(model.validate(beer, QStringLiteral("K"), QStringLiteral("x"), 500, 4.0), int(M::PriceInvalid));
        QCOMPARE(model.validate(beer, QStringLiteral("K"), -5, 500, 4.0), int(M::PriceInvalid));
        QCOMPARE(model.validate(beer, QStringLiteral("K"), 40, QString(), 4.0), int(M::VolumeInvalid));
        QCOMPARE(model.validate(beer, QStringLiteral("K"), 40, QStringLiteral("0"), 4.0), int(M::VolumeInvalid));
        QCOMPARE(model.validate(beer, QStringLiteral("K"), 40, QStringLiteral("33,5"), 4.0), int(M::VolumeInvalid));
        QCOMPARE(model.validate(beer, QStringLiteral("K"), 40, 500, QString()), int(M::AlcoholInvalid));
        QCOMPARE(model.validate(beer, QStringLiteral("K"), 40, 500, QStringLiteral("101")), int(M::AlcoholInvalid));
        QCOMPARE(model.validate(beer, QStringLiteral("K"), 40, 500, QStringLiteral("0")), 0); // soft drinks
        QCOMPARE(model.validate(beer, QString(), QStringLiteral("x"), QString(), QString()),
                 int(M::NameInvalid | M::PriceInvalid | M::VolumeInvalid | M::AlcoholInvalid));
        QCOMPARE(model.validate(9, QStringLiteral("K"), 40, 500, 4.0), int(M::CategoryInvalid));
        // food needs neither volume nor alcohol, and does not complain about them
        QCOMPARE(model.validate(ItemCategory::Food, QStringLiteral("Guláš"), 150, QString(), QString()), 0);
        QCOMPARE(model.validate(ItemCategory::Food, QStringLiteral("Guláš"), 150, QStringLiteral("abc"),
                                QStringLiteral("xyz")), 0);
        QCOMPARE(model.validate(ItemCategory::Food, QString(), 150, QString(), QString()), int(M::NameInvalid));
    }

    void validatedValuesAreAcceptedByAddAndUpdate()
    {
        MenuItemModel model;
        // what the form passes: text with a decimal comma
        const qint64 id = model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QStringLiteral("42,5"),
                                        QStringLiteral("500"), QStringLiteral("4,7"));
        QVERIFY(id > 0);
        QCOMPARE(TestHelpers::item(id)->price.value(), 42.5);
        QCOMPARE(TestHelpers::item(id)->alcohol.value(), 4.7);
        QVERIFY(model.updateItem(id, ItemCategory::Beer, QStringLiteral("Kozel"), QStringLiteral("44.9"),
                                 QStringLiteral("500"), QStringLiteral("4.0")));
        QCOMPARE(TestHelpers::item(id)->price.value(), 44.9);
    }

    void rolesDoNotUseTheReservedNameId()
    {
        MenuItemModel model;
        QVERIFY(model.roleNames().values().contains("itemId"));
        QVERIFY(!model.roleNames().values().contains("id"));
    }

    void dataIsReadBackByANewInstance()
    {
        {
            MenuItemModel model;
            model.addItem(ItemCategory::Food, QStringLiteral("Guláš"), 150, QVariant(), QVariant());
            model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), 40, 500, 4.0);
        }
        // a completely new database connection and model, as after an application restart
        delete m_repos;
        delete m_db;
        m_repos = nullptr;
        m_db = new Database(m_path);
        QVERIFY(m_db->open());
        m_repos = new TestHelpers::RepositoriesScope(*m_db);
        MenuItemModel model;
        QCOMPARE(names(model), (QStringList{QStringLiteral("Kozel"), QStringLiteral("Guláš")}));
        QCOMPARE(model.data(model.index(0, 0), MenuItemModel::VolumeMlRole).toInt(), 500);
        QVERIFY(model.data(model.index(1, 0), MenuItemModel::VolumeMlRole).isNull());
    }

    // ---- the category filter of the toolbar (SPEC.MD 3.19) ----

    void categoryModelShowsOnlyTheSelectedCategory()
    {
        MenuItemModel model;
        QVERIFY(model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0) > 0);
        QVERIFY(model.addItem(ItemCategory::Drink, QStringLiteral("Rum"), QVariant(), 40, 37.5) > 0);
        QVERIFY(model.addItem(ItemCategory::Food, QStringLiteral("Guláš"), QVariant(), QVariant(), QVariant()) > 0);
        QVERIFY(model.addItem(ItemCategory::Beer, QStringLiteral("Bernard"), QVariant(), 500, 4.5) > 0);

        MenuCategoryModel filtered;
        filtered.setMenuItemModel(&model);
        QCOMPARE(filtered.category(), int(ItemCategory::Beer)); // beer is the initial category
        QCOMPARE(filtered.rowCount(), 2);
        QCOMPARE(filtered.property("count").toInt(), 2);
        // The roles pass through and the order of the menu is kept
        QCOMPARE(filtered.data(filtered.index(0, 0), MenuItemModel::NameRole).toString(), QStringLiteral("Bernard"));
        QCOMPARE(filtered.data(filtered.index(1, 0), MenuItemModel::NameRole).toString(), QStringLiteral("Kozel"));
        QCOMPARE(filtered.data(filtered.index(1, 0), MenuItemModel::VolumeMlRole).toInt(), 500);

        QSignalSpy categoryChanged(&filtered, &MenuCategoryModel::categoryChanged);
        QSignalSpy countChanged(&filtered, &MenuCategoryModel::countChanged);
        filtered.setCategory(ItemCategory::Food);
        QCOMPARE(categoryChanged.size(), 1);
        QVERIFY(!countChanged.isEmpty());
        QCOMPARE(filtered.rowCount(), 1);
        QCOMPARE(filtered.data(filtered.index(0, 0), MenuItemModel::NameRole).toString(), QStringLiteral("Guláš"));

        // The same category again changes nothing
        filtered.setCategory(ItemCategory::Food);
        QCOMPARE(categoryChanged.size(), 1);
    }

    void wineItemsSortBetweenDrinksAndFoodAndAreFiltered()
    {
        MenuItemModel model;
        QVERIFY(model.addItem(ItemCategory::Food, QStringLiteral("Guláš"), QVariant(), QVariant(), QVariant()) > 0);
        QVERIFY(model.addItem(ItemCategory::Wine, QStringLiteral("Rizlink"), QVariant(), 100, 12) > 0);
        QVERIFY(model.addItem(ItemCategory::Drink, QStringLiteral("Rum"), QVariant(), 40, 37.5) > 0);
        QVERIFY(model.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0) > 0);
        QVERIFY(model.addItem(ItemCategory::Wine, QStringLiteral("Cabernet"), QVariant(), 100, 13) > 0);
        QCOMPARE(names(model), (QStringList{QStringLiteral("Kozel"), QStringLiteral("Rum"),
                                            QStringLiteral("Cabernet"), QStringLiteral("Rizlink"),
                                            QStringLiteral("Guláš")}));

        MenuCategoryModel filtered;
        filtered.setMenuItemModel(&model);
        filtered.setCategory(ItemCategory::Wine);
        QCOMPARE(filtered.rowCount(), 2);
        QCOMPARE(filtered.data(filtered.index(0, 0), MenuItemModel::NameRole).toString(), QStringLiteral("Cabernet"));

        // Wine needs a volume and an alcohol like beer; an unknown category is still invalid
        using M = MenuItemModel;
        QCOMPARE(model.validate(ItemCategory::Wine, QStringLiteral("Rizlink"), QVariant(), QString(), QString()),
                 int(M::VolumeInvalid | M::AlcoholInvalid));
        QCOMPARE(model.validate(ItemCategory::Wine, QStringLiteral("Rizlink"), QVariant(), 100, 12), 0);
        QCOMPARE(model.validate(4, QStringLiteral("X"), QVariant(), 100, 12), int(M::CategoryInvalid));
    }

    void categoryModelFollowsTheSourceModel()
    {
        MenuItemModel model;
        MenuCategoryModel filtered;
        filtered.setMenuItemModel(&model);
        QCOMPARE(filtered.menuItemModel(), &model);
        filtered.setCategory(ItemCategory::Drink);
        QCOMPARE(filtered.rowCount(), 0);

        QSignalSpy countChanged(&filtered, &MenuCategoryModel::countChanged);
        const qint64 id = model.addItem(ItemCategory::Drink, QStringLiteral("Rum"), QVariant(), 40, 37.5);
        QVERIFY(id > 0);
        QCOMPARE(filtered.rowCount(), 1);
        QVERIFY(!countChanged.isEmpty());

        // An item moved to another category leaves the filtered list; removing it from the menu removes it here too
        QVERIFY(model.updateItem(id, ItemCategory::Beer, QStringLiteral("Rum"), QVariant(), 500, 4.0));
        QCOMPARE(filtered.rowCount(), 0);
        filtered.setCategory(ItemCategory::Beer);
        QCOMPARE(filtered.rowCount(), 1);
        QVERIFY(model.removeItem(id));
        QCOMPARE(filtered.rowCount(), 0);
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
    Database *m_db = nullptr;
    TestHelpers::RepositoriesScope *m_repos = nullptr;
};

QTEST_GUILESS_MAIN(TstMenuItemModel)
#include "tst_menuitemmodel.moc"

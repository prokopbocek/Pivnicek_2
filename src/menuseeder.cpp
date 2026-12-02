// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "menuseeder.h"

#include "database.h"

namespace MenuSeeder {

namespace {

MenuItemData drinkItem(ItemCategory::Value category, const QString &name, int volumeMl, double alcohol)
{
    MenuItemData item;
    item.category = category;
    item.name = name;
    item.volumeMl = volumeMl;
    item.alcohol = alcohol;
    return item;
}

MenuItemData foodItem(const QString &name)
{
    MenuItemData item;
    item.category = ItemCategory::Food;
    item.name = name;
    return item;
}

// The names are data, not UI text: they are created in the language of the first start and never translated
QString localName(const QString &language, const char *cs, const char *en)
{
    return language == QLatin1String("cs") ? QString::fromUtf8(cs) : QString::fromUtf8(en);
}

} // namespace

QList<MenuItemData> wineItems(const QString &language)
{
    return {
        drinkItem(ItemCategory::Wine, localName(language, "Červené víno", "Red wine"), 100, 13.0),
        drinkItem(ItemCategory::Wine, localName(language, "Bílé víno", "White wine"), 100, 11.0),
    };
}

QList<MenuItemData> items(const QString &language)
{
    auto name = [&language](const char *cs, const char *en) { return localName(language, cs, en); };
    QList<MenuItemData> result = {
        drinkItem(ItemCategory::Beer, name("Pilsner Urquell Velký", "Pilsner Urquell Large"), 500, 4.7),
        drinkItem(ItemCategory::Beer, name("Pilsner Urquell Malý", "Pilsner Urquell Small"), 300, 4.7),
        drinkItem(ItemCategory::Drink, name("Zelená Velká", "Zelená Large"), 40, 19.0),
        drinkItem(ItemCategory::Drink, name("Zelená Malá", "Zelená Small"), 20, 19.0),
        drinkItem(ItemCategory::Drink, name("Rum Velký", "Rum Large"), 40, 37.5),
        drinkItem(ItemCategory::Drink, name("Rum Malý", "Rum Small"), 20, 37.5),
    };
    result += wineItems(language);
    result += QList<MenuItemData>{
        foodItem(name("Guláš", "Goulash")),
        foodItem(name("Smažák", "Fried cheese (Smažák)")),
        foodItem(QStringLiteral("Steak")),
        foodItem(name("Salát", "Salad")),
        foodItem(QStringLiteral("Pizza")),
        foodItem(QStringLiteral("Hamburger")),
    };
    return result;
}

bool seed(Database &database, const QString &language)
{
    const bool seeded = database.setting(seededSetting()).has_value();
    const bool wineSeeded = database.setting(wineSeededSetting()).has_value();
    if (seeded && wineSeeded)
        return true;

    if (!database.beginTransaction())
        return false;
    bool ok = true;
    QList<MenuItemData> toInsert;
    if (!seeded && database.menuItems().isEmpty())
        toInsert = items(language); // includes the wine items
    else if (!wineSeeded && seeded)
        toInsert = wineItems(language);
    for (const MenuItemData &item : toInsert) {
        ok = database.insertMenuItem(item) > 0;
        if (!ok)
            break;
    }
    ok = ok && database.setSetting(seededSetting(), QStringLiteral("1"))
         && database.setSetting(wineSeededSetting(), QStringLiteral("1"));
    if (!ok) {
        database.rollbackTransaction();
        return false;
    }
    return database.commitTransaction();
}

} // namespace MenuSeeder

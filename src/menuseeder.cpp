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

} // namespace

QList<MenuItemData> items(const QString &language)
{
    // The names are data, not UI text: they are created in the language of the first start and never translated
    const bool czech = language == QLatin1String("cs");
    auto name = [czech](const char *cs, const char *en) {
        return czech ? QString::fromUtf8(cs) : QString::fromUtf8(en);
    };
    return {
        drinkItem(ItemCategory::Beer, name("Pilsner Urquell Velký", "Pilsner Urquell Large"), 500, 4.7),
        drinkItem(ItemCategory::Beer, name("Pilsner Urquell Malý", "Pilsner Urquell Small"), 300, 4.7),
        drinkItem(ItemCategory::Drink, name("Zelená Velká", "Zelená Large"), 40, 19.0),
        drinkItem(ItemCategory::Drink, name("Zelená Malá", "Zelená Small"), 20, 19.0),
        drinkItem(ItemCategory::Drink, name("Rum Velký", "Rum Large"), 40, 37.5),
        drinkItem(ItemCategory::Drink, name("Rum Malý", "Rum Small"), 20, 37.5),
        foodItem(name("Guláš", "Goulash")),
        foodItem(name("Smažák", "Fried cheese (Smažák)")),
        foodItem(QStringLiteral("Steak")),
        foodItem(name("Salát", "Salad")),
        foodItem(QStringLiteral("Pizza")),
        foodItem(QStringLiteral("Hamburger")),
    };
}

bool seed(Database &database, const QString &language)
{
    if (database.setting(seededSetting()))
        return true;

    if (!database.beginTransaction())
        return false;
    bool ok = true;
    if (database.menuItems().isEmpty()) {
        for (const MenuItemData &item : items(language)) {
            ok = database.insertMenuItem(item) > 0;
            if (!ok)
                break;
        }
    }
    ok = ok && database.setSetting(seededSetting(), QStringLiteral("1"));
    if (!ok) {
        database.rollbackTransaction();
        return false;
    }
    return database.commitTransaction();
}

} // namespace MenuSeeder

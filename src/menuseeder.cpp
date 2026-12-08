// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "menuseeder.h"

#include "repositories.h"

namespace MenuSeeder {

namespace {

Item drinkItem(ItemCategory::Value category, const QString &name, int volumeMl, double alcohol)
{
    Item item;
    item.category = category;
    item.name = name;
    item.volumeMl = volumeMl;
    item.alcohol = alcohol;
    return item;
}

Item foodItem(const QString &name)
{
    Item item;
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

QList<Item> wineItems(const QString &language)
{
    return {
        drinkItem(ItemCategory::Wine, localName(language, "Červené víno", "Red wine"), 100, 13.0),
        drinkItem(ItemCategory::Wine, localName(language, "Bílé víno", "White wine"), 100, 11.0),
    };
}

QList<Item> items(const QString &language)
{
    auto name = [&language](const char *cs, const char *en) { return localName(language, cs, en); };
    QList<Item> result = {
        drinkItem(ItemCategory::Beer, name("Pilsner Urquell Velký", "Pilsner Urquell Large"), 500, 4.7),
        drinkItem(ItemCategory::Beer, name("Pilsner Urquell Malý", "Pilsner Urquell Small"), 300, 4.7),
        drinkItem(ItemCategory::Drink, name("Zelená Velká", "Zelená Large"), 40, 19.0),
        drinkItem(ItemCategory::Drink, name("Zelená Malá", "Zelená Small"), 20, 19.0),
        drinkItem(ItemCategory::Drink, name("Rum Velký", "Rum Large"), 40, 37.5),
        drinkItem(ItemCategory::Drink, name("Rum Malý", "Rum Small"), 20, 37.5),
    };
    result += wineItems(language);
    result += QList<Item>{
        foodItem(name("Guláš", "Goulash")),
        foodItem(name("Smažák", "Fried cheese (Smažák)")),
        foodItem(QStringLiteral("Steak")),
        foodItem(name("Salát", "Salad")),
        foodItem(QStringLiteral("Pizza")),
        foodItem(QStringLiteral("Hamburger")),
    };
    return result;
}

bool seed(const QString &language)
{
    Repositories &repositories = Repositories::instance();
    Options options = repositories.options().current();
    if (options.menuSeeded && options.wineSeeded)
        return true;

    Repositories::Transaction transaction = repositories.transaction();
    if (!transaction.isActive())
        return false;
    QList<Item> toInsert;
    if (!options.menuSeeded && repositories.items().isEmpty())
        toInsert = items(language); // includes the wine items
    else if (!options.wineSeeded && options.menuSeeded)
        toInsert = wineItems(language);
    for (const Item &item : toInsert) {
        if (repositories.items().add(item) <= 0)
            return false;
    }
    options.menuSeeded = true;
    options.wineSeeded = true;
    return repositories.options().update(options) && transaction.commit();
}

} // namespace MenuSeeder

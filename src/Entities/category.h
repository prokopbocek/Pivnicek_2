// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QList>
#include <QtTypes>

namespace ItemCategory {

// The stored values never change (existing rows stay valid); the order in which the categories are shown is
// Category::rank(): beer, drink, wine, food. The QML type of the same name is declared in Models/itemcategoryqml.h.
enum Value {
    Beer = 0,
    Drink = 1,
    Food = 2,
    Wine = 3,
};

} // namespace ItemCategory

// A category of the items: one of {beer, drink, wine, food} (SPEC.MD 2.4, 3.1). Its id is the stored value (0 - 3).
struct Category
{
    qint64 id = ItemCategory::Beer;
    int rank = 0; // where the category stands in every list and toolbar

    ItemCategory::Value value() const { return static_cast<ItemCategory::Value>(id); }

    // Whether the number is the id of a category
    static constexpr bool isValidId(int id) { return id >= ItemCategory::Beer && id <= ItemCategory::Wine; }
    // Where the category stands in every list and toolbar: beer, drink, wine, food (the stored values are not in that order)
    static constexpr int rankOf(ItemCategory::Value category)
    {
        switch (category) {
        case ItemCategory::Beer:
            return 0;
        case ItemCategory::Drink:
            return 1;
        case ItemCategory::Wine:
            return 2;
        case ItemCategory::Food:
            return 3;
        }
        return 4;
    }

    static Category of(ItemCategory::Value category) { return Category{category, rankOf(category)}; }
    // All the categories in the order they are shown
    static QList<Category> all();
};

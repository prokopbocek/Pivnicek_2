// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "category.h"

#include <QString>
#include <QStringView>

#include <optional>

// What describes an item: the values a configured item has, and the values an entry stores of the item it was made from
// (SPEC.MD 3.1).
struct ItemValues
{
    ItemCategory::Value category = ItemCategory::Beer;
    QString name;
    std::optional<double> price;   // empty = not set
    std::optional<int> volumeMl;   // not used for food
    std::optional<double> alcohol; // percent, not used for food

    bool operator==(const ItemValues &other) const
    {
        return category == other.category && name == other.name && price == other.price && volumeMl == other.volumeMl
            && alcohol == other.alcohol;
    }
    bool operator!=(const ItemValues &other) const { return !(*this == other); }

    // Trims the name; food items do not have volume and alcohol.
    void normalize();
    // Expects normalized values.
    bool isValid() const;
};

// A configured item (an item of the menu): an entity of the configuration (SPEC.MD 2.4). Plain, copyable data.
struct Item : ItemValues
{
    qint64 id = -1; // -1 = not stored yet

    // A complete, valid sample item (beer "Pilsner Urquell", 4.7 %, 500 ml, no price); not offered to the user.
    static Item defaults();
    // The item offered when creating a new one: no name, no price; beer 500 ml and 5 %, drink 40 ml and 40 %, wine
    // 100 ml and 12 %, food without volume and alcohol (SPEC.MD 3.1).
    static Item forNewItem(ItemCategory::Value category);
};

namespace ItemData {

// The size words at the end of an item name, in Czech (masculine, feminine) and English (SPEC.MD 3.11.4, Q20).
// Compared case-insensitively.
inline constexpr QStringView largeSizeWords[] = {u"Velký", u"Velká", u"Large"};
inline constexpr QStringView smallSizeWords[] = {u"Malý", u"Malá", u"Small"};

enum class SizeVariant {
    None, // the name has no size word
    Large,
    Small,
};

// A name split into the base name and the size word it ends with
struct SizedName
{
    QString base; // the name without the trailing size word (the whole trimmed name when there is none)
    SizeVariant size = SizeVariant::None;
};

// The size word is the last word of the name and must be preceded by something ("Velký" alone is just a name).
SizedName splitSizeWord(const QString &name);

} // namespace ItemData

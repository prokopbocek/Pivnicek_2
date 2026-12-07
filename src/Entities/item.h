// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

#include <optional>

namespace ItemCategory {
Q_NAMESPACE
QML_ELEMENT

// The stored values never change (existing rows stay valid); the order in which the categories are shown is
// ItemData::categoryRank(): beer, drink, wine, food.
enum Value {
    Beer = 0,
    Drink = 1,
    Food = 2,
    Wine = 3,
};
Q_ENUM_NS(Value)

} // namespace ItemCategory

// A configured item ("menu item"). Also used as the snapshot of an item stored on the check.
struct MenuItemData
{
    qint64 id = -1; // -1 = not stored yet (on the check: the originating item was deleted)
    ItemCategory::Value category = ItemCategory::Beer;
    QString name;
    std::optional<double> price;   // empty = not set
    std::optional<int> volumeMl;   // not used for food
    std::optional<double> alcohol; // percent, not used for food

    // A complete, valid sample item (beer "Pilsner Urquell", 4.7 %, 500 ml, no price); not offered to the user.
    static MenuItemData defaults();
    // The item offered when creating a new one: no name, no price; beer 500 ml and 5 %, drink 40 ml and 40 %, wine
    // 100 ml and 12 %, food without volume and alcohol (SPEC.MD 3.1).
    static MenuItemData forNewItem(ItemCategory::Value category);

    // Trims the name; food items do not have volume and alcohol.
    void normalize();
    // Expects a normalized item.
    bool isValid() const;

    QVariantMap toVariantMap() const;
};

// One row of the check: a snapshot of the item (item.id = originating menu item) and its counter.
struct CheckEntryData
{
    qint64 id = -1;
    MenuItemData item;
    int count = 1;
};

namespace ItemData {

// Whether the value is one of the ItemCategory values
constexpr bool isValidCategory(int category)
{
    return category >= ItemCategory::Beer && category <= ItemCategory::Wine;
}

// Where the category stands in every list and toolbar: beer, drink, wine, food (the stored values are not in that order)
constexpr int categoryRank(ItemCategory::Value category)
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

// Converts a value coming from QML to an optional number. null/undefined/empty or blank text = no value.
// Text may use a decimal comma or a decimal point. Sets *ok to false when the value is not empty but is not
// a (finite) number.
std::optional<double> toOptionalDouble(const QVariant &value, bool *ok);
std::optional<int> toOptionalInt(const QVariant &value, bool *ok);

template<typename T>
QVariant toVariant(const std::optional<T> &value)
{
    return value ? QVariant::fromValue(*value) : QVariant();
}

} // namespace ItemData

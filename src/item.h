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

enum Value {
    Beer = 0,
    Drink = 1,
    Food = 2,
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

    // The default item offered when creating a new one: beer "Pilsner Urquell", 4.7 %, 500 ml, no price.
    static MenuItemData defaults();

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

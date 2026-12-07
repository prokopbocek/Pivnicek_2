// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "item.h"

#include <QVariant>
#include <QVariantMap>

#include <optional>

// The conversions between the entities and the QVariant values of the models and of QML (the entities themselves hold
// no QVariant, SPEC.MD 4).
namespace VariantConversion {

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

// The values of an item as the map QML gets (id, category, name, price, volumeMl, alcohol); `id` is the id of the item
QVariantMap toVariantMap(const ItemValues &values, qint64 id);
QVariantMap toVariantMap(const Item &item);

} // namespace VariantConversion

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "item.h"

#include <limits>

MenuItemData MenuItemData::defaults()
{
    MenuItemData item;
    item.category = ItemCategory::Beer;
    item.name = QStringLiteral("Pilsner Urquell");
    item.volumeMl = 500;
    item.alcohol = 4.7;
    return item;
}

void MenuItemData::normalize()
{
    name = name.trimmed();
    if (category == ItemCategory::Food) {
        volumeMl.reset();
        alcohol.reset();
    }
}

bool MenuItemData::isValid() const
{
    if (category < ItemCategory::Beer || category > ItemCategory::Food)
        return false;
    if (name.isEmpty())
        return false;
    if (price && *price < 0)
        return false;
    // Beer and drinks need both values (alcohol 0 for a soft drink); food has neither
    if (category != ItemCategory::Food && (!volumeMl || !alcohol))
        return false;
    if (volumeMl && *volumeMl <= 0)
        return false;
    if (alcohol && (*alcohol < 0 || *alcohol > 100))
        return false;
    return true;
}

QVariantMap MenuItemData::toVariantMap() const
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("category"), static_cast<int>(category)},
        {QStringLiteral("name"), name},
        {QStringLiteral("price"), ItemData::toVariant(price)},
        {QStringLiteral("volumeMl"), ItemData::toVariant(volumeMl)},
        {QStringLiteral("alcohol"), ItemData::toVariant(alcohol)},
    };
}

namespace ItemData {

std::optional<double> toOptionalDouble(const QVariant &value, bool *ok)
{
    *ok = true;
    if (!value.isValid() || value.isNull())
        return std::nullopt;
    if (value.typeId() == QMetaType::QString && value.toString().trimmed().isEmpty())
        return std::nullopt;
    const double number = value.toDouble(ok);
    if (!*ok)
        return std::nullopt;
    return number;
}

std::optional<int> toOptionalInt(const QVariant &value, bool *ok)
{
    const std::optional<double> number = toOptionalDouble(value, ok);
    if (!number)
        return std::nullopt;
    const bool inRange = *number >= std::numeric_limits<int>::min() && *number <= std::numeric_limits<int>::max();
    if (!inRange || *number != static_cast<int>(*number)) { // e.g. 0.5 is not a valid volume in ml
        *ok = false;
        return std::nullopt;
    }
    return static_cast<int>(*number);
}

} // namespace ItemData

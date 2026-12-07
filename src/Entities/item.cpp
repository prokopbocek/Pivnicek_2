// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "item.h"

#include <QRegularExpression>

#include <algorithm>
#include <cmath>
#include <iterator>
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

MenuItemData MenuItemData::forNewItem(ItemCategory::Value category)
{
    MenuItemData item;
    item.category = category;
    if (category == ItemCategory::Beer) {
        item.volumeMl = 500;
        item.alcohol = 5.0;
    } else if (category == ItemCategory::Drink) {
        item.volumeMl = 40;
        item.alcohol = 40.0;
    } else if (category == ItemCategory::Wine) {
        item.volumeMl = 100;
        item.alcohol = 12.0;
    }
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
    if (!ItemData::isValidCategory(category))
        return false;
    if (name.isEmpty())
        return false;
    if (price && *price < 0)
        return false;
    // Beer, drinks and wine need both values (alcohol 0 for a soft drink); food has neither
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

namespace {

// Accepts both a decimal comma and a decimal point ("4,7", "4.7"), ignores spaces (also "1 234").
// An empty text is "no value". Letters, units, several separators, "inf" or "1e3" are not numbers.
std::optional<double> parseDecimal(const QString &text, bool *ok)
{
    *ok = true;
    QString digits;
    for (const QChar ch : text) {
        if (!ch.isSpace())
            digits.append(ch);
    }
    if (digits.isEmpty())
        return std::nullopt;

    static const QRegularExpression number(QStringLiteral(R"(^[+-]?(\d+([.,]\d*)?|[.,]\d+)$)"));
    if (!number.match(digits).hasMatch()) {
        *ok = false;
        return std::nullopt;
    }
    digits.replace(QLatin1Char(','), QLatin1Char('.'));
    const double value = digits.toDouble(ok);
    return *ok ? std::optional<double>(value) : std::nullopt;
}

} // namespace

SizedName splitSizeWord(const QString &name)
{
    const QString trimmed = name.trimmed();
    SizedName result{trimmed, SizeVariant::None};

    const int wordStart = trimmed.lastIndexOf(QRegularExpression(QStringLiteral(R"(\s)")));
    if (wordStart <= 0)
        return result;
    const QStringView word = QStringView(trimmed).mid(wordStart + 1);
    const auto isWord = [&word](QStringView candidate) { return word.compare(candidate, Qt::CaseInsensitive) == 0; };

    if (std::any_of(std::begin(largeSizeWords), std::end(largeSizeWords), isWord))
        result.size = SizeVariant::Large;
    else if (std::any_of(std::begin(smallSizeWords), std::end(smallSizeWords), isWord))
        result.size = SizeVariant::Small;
    if (result.size != SizeVariant::None)
        result.base = trimmed.left(wordStart).trimmed();
    return result;
}

std::optional<double> toOptionalDouble(const QVariant &value, bool *ok)
{
    *ok = true;
    if (!value.isValid() || value.isNull())
        return std::nullopt;
    if (value.typeId() == QMetaType::QString)
        return parseDecimal(value.toString(), ok);

    const double number = value.toDouble(ok);
    if (!*ok || !std::isfinite(number)) {
        *ok = false;
        return std::nullopt;
    }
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

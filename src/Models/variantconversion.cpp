// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "variantconversion.h"

#include <QRegularExpression>

#include <cmath>
#include <limits>

namespace VariantConversion {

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

QVariantMap toVariantMap(const ItemValues &values, qint64 id)
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("category"), static_cast<int>(values.category)},
        {QStringLiteral("name"), values.name},
        {QStringLiteral("price"), toVariant(values.price)},
        {QStringLiteral("volumeMl"), toVariant(values.volumeMl)},
        {QStringLiteral("alcohol"), toVariant(values.alcohol)},
    };
}

QVariantMap toVariantMap(const Item &item)
{
    return toVariantMap(item, item.id);
}

} // namespace VariantConversion

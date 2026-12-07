// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "item.h"

#include <QRegularExpression>

#include <algorithm>
#include <iterator>

Item Item::defaults()
{
    Item item;
    item.category = ItemCategory::Beer;
    item.name = QStringLiteral("Pilsner Urquell");
    item.volumeMl = 500;
    item.alcohol = 4.7;
    return item;
}

Item Item::forNewItem(ItemCategory::Value category)
{
    Item item;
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

void ItemValues::normalize()
{
    name = name.trimmed();
    if (category == ItemCategory::Food) {
        volumeMl.reset();
        alcohol.reset();
    }
}

bool ItemValues::isValid() const
{
    if (!Category::isValidId(category))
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

namespace ItemData {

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

} // namespace ItemData

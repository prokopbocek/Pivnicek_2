// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "menuitemmodel.h"

#include "database.h"

#include <algorithm>

MenuItemModel::MenuItemModel(Database *database, QObject *parent)
    : QAbstractListModel(parent)
    , m_database(database)
{
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);
    reload();
}

int MenuItemModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant MenuItemModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const MenuItemData &item = m_items.at(index.row());
    switch (role) {
    case IdRole:
        return item.id;
    case CategoryRole:
        return static_cast<int>(item.category);
    case NameRole:
        return item.name;
    case PriceRole:
        return ItemData::toVariant(item.price);
    case VolumeMlRole:
        return ItemData::toVariant(item.volumeMl);
    case AlcoholRole:
        return ItemData::toVariant(item.alcohol);
    default:
        return {};
    }
}

QHash<int, QByteArray> MenuItemModel::roleNames() const
{
    return {
        {IdRole, "itemId"}, // not "id": that is a reserved word in QML delegates
        {CategoryRole, "category"},
        {NameRole, "name"},
        {PriceRole, "price"},
        {VolumeMlRole, "volumeMl"},
        {AlcoholRole, "alcohol"},
    };
}

qint64 MenuItemModel::addItem(int category, const QString &name, const QVariant &price,
                              const QVariant &volumeMl, const QVariant &alcohol)
{
    MenuItemData item;
    if (!makeItem(item, category, name, price, volumeMl, alcohol))
        return -1;

    const qint64 id = m_database->insertMenuItem(item);
    if (id < 0)
        return -1;
    item.id = id;

    const int row = sortedRow(item);
    beginInsertRows({}, row, row);
    m_items.insert(row, item);
    endInsertRows();
    emit countChanged();
    return id;
}

bool MenuItemModel::updateItem(qint64 id, int category, const QString &name, const QVariant &price,
                               const QVariant &volumeMl, const QVariant &alcohol)
{
    const int row = indexOfId(id);
    if (row < 0)
        return false;

    MenuItemData item;
    if (!makeItem(item, category, name, price, volumeMl, alcohol))
        return false;
    item.id = id;
    if (!m_database->updateMenuItem(item))
        return false;

    // The new values may change the position in the sorted list
    const int newRow = sortedRow(item, row);
    if (newRow != row) {
        const int destination = newRow > row ? newRow + 1 : newRow;
        beginMoveRows({}, row, row, {}, destination);
        m_items.move(row, newRow);
        endMoveRows();
    }
    m_items[newRow] = item;
    emit dataChanged(index(newRow), index(newRow));
    return true;
}

bool MenuItemModel::removeItem(qint64 id)
{
    const int row = indexOfId(id);
    if (row < 0 || !m_database->removeMenuItem(id))
        return false;

    beginRemoveRows({}, row, row);
    m_items.removeAt(row);
    endRemoveRows();
    emit countChanged();
    emit itemRemoved(id);
    return true;
}

QVariantMap MenuItemModel::get(int row) const
{
    if (row < 0 || row >= m_items.size())
        return {};
    return m_items.at(row).toVariantMap();
}

QVariantMap MenuItemModel::itemDefaults(int category) const
{
    return MenuItemData::forNewItem(ItemCategory::Value(category)).toVariantMap();
}

int MenuItemModel::indexOfId(qint64 id) const
{
    for (int row = 0; row < m_items.size(); ++row) {
        if (m_items.at(row).id == id)
            return row;
    }
    return -1;
}

void MenuItemModel::reload()
{
    beginResetModel();
    m_items = m_database->menuItems();
    std::sort(m_items.begin(), m_items.end(),
              [this](const MenuItemData &a, const MenuItemData &b) { return lessThan(a, b); });
    endResetModel();
    emit countChanged();
}

bool MenuItemModel::lessThan(const MenuItemData &a, const MenuItemData &b) const
{
    if (a.category != b.category)
        return ItemData::categoryRank(a.category) < ItemData::categoryRank(b.category);
    // The same name in two sizes: the large variant comes first (Q20)
    const ItemData::SizedName sizedA = ItemData::splitSizeWord(a.name);
    const ItemData::SizedName sizedB = ItemData::splitSizeWord(b.name);
    const int byBase = m_collator.compare(sizedA.base, sizedB.base);
    if (byBase != 0)
        return byBase < 0;
    if (sizedA.size != sizedB.size)
        return sizedA.size < sizedB.size; // None, Large, Small
    const int byName = m_collator.compare(a.name, b.name);
    if (byName != 0)
        return byName < 0;
    return a.id < b.id;
}

int MenuItemModel::sortedRow(const MenuItemData &item, int ignoredRow) const
{
    int row = 0;
    for (int i = 0; i < m_items.size(); ++i) {
        if (i != ignoredRow && lessThan(m_items.at(i), item))
            ++row;
    }
    return row;
}

bool MenuItemModel::makeItem(MenuItemData &item, int category, const QString &name, const QVariant &price,
                             const QVariant &volumeMl, const QVariant &alcohol) const
{
    MenuItemData parsed;
    if (parseItem(parsed, category, name, price, volumeMl, alcohol) != 0)
        return false;
    parsed.normalize();
    if (!parsed.isValid())
        return false;
    item = parsed;
    return true;
}

int MenuItemModel::validate(int category, const QString &name, const QVariant &price,
                            const QVariant &volumeMl, const QVariant &alcohol) const
{
    MenuItemData item;
    return parseItem(item, category, name, price, volumeMl, alcohol);
}

int MenuItemModel::parseItem(MenuItemData &item, int category, const QString &name, const QVariant &price,
                             const QVariant &volumeMl, const QVariant &alcohol)
{
    int invalid = 0;

    const bool categoryOk = ItemData::isValidCategory(category);
    if (categoryOk)
        item.category = static_cast<ItemCategory::Value>(category);
    else
        invalid |= CategoryInvalid;

    item.name = name.trimmed();
    if (item.name.isEmpty())
        invalid |= NameInvalid;

    bool ok = false;
    item.price = ItemData::toOptionalDouble(price, &ok);
    if (!ok || (item.price && *item.price < 0))
        invalid |= PriceInvalid;

    // Volume and alcohol are not used for food, so whatever is passed for them is ignored
    if (categoryOk && item.category != ItemCategory::Food) {
        item.volumeMl = ItemData::toOptionalInt(volumeMl, &ok);
        if (!ok || !item.volumeMl || *item.volumeMl <= 0)
            invalid |= VolumeInvalid;

        item.alcohol = ItemData::toOptionalDouble(alcohol, &ok);
        if (!ok || !item.alcohol || *item.alcohol < 0 || *item.alcohol > 100)
            invalid |= AlcoholInvalid;
    }
    return invalid;
}

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "menuitemmodel.h"

#include "repositories.h"
#include "variantconversion.h"

#include <algorithm>

MenuItemModel::MenuItemModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);
    reload();

    RepositoryNotifier *notifier = Repositories::instance().items().notifier();
    connect(notifier, &RepositoryNotifier::added, this, &MenuItemModel::itemAdded);
    connect(notifier, &RepositoryNotifier::changed, this, &MenuItemModel::itemChanged);
    connect(notifier, &RepositoryNotifier::removed, this, &MenuItemModel::itemDeleted);
    connect(notifier, &RepositoryNotifier::reset, this, &MenuItemModel::reload);
}

int MenuItemModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant MenuItemModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const Item &item = m_items.at(index.row());
    switch (role) {
    case IdRole:
        return item.id;
    case CategoryRole:
        return static_cast<int>(item.category);
    case NameRole:
        return item.name;
    case PriceRole:
        return VariantConversion::toVariant(item.price);
    case VolumeMlRole:
        return VariantConversion::toVariant(item.volumeMl);
    case AlcoholRole:
        return VariantConversion::toVariant(item.alcohol);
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
    Item item;
    if (!makeItem(item, category, name, price, volumeMl, alcohol))
        return -1;
    // The model shows the new item when the repository notifies
    return Repositories::instance().items().add(item);
}

bool MenuItemModel::updateItem(qint64 id, int category, const QString &name, const QVariant &price,
                               const QVariant &volumeMl, const QVariant &alcohol)
{
    const int row = indexOfId(id);
    if (row < 0)
        return false;

    Item item;
    if (!makeItem(item, category, name, price, volumeMl, alcohol))
        return false;
    item.id = id;
    return Repositories::instance().items().update(item);
}

bool MenuItemModel::removeItem(qint64 id)
{
    return indexOfId(id) >= 0 && Repositories::instance().items().remove(id);
}

void MenuItemModel::itemAdded(qint64 id)
{
    const std::shared_ptr<const Item> stored = Repositories::instance().items().get(id);
    if (!stored || indexOfId(id) >= 0)
        return;
    const int row = sortedRow(*stored);
    beginInsertRows({}, row, row);
    m_items.insert(row, *stored);
    endInsertRows();
    emit countChanged();
}

void MenuItemModel::itemChanged(qint64 id)
{
    const std::shared_ptr<const Item> stored = Repositories::instance().items().get(id);
    const int row = indexOfId(id);
    if (!stored || row < 0)
        return;

    // The new values may change the position in the sorted list
    const int newRow = sortedRow(*stored, row);
    if (newRow != row) {
        const int destination = newRow > row ? newRow + 1 : newRow;
        beginMoveRows({}, row, row, {}, destination);
        m_items.move(row, newRow);
        endMoveRows();
    }
    m_items[newRow] = *stored;
    emit dataChanged(index(newRow), index(newRow));
}

void MenuItemModel::itemDeleted(qint64 id)
{
    const int row = indexOfId(id);
    if (row < 0)
        return;
    beginRemoveRows({}, row, row);
    m_items.removeAt(row);
    endRemoveRows();
    emit countChanged();
    emit itemRemoved(id);
}

QVariantMap MenuItemModel::get(int row) const
{
    if (row < 0 || row >= m_items.size())
        return {};
    return VariantConversion::toVariantMap(m_items.at(row));
}

QVariantMap MenuItemModel::itemDefaults(int category) const
{
    return VariantConversion::toVariantMap(Item::forNewItem(ItemCategory::Value(category)));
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
    m_items.clear();
    for (const std::shared_ptr<const Item> &item : Repositories::instance().items())
        m_items.append(*item);
    std::sort(m_items.begin(), m_items.end(),
              [this](const Item &a, const Item &b) { return lessThan(a, b); });
    endResetModel();
    emit countChanged();
}

bool MenuItemModel::lessThan(const Item &a, const Item &b) const
{
    if (a.category != b.category)
        return Category::rankOf(a.category) < Category::rankOf(b.category);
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

int MenuItemModel::sortedRow(const Item &item, int ignoredRow) const
{
    int row = 0;
    for (int i = 0; i < m_items.size(); ++i) {
        if (i != ignoredRow && lessThan(m_items.at(i), item))
            ++row;
    }
    return row;
}

bool MenuItemModel::makeItem(Item &item, int category, const QString &name, const QVariant &price,
                             const QVariant &volumeMl, const QVariant &alcohol) const
{
    Item parsed;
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
    Item item;
    return parseItem(item, category, name, price, volumeMl, alcohol);
}

int MenuItemModel::parseItem(Item &item, int category, const QString &name, const QVariant &price,
                             const QVariant &volumeMl, const QVariant &alcohol)
{
    int invalid = 0;

    const bool categoryOk = Category::isValidId(category);
    if (categoryOk)
        item.category = static_cast<ItemCategory::Value>(category);
    else
        invalid |= CategoryInvalid;

    item.name = name.trimmed();
    if (item.name.isEmpty())
        invalid |= NameInvalid;

    bool ok = false;
    item.price = VariantConversion::toOptionalDouble(price, &ok);
    if (!ok || (item.price && *item.price < 0))
        invalid |= PriceInvalid;

    // Volume and alcohol are not used for food, so whatever is passed for them is ignored
    if (categoryOk && item.category != ItemCategory::Food) {
        item.volumeMl = VariantConversion::toOptionalInt(volumeMl, &ok);
        if (!ok || !item.volumeMl || *item.volumeMl <= 0)
            invalid |= VolumeInvalid;

        item.alcohol = VariantConversion::toOptionalDouble(alcohol, &ok);
        if (!ok || !item.alcohol || *item.alcohol < 0 || *item.alcohol > 100)
            invalid |= AlcoholInvalid;
    }
    return invalid;
}

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkeditor.h"

#include "beerrecord.h"
#include "repositories.h"
#include "variantconversion.h"
#include "sessioncontroller.h"

#include <algorithm>
#include <cmath>

CheckEditor::CheckEditor(SessionController *controller, QObject *parent)
    : QAbstractListModel(parent)
    , m_controller(controller)
{
}

int CheckEditor::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant CheckEditor::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_entries.size())
        return {};
    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case CategoryRole:
        return static_cast<int>(entry.item.category);
    case NameRole:
        return entry.item.name;
    case VolumeMlRole:
        return VariantConversion::toVariant(entry.item.volumeMl);
    case AlcoholRole:
        return VariantConversion::toVariant(entry.item.alcohol);
    case CountRole:
        return entry.count;
    case PrimaryRole:
        return index.row() == m_primaryRow;
    default:
        return {};
    }
}

QHash<int, QByteArray> CheckEditor::roleNames() const
{
    return {
        {CategoryRole, "category"},
        {NameRole, "name"},
        {VolumeMlRole, "volumeMl"},
        {AlcoholRole, "alcohol"},
        {CountRole, "count"},
        {PrimaryRole, "primary"},
    };
}

void CheckEditor::setAverageText(const QString &text)
{
    if (text == m_averageText)
        return;
    m_averageText = text;
    emit averageTextChanged();
    emit draftChanged();
}

int CheckEditor::parsedAverage() const
{
    bool ok = false;
    const std::optional<int> minutes = VariantConversion::toOptionalInt(m_averageText, &ok);
    if (!ok || !minutes || *minutes < BeerRecords::minAverageMinutes || *minutes > BeerRecords::maxAverageMinutes)
        return -1;
    return *minutes;
}

bool CheckEditor::averageValid() const
{
    return parsedAverage() >= 0;
}

bool CheckEditor::averageChanged() const
{
    const int minutes = parsedAverage();
    return minutes >= 0 && minutes != m_originalAverage;
}

bool CheckEditor::hasChanges() const
{
    if (averageChanged())
        return true;
    if (m_entries.isEmpty())
        return false;
    // The entries: added, removed (an original entry that is not on the draft) or another primary entry
    if (m_entries.size() != m_original.size() || m_entries.at(m_primaryRow).id != m_originalPrimaryId)
        return true;
    return std::any_of(m_entries.cbegin(), m_entries.cend(), [](const Entry &entry) { return entry.id < 0; });
}

QList<int> CheckEditor::itemIds() const
{
    QList<int> ids;
    for (const Entry &entry : m_entries) {
        if (entry.itemId >= 0)
            ids.append(static_cast<int>(entry.itemId));
    }
    return ids;
}

bool CheckEditor::containsItem(qint64 menuItemId) const
{
    return menuItemId >= 0
        && std::any_of(m_entries.cbegin(), m_entries.cend(),
                       [menuItemId](const Entry &entry) { return entry.itemId == menuItemId; });
}

bool CheckEditor::begin()
{
    if (!m_controller->isBeerCheck())
        return false;

    beginResetModel();
    m_original.clear();
    for (const std::shared_ptr<const Entry> &entry : Repositories::instance().entries().ofCheck(m_controller->checkId()))
        m_original.append(*entry);
    m_entries = m_original;
    m_originalPrimaryId = m_controller->primaryEntryId();
    m_primaryRow = 0;
    for (int row = 0; row < m_entries.size(); ++row) {
        if (m_entries.at(row).id == m_originalPrimaryId)
            m_primaryRow = row;
    }
    endResetModel();

    // The value that drives the glass now, in whole minutes
    m_originalAverage = std::clamp(static_cast<int>(std::lround(m_controller->averageBeerMinutes())),
                                   static_cast<int>(BeerRecords::minAverageMinutes),
                                   static_cast<int>(BeerRecords::maxAverageMinutes));
    m_averageText = QString::number(m_originalAverage);
    emit countChanged();
    emit averageTextChanged();
    emit draftChanged();
    return true;
}

bool CheckEditor::setPrimary(int row)
{
    if (row < 0 || row >= m_entries.size())
        return false;
    if (row == m_primaryRow)
        return true;
    const int previous = m_primaryRow;
    m_primaryRow = row;
    emit dataChanged(index(previous), index(previous), {PrimaryRole});
    emit dataChanged(index(row), index(row), {PrimaryRole});
    emit draftChanged();
    return true;
}

bool CheckEditor::addItem(qint64 menuItemId)
{
    const std::shared_ptr<const Item> item = Repositories::instance().items().get(menuItemId);
    // The rules of the beer check (SPEC.MD 3.8): no food, one entry per item
    if (!item || item->category == ItemCategory::Food || containsItem(menuItemId))
        return false;

    Entry entry = Entry::fromItem(*item);
    entry.checkId = m_controller->checkId();
    const int row = static_cast<int>(m_entries.size());
    beginInsertRows({}, row, row);
    m_entries.append(entry);
    endInsertRows();
    emit countChanged();
    emit draftChanged();
    return true;
}

bool CheckEditor::remove(int row)
{
    if (row < 0 || row >= m_entries.size() || m_entries.size() <= 1)
        return false;

    beginRemoveRows({}, row, row);
    m_entries.removeAt(row);
    // Removing the primary entry makes the first entry the primary one
    if (row == m_primaryRow)
        m_primaryRow = 0;
    else if (row < m_primaryRow)
        --m_primaryRow;
    endRemoveRows();
    emit dataChanged(index(0), index(static_cast<int>(m_entries.size()) - 1), {PrimaryRole});
    emit countChanged();
    emit draftChanged();
    return true;
}

QStringList CheckEditor::changeSummary() const
{
    QStringList lines;
    if (averageChanged())
        lines.append(tr("New average consumption time: %1 min").arg(parsedAverage()));
    for (const Entry &entry : m_entries) {
        if (entry.id < 0)
            lines.append(tr("Add: %1").arg(entry.item.name));
    }
    for (const Entry &original : m_original) {
        const bool kept = std::any_of(m_entries.cbegin(), m_entries.cend(),
                                      [&original](const Entry &entry) { return entry.id == original.id; });
        if (!kept)
            lines.append(tr("Remove: %1").arg(original.item.name));
    }
    if (!m_entries.isEmpty() && m_entries.at(m_primaryRow).id != m_originalPrimaryId)
        lines.append(tr("New primary entry: %1").arg(m_entries.at(m_primaryRow).item.name));
    return lines;
}

bool CheckEditor::apply()
{
    if (!averageValid() || m_entries.isEmpty())
        return false;

    CheckEdit edit;
    if (averageChanged())
        edit.averageMinutes = parsedAverage();
    for (const Entry &original : m_original) {
        const bool kept = std::any_of(m_entries.cbegin(), m_entries.cend(),
                                      [&original](const Entry &entry) { return entry.id == original.id; });
        if (!kept)
            edit.removedEntryIds.append(original.id);
    }
    for (int row = 0; row < m_entries.size(); ++row) {
        const Entry &entry = m_entries.at(row);
        if (entry.id < 0) {
            edit.addedItems.append(entry.asItem());
            if (row == m_primaryRow)
                edit.primaryAddedIndex = static_cast<int>(edit.addedItems.size()) - 1;
        } else if (row == m_primaryRow) {
            edit.primaryEntryId = entry.id;
        }
    }

    if (!hasChanges())
        return true;
    if (!m_controller->applyCheckEdit(edit))
        return false;
    // The draft now equals the check
    return begin();
}

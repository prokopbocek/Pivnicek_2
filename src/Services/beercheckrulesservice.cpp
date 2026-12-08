// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beercheckrulesservice.h"

#include "repositories.h"

#include <QSet>

#include <algorithm>
#include <memory>

namespace {

bool refuse(const char *reason)
{
    qWarning("BeerCheckRulesService: %s", reason);
    return false;
}

// The beer check of the id, null for any other check
std::shared_ptr<const Check> beerCheckOf(Repositories &repositories, qint64 checkId)
{
    const std::shared_ptr<const Check> check = repositories.checks().get(checkId);
    return check && check->type == CheckType::Beer ? check : nullptr;
}

// Joins the transaction that is active, otherwise makes its own; invalid when there is no transaction to write in
class WriteScope
{
public:
    explicit WriteScope(Repositories &repositories)
        : m_transaction(repositories.transaction())
        , m_valid(m_transaction.isActive() || repositories.inTransaction())
    {
    }

    bool isValid() const { return m_valid; }
    // Commits the own transaction (nothing to do for a joined one: its owner commits)
    bool commit() { return m_transaction.isActive() ? m_transaction.commit() : true; }

private:
    Repositories::Transaction m_transaction;
    bool m_valid;
};

// Makes the entry the primary entry of its check
bool setPrimary(Repositories &repositories, qint64 checkId, qint64 entryId)
{
    const std::shared_ptr<const Check> check = repositories.checks().get(checkId);
    if (!check)
        return false;
    if (check->primaryEntryId == entryId)
        return true;
    Check changed = *check;
    changed.primaryEntryId = entryId;
    return repositories.checks().update(changed);
}

// True when another entry of the check than `exceptEntryId` was made from the item
bool itemIsOnCheck(Repositories &repositories, qint64 checkId, qint64 itemId, qint64 exceptEntryId)
{
    // An item that was deleted has no id any more and cannot be compared
    if (itemId < 0)
        return false;
    const QList<EntryRepository::Pointer> entries = repositories.entries().ofCheck(checkId);
    return std::any_of(entries.cbegin(), entries.cend(), [&](const EntryRepository::Pointer &other) {
        return other->itemId == itemId && other->id != exceptEntryId;
    });
}

} // namespace

bool BeerCheckRulesService::acceptsCategory(ItemCategory::Value category)
{
    return category == ItemCategory::Beer || category == ItemCategory::Wine || category == ItemCategory::Drink;
}

bool BeerCheckRulesService::containsItem(const QList<Entry> &entries, qint64 itemId)
{
    return itemId >= 0 && std::any_of(entries.cbegin(), entries.cend(), [itemId](const Entry &entry) { return entry.itemId == itemId; });
}

bool BeerCheckRulesService::canAddItem(const QList<Entry> &entries, const Item &item)
{
    return acceptsCategory(item.category) && !containsItem(entries, item.id);
}

bool BeerCheckRulesService::canRemoveEntry(qsizetype entryCount)
{
    return entryCount > 1;
}

int BeerCheckRulesService::primaryRowAfterRemoval(int primaryRow, int removedRow)
{
    if (removedRow == primaryRow)
        return 0;
    return removedRow < primaryRow ? primaryRow - 1 : primaryRow;
}

qint64 BeerCheckRulesService::addEntry(Repositories &repositories, const Entry &entry)
{
    const std::shared_ptr<const Check> check = beerCheckOf(repositories, entry.checkId);
    if (!check)
        return repositories.entries().add(entry);
    if (!acceptsCategory(entry.item.category)) {
        refuse("A beer check accepts only the categories beer, wine and drink");
        return -1;
    }
    if (itemIsOnCheck(repositories, check->id, entry.itemId, -1)) {
        refuse("The item is on the beer check already");
        return -1;
    }

    WriteScope scope(repositories);
    if (!scope.isValid())
        return -1;
    const qint64 id = repositories.entries().add(entry);
    // The first entry of a beer check is its primary entry
    if (id < 0 || (check->primaryEntryId < 0 && !setPrimary(repositories, check->id, id)))
        return -1;
    return scope.commit() ? id : -1;
}

bool BeerCheckRulesService::updateEntry(Repositories &repositories, const Entry &entry)
{
    const std::shared_ptr<const Entry> stored = repositories.entries().get(entry.id);
    if (!stored)
        return false;
    const std::shared_ptr<const Check> check = beerCheckOf(repositories, stored->checkId);
    if (check && (entry.itemId != stored->itemId || entry.item.category != stored->item.category)) {
        if (!acceptsCategory(entry.item.category))
            return refuse("A beer check accepts only the categories beer, wine and drink");
        if (itemIsOnCheck(repositories, check->id, entry.itemId, entry.id))
            return refuse("The item is on the beer check already");
    }
    return repositories.entries().update(entry);
}

bool BeerCheckRulesService::removeEntry(Repositories &repositories, qint64 entryId)
{
    const std::shared_ptr<const Entry> stored = repositories.entries().get(entryId);
    if (!stored)
        return false;
    const std::shared_ptr<const Check> check = beerCheckOf(repositories, stored->checkId);
    if (!check)
        return repositories.entries().remove(entryId);
    const QList<EntryRepository::Pointer> entries = repositories.entries().ofCheck(check->id);
    if (!canRemoveEntry(entries.size()))
        return refuse("The last entry of a beer check cannot be removed");

    WriteScope scope(repositories);
    if (!scope.isValid())
        return false;
    if (check->primaryEntryId == entryId) {
        // The first of the remaining entries takes over
        const auto next = std::find_if(entries.cbegin(), entries.cend(),
                                       [entryId](const EntryRepository::Pointer &other) { return other->id != entryId; });
        if (!setPrimary(repositories, check->id, (*next)->id))
            return false;
    }
    return repositories.entries().remove(entryId) && scope.commit();
}

bool BeerCheckRulesService::applyChanges(Repositories &repositories, qint64 checkId, const EntryChanges &changes)
{
    const std::shared_ptr<const Check> check = beerCheckOf(repositories, checkId);
    if (!check)
        return refuse("Only a beer check has these rules");

    // The result of the changes: the entries that stay and the new ones
    const QSet<qint64> removed(changes.removedEntryIds.cbegin(), changes.removedEntryIds.cend());
    const QList<EntryRepository::Pointer> current = repositories.entries().ofCheck(checkId);
    QList<Entry> result;
    qsizetype removedCount = 0;
    for (const EntryRepository::Pointer &entry : current) {
        if (removed.contains(entry->id))
            ++removedCount;
        else
            result.append(*entry);
    }
    if (removedCount != removed.size())
        return refuse("An entry that is removed is not on the beer check");

    const qsizetype keptCount = result.size();
    QList<Entry> added;
    for (const Item &item : changes.addedItems) {
        if (!acceptsCategory(item.category))
            return refuse("A beer check accepts only the categories beer, wine and drink");
        Entry entry = Entry::fromItem(item);
        entry.checkId = checkId;
        entry.additionTimes.append(changes.additionTime);
        added.append(entry);
        result.append(entry);
    }
    if (result.isEmpty())
        return refuse("The last entry of a beer check cannot be removed");
    for (qsizetype i = 0; i < result.size(); ++i) {
        if (containsItem(result.mid(i + 1), result.at(i).itemId))
            return refuse("The item is on the beer check already");
    }
    const bool primaryIsAdded = changes.primaryAddedIndex >= 0 && changes.primaryAddedIndex < added.size();
    const bool primaryStays = std::any_of(result.cbegin(), result.cbegin() + keptCount,
                                          [&changes](const Entry &entry) { return entry.id == changes.primaryEntryId; });
    if (!primaryIsAdded && !primaryStays)
        return refuse("The primary entry must be an entry of the beer check after the change");

    WriteScope scope(repositories);
    if (!scope.isValid())
        return false;
    qint64 primary = changes.primaryEntryId;
    for (qsizetype i = 0; i < added.size(); ++i) {
        const qint64 id = repositories.entries().add(added.at(i));
        if (id < 0)
            return false;
        if (i == changes.primaryAddedIndex)
            primary = id;
    }
    // The primary entry is chosen before the removal, so that the removal of the old one does not leave the check without it
    if (!setPrimary(repositories, checkId, primary))
        return false;
    for (const qint64 id : changes.removedEntryIds) {
        if (!repositories.entries().remove(id))
            return false;
    }
    return scope.commit();
}

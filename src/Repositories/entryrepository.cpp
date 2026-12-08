// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "entryrepository.h"

#include "database.h"
#include "databasemapping.h"
#include "databasewritescope.h"

#include <QHash>

#include <algorithm>

void EntryRepository::load(Database &database)
{
    m_database = &database;
    QList<Entry> entries;
    QSqlQuery query = database.prepare(DatabaseMapping::entrySelect() + QStringLiteral(" ORDER BY id"));
    if (database.run(query)) {
        while (query.next())
            entries.append(DatabaseMapping::readEntry(query));

        // The addition times of all the entries in one query (an entry that has none, as migrated data, keeps an empty list)
        QHash<qint64, int> rowOfEntry;
        for (int row = 0; row < entries.size(); ++row)
            rowOfEntry.insert(entries.at(row).id, row);
        QSqlQuery times = database.prepare(DatabaseMapping::entryTimesAllSelect());
        if (database.run(times)) {
            while (times.next()) {
                const auto row = rowOfEntry.constFind(times.value(0).toLongLong());
                if (row != rowOfEntry.cend())
                    entries[*row].additionTimes.append(times.value(1).toLongLong());
            }
        }
    }
    for (Entry &entry : entries)
        showValues(entry);
    setContent(entries);
    emit notifier()->reset();
}

QList<EntryRepository::Pointer> EntryRepository::ofCheck(qint64 checkId) const
{
    QList<Pointer> entries;
    for (const Pointer &entry : *this) {
        if (entry->checkId == checkId)
            entries.append(entry);
    }
    std::stable_sort(entries.begin(), entries.end(), [](const Pointer &a, const Pointer &b) { return a->position < b->position; });
    return entries;
}

void EntryRepository::showValues(Entry &entry) const
{
    if (!m_valueSource)
        return;
    if (const std::optional<ItemValues> values = m_valueSource(entry))
        entry.item = *values;
}

void EntryRepository::followItem(qint64 itemId)
{
    QList<Entry> changed;
    for (const Pointer &entry : *this) {
        if (entry->itemId != itemId)
            continue;
        Entry shown = *entry;
        showValues(shown);
        if (shown.item != entry->item)
            changed.append(shown);
    }
    for (const Entry &entry : std::as_const(changed))
        refresh(entry);
}

bool EntryRepository::freezeOfCheck(qint64 checkId)
{
    for (const Pointer &entry : ofCheck(checkId)) {
        if (!storeUpdate(*entry))
            return false;
    }
    return true;
}

void EntryRepository::discardOfCheck(qint64 checkId)
{
    for (const Pointer &entry : ofCheck(checkId))
        discard(entry->id);
}

void EntryRepository::forgetItem(qint64 itemId)
{
    QList<Entry> changed;
    for (const Pointer &entry : *this) {
        if (entry->itemId == itemId) {
            changed.append(*entry);
            changed.last().itemId = -1;
        }
    }
    for (const Entry &entry : std::as_const(changed))
        refresh(entry);
}

bool EntryRepository::insertTime(qint64 entryId, qint64 time)
{
    QSqlQuery query = m_database->prepare(DatabaseMapping::entryTimeInsert());
    query.addBindValue(entryId);
    query.addBindValue(time);
    return m_database->run(query);
}

bool EntryRepository::removeLastTime(qint64 entryId)
{
    QSqlQuery query = m_database->prepare(DatabaseMapping::entryLastTimeDelete());
    query.addBindValue(entryId);
    return m_database->run(query);
}

qint64 EntryRepository::storeInsert(const Entry &entity)
{
    if (!m_database)
        return -1;
    if (entity.checkId < 0) {
        m_database->fail(QStringLiteral("An entry belongs to a check"));
        return -1;
    }
    DatabaseWriteScope scope(*m_database);
    if (!scope.isValid())
        return -1;
    QSqlQuery insert = m_database->prepare(DatabaseMapping::entryInsert());
    DatabaseMapping::bindEntry(insert, entity);
    const qint64 id = m_database->runInsert(insert);
    if (id < 0)
        return -1;
    for (const qint64 time : entity.additionTimes) {
        if (!insertTime(id, time))
            return -1;
    }
    return scope.commit() ? id : -1;
}

bool EntryRepository::storeUpdate(const Entry &entity)
{
    if (!m_database)
        return false;
    const Pointer stored = get(entity.id);
    if (entity.checkId != stored->checkId)
        return m_database->fail(QStringLiteral("Entry %1 cannot move to another check").arg(entity.id));
    if (entity.count < 0)
        return m_database->fail(QStringLiteral("The counter cannot be negative"));

    DatabaseWriteScope scope(*m_database);
    if (!scope.isValid())
        return false;
    QSqlQuery query = m_database->prepare(DatabaseMapping::entryUpdate());
    DatabaseMapping::bindEntryUpdate(query, entity);
    if (!m_database->runChange(query, QStringLiteral("Check entry %1").arg(entity.id)))
        return false;

    // The additions: the removed tail of the old times is deleted, the new tail is inserted
    const QList<qint64> &before = stored->additionTimes;
    const QList<qint64> &after = entity.additionTimes;
    qsizetype common = 0;
    while (common < before.size() && common < after.size() && before.at(common) == after.at(common))
        ++common;
    for (qsizetype i = before.size(); i > common; --i) {
        if (!removeLastTime(entity.id))
            return false;
    }
    for (qsizetype i = common; i < after.size(); ++i) {
        if (!insertTime(entity.id, after.at(i)))
            return false;
    }
    return scope.commit();
}

bool EntryRepository::storeRemove(qint64 id)
{
    if (!m_database)
        return false;
    DatabaseWriteScope scope(*m_database);
    if (!scope.isValid())
        return false;
    QSqlQuery remove = m_database->prepare(QStringLiteral("DELETE FROM check_entry WHERE id = ?"));
    remove.addBindValue(id);
    if (!m_database->runChange(remove, QStringLiteral("Check entry %1").arg(id)))
        return false;
    return scope.commit();
}

void EntryRepository::prepareUpdated(Entry &entity)
{
    // A copy that was read before the item changed must not bring the old values back
    showValues(entity);
}

void EntryRepository::prepareStored(Entry &entity)
{
    showValues(entity);
    // The database gives the entry the next position of its check
    QSqlQuery query = m_database->prepare(QStringLiteral("SELECT position FROM check_entry WHERE id = ?"));
    query.addBindValue(entity.id);
    if (m_database->run(query) && query.next())
        entity.position = query.value(0).toInt();
}

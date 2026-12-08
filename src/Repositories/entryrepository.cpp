// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "entryrepository.h"

#include "checkrepository.h"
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
    // The rules of the beer check are those of Database::insertCheckEntry
    const qint64 id = m_database->insertCheckEntry(entity.checkId, entity);
    if (id < 0)
        return -1;
    for (const qint64 time : entity.additionTimes) {
        if (m_database->insertEntryRecord(id, time) < 0)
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
    if ((entity.itemId != stored->itemId || entity.item.category != stored->item.category)
        && !m_database->acceptsEntry(m_database->guestCheck(entity.checkId), entity, entity.id))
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
        if (!m_database->removeLastEntryRecord(entity.id))
            return false;
    }
    for (qsizetype i = common; i < after.size(); ++i) {
        if (m_database->insertEntryRecord(entity.id, after.at(i)) < 0)
            return false;
    }
    return scope.commit();
}

bool EntryRepository::storeRemove(qint64 id)
{
    // The rules of the beer check (the last entry stays, the primary entry moves on) are those of Database::removeCheckEntry
    return m_database && m_database->removeCheckEntry(id);
}

void EntryRepository::prepareStored(Entry &entity)
{
    // The database gives the entry the next position of its check
    QSqlQuery query = m_database->prepare(QStringLiteral("SELECT position FROM check_entry WHERE id = ?"));
    query.addBindValue(entity.id);
    if (m_database->run(query) && query.next())
        entity.position = query.value(0).toInt();
}

void EntryRepository::afterChange(const Entry &entity)
{
    if (m_checks)
        m_checks->refreshPrimary(entity.checkId);
}

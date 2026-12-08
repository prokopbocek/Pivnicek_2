// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "optionsrepository.h"

#include "database.h"
#include "databasemapping.h"

#include <QHash>

void OptionsRepository::load(Database &database)
{
    m_database = &database;
    QHash<QString, QString> rows;
    QSqlQuery query = database.prepare(DatabaseMapping::optionsSelect());
    if (database.run(query)) {
        while (query.next())
            rows.insert(query.value(0).toString(), query.value(1).toString());
    }
    setContent(QList<Options>{DatabaseMapping::optionsFromRows(rows)});
    emit notifier()->reset();
}

Options OptionsRepository::current() const
{
    const Pointer options = get(Options::constantId);
    return options ? *options : Options();
}

qint64 OptionsRepository::storeInsert(const Options &entity)
{
    // There is only one Options entity
    if (!m_database || contains(Options::constantId))
        return -1;
    Options stored = entity;
    stored.id = Options::constantId;
    return write(stored) ? Options::constantId : -1;
}

bool OptionsRepository::storeUpdate(const Options &entity)
{
    return m_database && write(entity);
}

bool OptionsRepository::storeRemove(qint64)
{
    return false;
}

bool OptionsRepository::write(const Options &options)
{
    // The rows of one entity are written together: in the transaction that is active, else in one of their own
    const bool ownTransaction = !m_database->inTransaction();
    if (ownTransaction && !m_database->beginTransaction())
        return false;
    const bool ok = [&] {
        const QHash<QString, std::optional<QString>> rows = DatabaseMapping::optionsToRows(options);
        for (auto it = rows.cbegin(); it != rows.cend(); ++it) {
            QSqlQuery query = m_database->prepare(it.value() ? DatabaseMapping::settingWrite()
                                                             : DatabaseMapping::settingRemove());
            query.addBindValue(it.key());
            if (it.value())
                query.addBindValue(*it.value());
            if (!m_database->run(query))
                return false;
        }
        return true;
    }();
    if (!ownTransaction)
        return ok;
    if (!ok) {
        m_database->rollbackTransaction();
        return false;
    }
    return m_database->commitTransaction();
}

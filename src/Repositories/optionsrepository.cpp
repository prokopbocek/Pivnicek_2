// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "optionsrepository.h"

#include "database.h"

void OptionsRepository::load(Database &database)
{
    m_database = &database;
    setContent(QList<Options>{database.options()});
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
    return m_database->setOptions(stored) ? Options::constantId : -1;
}

bool OptionsRepository::storeUpdate(const Options &entity)
{
    return m_database && m_database->setOptions(entity);
}

bool OptionsRepository::storeRemove(qint64)
{
    return false;
}

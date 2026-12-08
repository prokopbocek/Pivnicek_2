// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "irepository.h"
#include "options.h"

class Database;

// The one Options entity (Q51), stored in the `setting` table by DatabaseMapping::optionsToRows. After load() the content is
// exactly that entity (id Options::constantId); it cannot be added a second time or removed, only updated.
class OptionsRepository : public IRepository<Options>
{
public:
    // Reads the settings (replaces the content) and writes through `database` from now on; notifies reset()
    void load(Database &database);

    // A copy of the options (the defaults when the repository has not been loaded)
    Options current() const;

protected:
    qint64 storeInsert(const Options &entity) override;
    bool storeUpdate(const Options &entity) override;
    bool storeRemove(qint64 id) override;

private:
    // Writes the rows of the setting table of the options
    bool write(const Options &options);

    Database *m_database = nullptr;
};

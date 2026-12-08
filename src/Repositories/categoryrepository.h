// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "category.h"
#include "irepository.h"

// The categories (Q52): read-only, filled in code (Category::all()), there is no table. Every write fails.
class CategoryRepository : public IRepository<Category>
{
public:
    CategoryRepository();

    // The category of the enum value (it is always there)
    std::shared_ptr<const Category> of(ItemCategory::Value category) const { return get(category); }

protected:
    qint64 storeInsert(const Category &) override { return -1; }
    bool storeUpdate(const Category &) override { return false; }
    bool storeRemove(qint64) override { return false; }
};

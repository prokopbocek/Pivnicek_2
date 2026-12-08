// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "categoryrepository.h"

CategoryRepository::CategoryRepository()
{
    setContent(Category::all());
}

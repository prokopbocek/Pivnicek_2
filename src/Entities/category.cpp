// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "category.h"

QList<Category> Category::all()
{
    return {of(ItemCategory::Beer), of(ItemCategory::Drink), of(ItemCategory::Wine), of(ItemCategory::Food)};
}

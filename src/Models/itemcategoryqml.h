// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "category.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

// The category values for QML (`ItemCategory.Beer` ...). The entities know no Qt Quick / QML type, so the plain enum
// ItemCategory::Value lives in Entities/category.h and this namespace repeats it for QML under the name ItemCategory.
namespace ItemCategoryQml {
Q_NAMESPACE
QML_NAMED_ELEMENT(ItemCategory)

enum Value {
    Beer = 0,
    Drink = 1,
    Food = 2,
    Wine = 3,
};
Q_ENUM_NS(Value)

static_assert(int(Beer) == int(ItemCategory::Beer) && int(Drink) == int(ItemCategory::Drink)
                  && int(Food) == int(ItemCategory::Food) && int(Wine) == int(ItemCategory::Wine),
              "The QML values must be the stored values of the categories");

} // namespace ItemCategoryQml

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "item.h"

#include <QList>
#include <QString>

class Database;

// The pre-configured menu (MD files/MENU_PRESETS.md): 12 ordinary items that are created once, on the first start.
namespace MenuSeeder {

// Setting key of the "the menu was pre-configured" flag
inline const QString seededSetting() { return QStringLiteral("menu_seeded"); }

// The items for the language ("cs" or "en"; anything else gives English), without a price
QList<MenuItemData> items(const QString &language);

// Inserts the items when the flag is not set, then sets the flag, all in one transaction. A menu that already has
// items (an upgraded Phase 1 installation) is left as it is and only gets the flag, and so does a menu in which the
// user deleted the items. Returns false when the database write failed (nothing is changed then).
bool seed(Database &database, const QString &language);

} // namespace MenuSeeder

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "databasemapping.h"
#include "item.h"

#include <QList>
#include <QString>

// The pre-configured menu (MD files/MENU_PRESETS.md): 14 ordinary items that are created once, on the first start. The
// two wine items were added later, so they have a flag of their own and are created once also in a menu that was
// pre-configured by an earlier version.
namespace MenuSeeder {

// Setting key of the "the menu was pre-configured" flag
inline const QString seededSetting() { return DatabaseMapping::menuSeededKey(); }

// Setting key of the "the wine items were created" flag
inline const QString wineSeededSetting() { return DatabaseMapping::wineSeededKey(); }

// All the items for the language ("cs" or "en"; anything else gives English), without a price
QList<Item> items(const QString &language);

// The two wine items (red and white wine) for the language, without a price
QList<Item> wineItems(const QString &language);

// Inserts the items into the item repository (Repositories::instance()) when the flag is not set, then sets the flag in the
// options, all in one transaction. A menu that already has
// items (an upgraded Phase 1 installation) is left as it is and only gets the flags, and so does a menu in which the
// user deleted the items. A menu that was seeded without the wine items gets the two wine items once (the second
// flag), so deleted wine items do not come back. Returns false when a write failed (nothing is changed).
bool seed(const QString &language);

} // namespace MenuSeeder

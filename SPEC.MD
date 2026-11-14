<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Specification

> Copyright © 2026 Prokop Bocek. Created by Prokop Bocek.

## 1. Overview

**Pivníček 2.0** is an upgraded version of the old Android application *Pivníček*, which is no longer available on
Google Play for modern phones. It is a simple "restaurant check" (tab) that lets the user add beers, drinks and
food, and keep a counter for each of them. Items are configured by the user in a dedicated configuration screen.
The check is persistent and is restored the next time the application starts.

### 1.1 Technology

| Area            | Decision                                                                                  |
|-----------------|-------------------------------------------------------------------------------------------|
| Language        | C++17 (or newer) for logic and data, QML for UI                                           |
| Framework       | Qt 6.12.0 (installed in `C:\Qt\6.12.0`), Qt Quick + Qt Quick Controls 2, Qt SQL, Qt LinguistTools |
| Build system    | CMake (Qt-bundled CMake/Ninja from `C:\Qt\Tools`), `qt_add_executable` + `qt_add_qml_module` |
| Target OS       | Android only (for now)                                                                    |
| Persistence     | SQLite via Qt SQL (`QSQLITE` driver), file stored in `QStandardPaths::AppDataLocation`    |
| Languages       | Czech (default) and English                                                               |

### 1.2 Development environment (already available)

- Qt 6.12.0 Android kits present: `android_x86_64`, `android_arm64_v8a` (also `android_x86`, `android_armv7`).
- Android SDK in `%LOCALAPPDATA%\Android\Sdk` (`C:\Users\proko\AppData\Local\Android\Sdk`): platform `android-37.0`,
  build-tools `36.0.0`/`37.0.0`, NDK `27.2.12479018` and `30.0.16248370`, emulator, platform-tools.
- JDK: `C:\Program Files\Android\Android Studio\jbr` (the JDK bundled with Android Studio, as configured in Qt Creator).
- Emulator image **`Medium_Phone_API_37.0`**, which runs **x86_64**.
- CMake 3.30 and Ninja from `C:\Qt\Tools`; MinGW 13.1 (`C:\Qt\Tools\mingw1310_64`) for desktop unit tests.

> **NDK:** the installed Qt 6.12.0 Android kits were built with NDK **r27c = `27.2.12479018`**, so that NDK is used.
> The other installed NDK (`30.0.16248370`) must not be selected by accident.

### 1.3 Target ABIs

| Purpose                              | ABI           | Qt kit                |
|--------------------------------------|---------------|-----------------------|
| Development / testing on the emulator | `x86_64`      | Android x86_64        |
| Real phones (release)                | `arm64-v8a`   | Android arm64-v8a     |

The CMake project must build correctly for **both** ABIs without any ABI-specific code. A release package (AAB/APK)
must contain `arm64-v8a`; the debug build for the emulator must contain `x86_64`. Optionally a single package can
contain both (Qt for Android supports multi-ABI via `QT_ANDROID_BUILD_ALL_ABIS` / `QT_ANDROID_ABIS`).

### 1.4 Build layout and build script

- **Build trees** (intermediate files) are located in `tmp/<Configuration>-<Toolset>`.
- **Binaries** (the `.apk` / `.aab` packages; `.exe` files for the desktop test toolset) are copied to
  `bin/<Configuration>-<Toolset>`.
- `<Configuration>` is `Debug` or `Release`; `<Toolset>` is the Qt kit directory name, e.g. `android_x86_64`,
  `android_arm64_v8a` or `mingw_64`. Examples: `tmp/Debug-android_x86_64`, `bin/Release-android_arm64_v8a`.
- `tmp/` and `bin/` are in `.gitignore`.
- **`build.ps1`** (PowerShell, in the repository root) configures, builds and packages the project with CMake + Ninja
  and copies the results to `bin/`. All tool locations are parameters whose defaults match the development
  machine: `-QtRoot`, `-QtVersion`, `-QtHostToolset`, `-CMakeExe`, `-NinjaExe`, `-MinGwRoot`, `-AndroidSdk`,
  `-AndroidNdk`, `-JavaHome`. Other switches: `-Configuration`, `-Toolset`, `-Aab`, `-Test`, `-Clean`, `-DryRun`.
  `-Test` (desktop toolsets only) runs the unit tests with ctest after the build:
  `.\build.ps1 -Toolset mingw_64 -Test`.
  The script validates that the tools exist and reports which parameter to change if not.
- **Wrapper scripts** `build-x86_64.ps1` (emulator) and `build-arm64.ps1` (real phones) call `build.ps1` with the
  matching `-Toolset` and pass all other arguments through unchanged.
- **Emulator scripts:** `install-x86_64.ps1` reinstalls `bin/<Configuration>-android_x86_64/*.apk` on the running
  emulator with `adb install -r` (the data of the app is kept; `-Clean` uninstalls first, which deletes the data).
  `run-x86_64.ps1` starts the app (`-Restart` stops it first, `-Logcat` shows its log). Both find the emulator
  automatically (`-Serial` to choose one), take `-AndroidSdk` / `-AdbExe`, and support `-DryRun`.
  Typical cycle: `.\build-x86_64.ps1; .\install-x86_64.ps1; .\run-x86_64.ps1 -Restart`.

```powershell
.\build.ps1                                                       # Debug, android_x86_64 (emulator)
.\build.ps1 -Configuration Release -Toolset android_arm64_v8a -Aab # Release APK + AAB for real phones
.\build-x86_64.ps1                                                # wrapper: Debug, emulator
.\build-arm64.ps1 -Configuration Release -Aab                     # wrapper: Release APK + AAB for phones
.\build.ps1 -QtRoot D:\Qt -AndroidSdk D:\Android\Sdk               # non-default tool locations
```

> Windows blocks unsigned scripts by default; run it as
> `powershell -ExecutionPolicy Bypass -File .\build.ps1 ...` if the execution policy complains.

## 2. Cross-cutting requirements

### 2.1 Localization (Czech and English)

- **Every UI element that contains text must have both a Czech and an English variant.** This covers labels,
  buttons, dialog titles and messages, menu entries, placeholders, validation messages, accessibility text, and
  the category names (Beer / Drinks / Food → Pivo / Nápoje / Jídlo).
- All user-visible strings in QML use `qsTr()`; in C++ use `tr()` / `QT_TR_NOOP`. No hard-coded UI text.
- Translations are kept in Qt `.ts` files (`translations/pivnicek_cs.ts`, `translations/pivnicek_en.ts`) managed
  with `qt_add_translations` and compiled into the application resources. The source strings in the code are
  English; the English `.ts` file therefore repeats the source text (so that no entry stays "unfinished").
  Run the `update_translations` CMake target after adding or changing UI text, then fill in both files.
- **Czech is the default language.** It is used on first start and whenever the system locale is neither Czech nor
  English. (If the system locale is English, English is used.) The default `QLocale` is set to Czech in that case.
- A milestone is not "done" if it adds UI text that is missing from either `.ts` file.
- The application name is **"Pivníček 2.0"** in both languages. The `.ts` files must contain correct Czech
  diacritics (UTF-8 everywhere).
- Numbers are formatted according to the active locale (e.g. Czech decimal comma: `4,7 %`), and decimal input
  must accept both `,` and `.`.

### 2.2 Copyright notice in every file

**Each file in the project must begin with a copyright notice stating that it was created by Prokop Bocek**
(C++ headers/sources, QML, CMake, Markdown, JSON/XML where comments are allowed, scripts, etc.).
Files that cannot contain comments are covered by the `COPYRIGHT` note at the repository root: binary files
(icons, images) and the `translations/*.ts` files (Qt's `lupdate` regenerates them and removes any comment).
SVG files use an XML comment.

C++ / QML / JS:

```cpp
// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.
```

CMake / shell / YAML:

```cmake
# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.
```

XML / SVG / Markdown:

```xml
<!-- Copyright (c) 2026 Prokop Bocek. All rights reserved.
     This file was created by Prokop Bocek. -->
```

### 2.3 Code conventions

- Logic lives in C++ (models, database access); QML is limited to presentation and simple view state.
- C++ types exposed to QML via `QML_ELEMENT` / `qt_add_qml_module`, no manual `qmlRegisterType` unless needed.
- Database access must never block the UI in an observable way (queries are small; a single DB connection owned by
  one object is acceptable, but no SQL from QML).
- All SQL uses prepared statements with bound values.

## 3. Functional specification

### 3.1 Item (menu entry) – "configured item"

| Field       | Beer / Drinks                          | Food            |
|-------------|----------------------------------------|-----------------|
| Category    | `beer` / `drink` / `food` (required)   | `food`          |
| Name        | text, required, non-empty              | text, required  |
| Price       | decimal ≥ 0, **may be empty**          | decimal ≥ 0, may be empty |
| Volume (ml) | integer > 0, **required**             | *not used*      |
| Alcohol (%) | decimal 0–100, **required** (enter 0 for a soft drink) | *not used* |

**Default item** shown when creating a new item: category **Beer**, name **"Pilsner Urquell"**, alcohol **4,7 %**,
volume **500 ml**, price **empty**.

Selecting the *Food* category hides the volume and alcohol fields (and their values are not stored).

### 3.2 Item configuration screen ("Menu Configuration")

- Lists all configured items, grouped or labelled by category icon.
- **Add** an item: choose category (beer / drinks / food), then set name, price, volume and alcohol percentage
  (volume and alcohol not for food). The form is pre-filled with the default item from 3.1.
- **Edit** an existing item (tap on it) with the same form.
- **Delete** a configured item (with confirmation).
- Validation messages are localized (cs/en).

### 3.3 Main screen (the check)

- A vertical list of **check rows**. Each row, left to right:
  1. **"−" button** (very left) – decrements the counter,
  2. **category icon** (beer / drink / food – simple icon, one per category),
  3. **item name** (and, as secondary text, volume / alcohol where applicable),
  4. **counter** (right side),
  5. **"+" button** (very right) – increments the counter.
- Below the last row there is always **one empty row with a big "+" button**. Pressing it:
  - if at least one item is configured → opens a **dialog to choose from the configured items**; the chosen item is
    appended to the check as a **new row** with counter `1`;
  - if nothing is configured → navigates to the **Menu Configuration** screen (and opens the "new item" form
    with the default item).
- **The same configured item can be on the check multiple times.** Choosing an item that is already on the check
  adds another, independent row (with its own counter) instead of changing the existing one.
- **Long-press** on a row opens a dialog "Do you want to remove this item?" (Yes / No). Confirming removes the
  row from the check.
- **"−" stops at 0.** The counter never goes below 0, and a row with counter 0 stays on the check (removal is done
  only by long-press). The "−" button is disabled at 0.
- At the bottom of the screen there is a **"Clear Check"** button. It asks for confirmation and then removes all
  rows from the check.

### 3.4 Toolbar

- A toolbar with a **dropdown menu** opened by the typical schematic ("hamburger", three horizontal lines) icon.
- When expanded it contains the **"Menu Configuration"** entry with a classic **edit (pencil) icon**, which opens
  the configuration screen (3.2).

### 3.5 Persistence

- SQLite database file in `QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)`, created on first run
  (directory created if it does not exist).
- Stores the configured items and the current check (rows and counters).
- Every change (add row, change counter, remove row, clear, item edit) is written immediately, so nothing is lost
  if the app is killed by Android.
- On start the check and the configured items are loaded and displayed.
- Schema is versioned (`PRAGMA user_version`) with a simple migration mechanism for future changes.

Proposed schema (can be refined in Milestone 2):

```sql
CREATE TABLE menu_item (
    id        INTEGER PRIMARY KEY AUTOINCREMENT,
    category  INTEGER NOT NULL,          -- 0 beer, 1 drink, 2 food
    name      TEXT    NOT NULL,
    price     REAL,                      -- NULL = empty
    volume_ml INTEGER,                   -- NULL for food
    alcohol   REAL                       -- percent, NULL for food
);

CREATE TABLE check_entry (
    id        INTEGER PRIMARY KEY AUTOINCREMENT,
    item_id   INTEGER,                   -- reference to menu_item, may become NULL
    category  INTEGER NOT NULL,          -- snapshot of the item at the time of adding
    name      TEXT    NOT NULL,
    price     REAL,
    volume_ml INTEGER,
    alcohol   REAL,
    count     INTEGER NOT NULL DEFAULT 1,
    position  INTEGER NOT NULL           -- row order on the check
);
```

## 4. Architecture (proposed)

```
Pivnicek_2/
├─ CMakeLists.txt
├─ build.ps1                 # build script (see 1.4)
├─ build-x86_64.ps1          # wrapper: emulator build
├─ build-arm64.ps1           # wrapper: real-phone build
├─ install-x86_64.ps1        # reinstall the x86_64 build on the emulator
├─ run-x86_64.ps1            # start the app on the emulator
├─ SPEC.MD
├─ tmp/                      # build trees: tmp/<Configuration>-<Toolset>   (not in git)
├─ bin/                      # results:     bin/<Configuration>-<Toolset>   (not in git)
├─ src/
│  ├─ main.cpp
│  ├─ localization.{h,cpp}   # picks cs/en, installs the translator, switches it when the system language changes
│  ├─ numberformat.{h,cpp}   # locale-aware numbers and "500 ml · 4,7 %" (QML singleton NumberFormat)
│  ├─ haptics.{h,cpp}        # haptic feedback of the long press (QML singleton Haptics, Android only)
│  ├─ database.{h,cpp}       # connection, schema, migrations
│  ├─ menuitemmodel.{h,cpp}  # QAbstractListModel of configured items
│  ├─ checkmodel.{h,cpp}     # QAbstractListModel of check rows
│  └─ item.{h,cpp}           # ItemCategory enum, MenuItemData / CheckEntryData, validation
├─ qml/
│  ├─ Main.qml               # ApplicationWindow, toolbar with menu, Clear Check footer
│  ├─ Icons.qml              # singleton: icon URLs, icon of a category
│  ├─ Style.qml              # singleton: colours the Material style does not choose well
│  ├─ AddButton.qml          # the round amber "+" button
│  ├─ DialogButton.qml       # text button of a dialog (48 dp, readable colour)
│  ├─ CheckPage.qml
│  ├─ CheckRow.qml
│  ├─ ItemPickerDialog.qml   # choose a configured item to add to the check
│  ├─ ItemSummary.qml        # category icon + name + "volume · alcohol" (rows of the check, list, picker)
│  ├─ MenuConfigPage.qml
│  ├─ ItemEditForm.qml
│  └─ ConfirmDialog.qml
├─ android/                  # AndroidManifest.xml (splash theme) and res/ (adaptive launcher icon, splash colours)
├─ resources/icons/          # SVG: beer, drink, food, menu (hamburger), edit, plus, minus, back, delete
├─ translations/             # pivnicek_cs.ts, pivnicek_en.ts
└─ tests/                    # Qt Test: tst_item, tst_numberformat, tst_database, tst_menuitemmodel, tst_checkmodel, tst_translations (desktop only)
```

## 5. Milestones

Each milestone ends in a working, committed state. Every milestone's acceptance criteria also include:
*new files carry the copyright notice (2.2)* and *new UI text exists in Czech and English (2.1)*.

### Milestone 0 – Environment and "Hello Pivníček" *(done)*

- Create the CMake Qt Quick project in `Pivnicek_2`, configured for Qt 6.12.0.
- Verify Qt Creator detects JDK, Android SDK and the correct NDK.
- Configure two kits: `Android x86_64` (emulator) and `Android arm64-v8a` (device).
- Set Android package name `cz.prokopbocek.pivnicek2`, app label `Pivníček 2.0`, min/target SDK
  (min SDK per Qt 6.12 requirement, target = installed platform).
- Make `build.ps1` (section 1.4) work with the real project for both Android toolsets.

**Acceptance:** the empty app starts on `Medium_Phone_API_37.0` (x86_64), and an `arm64-v8a` debug APK builds
successfully (it cannot run on the emulator, but must build and package). Both are produced by
`build.ps1` into `bin/Debug-android_x86_64` and `bin/Debug-android_arm64_v8a`.

### Milestone 1 – Project skeleton, localization and conventions *(done)*

- Folder structure from section 4 (folders are created when their first file is added); `qt_add_qml_module`.
- Translation infrastructure (`qt_add_translations`, `pivnicek_cs.ts`, `pivnicek_en.ts`), loaded at startup with
  Czech as default and fallback (`src/localization.{h,cpp}`).
- Copyright header applied to every file; `COPYRIGHT` note for non-commentable files.
- Application theme (Material style, light/dark follows system, amber accent), window title "Pivníček 2.0".
- `.gitignore` (`tmp/`, `bin/`, `*.user`, Android build output).

**Acceptance:** app shows an application bar and a localized text; switching the device language between
Czech and English changes the text; the default for any other language is Czech. The application name itself
("Pivníček 2.0") is the same in both languages and is intentionally not translated.

*Implementation notes:* the project requires Qt 6.9+ (for the `I18N_*` options of `qt_standard_project_setup`).
`qt_add_translations` must be called with `IMMEDIATE_CALL`: its default deferred form does not quote paths and
fails when the project path contains a space (this project lives in `Qt Projects`).

### Milestone 2 – Data layer (SQLite) and models *(done)*

- `Database` class: opens/creates the DB in `AppDataLocation`, creates the schema, handles `user_version`.
- `MenuItemModel` (CRUD for configured items) and `CheckModel` (add, increment, decrement, remove, clear),
  both `QAbstractListModel`, exposed to QML.
- Immediate write-through to SQLite on every change.
- Qt Test unit tests (run on desktop with a temporary DB path): CRUD, ordering, counter limits, persistence across
  re-open, food items ignoring volume/alcohol.

**Acceptance:** unit tests pass; data written by one model instance is read back by a new instance.

*Implementation notes:*
- Files: `src/item.{h,cpp}` (data structs, validation, `ItemCategory` enum for QML), `src/database.{h,cpp}`,
  `src/menuitemmodel.{h,cpp}`, `src/checkmodel.{h,cpp}`. The database file is `<AppDataLocation>/pivnicek.db`.
- The final schema is the proposal from 3.5 (migration 0 → 1, `PRAGMA user_version = 1`). Migrations are the
  entries of one list in `database.cpp`; never edit an existing one, add a new one.
- The models are created in C++ (`main.cpp`) and handed to `Main.qml` as required properties `menuItemModel` and
  `checkModel` (QML types `MenuItemModel`, `CheckModel`, enum `ItemCategory.Beer/Drink/Food`).
- `MenuItemModel` keeps the items sorted by category, then by name (locale-aware, case-insensitive) and exposes
  `addItem`, `updateItem`, `removeItem`, `get`, `itemDefaults`. Validation (see 3.1) is enforced there: a name,
  price ≥ 0 or empty, and for beer/drinks a volume > 0 and alcohol 0–100.
- `CheckModel` exposes `addMenuItem(id)`, `increment(row)`, `decrement(row)` (stops at 0), `remove(row)`, `clear()`.
  A row is a snapshot of the item, so editing or deleting a configured item does not change the check.
- Unit tests: `tests/tst_*.cpp`, built only for desktop toolsets. Run
  `.\build.ps1 -Toolset mingw_64 -Test`; the details of each test are also written to `tmp/Debug-mingw_64/tst_*.log`.

### Milestone 3 – Main screen (check) UI *(done)*

- `CheckPage` with the list of rows (`−`, category icon, name, counter, `+`) and the trailing empty row with the
  big `+` button.
- Simple SVG icons for beer, drink and food.
- "Clear Check" button at the bottom (with confirmation dialog) and the toolbar with the hamburger drop-down menu
  containing the "Menu Configuration" entry with the edit icon (navigation stub at this point).
- Temporary seed data may be used to review the layout; it is removed at the end of the milestone.

**Acceptance:** the layout works on a phone-sized emulator in portrait and landscape; `+`/`−` change the counter
and the change survives an app restart.

*Implementation notes:*
- Components: `Main.qml` (app bar with the hamburger menu, window footer with "Clear Check"), `CheckPage.qml`
  (a `ListView` whose footer is the empty row with the big "+" button), `CheckRow.qml`, `ConfirmDialog.qml`
  (reusable question dialog), `Icons.qml` (singleton). Icons are in `resources/icons/*.svg`; the category icons
  are coloured, the others are monochrome and tinted by the button.
- A row shows `−`, the category icon, the name, "volume · alcohol" (not for food, formatted for the active
  language, e.g. `500 ml · 4,7 %`), the counter and `+`. `−` is disabled at 0. "Clear Check" is disabled while
  the check is empty and asks for confirmation.
- **Stubs left for later milestones:** the "+" row (Milestone 5), the "Menu Configuration" menu entry
  (Milestone 4) and the long press on a row (`CheckRow.removeRequested`, Milestone 6) are not connected yet.
  Until Milestone 5 there is no way to add rows in the UI.
- The temporary demo data used to review the layout has been removed again.
- Verified on the emulator: portrait and landscape, light and dark theme, Czech and English, counters and
  "Clear" persisted over an app restart.

### Milestone 4 – Menu Configuration screen *(done)*

- `MenuConfigPage` listing configured items, with add / edit / delete.
- `ItemEditForm` with category selector (beer / drinks / food), name, price, volume, alcohol; volume and alcohol
  hidden for food; default item `Pilsner Urquell, 4,7 %, 500 ml, empty price` for new items.
- Input validation, locale-aware decimal input (comma and dot), localized messages.
- Back navigation (toolbar and Android back button).

**Acceptance:** items can be created, edited and deleted; they survive an app restart; food items show no
volume/alcohol fields.

*Implementation notes:*
- Navigation: `Main.qml` holds a `StackView` (check → Menu Configuration → item form). The app bar shows a back
  arrow and the title of the current page; the hamburger menu and the "Clear Check" footer exist only on the check.
  `Main.openMenuConfiguration()` and `Main.openItemEditor(itemId)` (-1 = new item) are the entry points that
  Milestone 5 will use (nothing configured → open the configuration and the new-item form).
- Android back button: handled with `Keys.onBackPressed` on the `StackView`. **The toolbar buttons must keep
  `focusPolicy: Qt.NoFocus`**, otherwise the focus moves out of the `StackView` and Back leaves the app.
- `MenuItemModel.validate(...)` returns the `InvalidField` flags of the wrong values, so the form can show a
  localized message under each field (shown after the first Save, then live). The same rules are applied again
  by `addItem` / `updateItem`. Numbers typed as text accept a decimal comma and a decimal point (`4,7`, `4.7`,
  `1 234`), but not units, several separators or exponents.
- The list rows are tapped to edit; **Delete** is a button on the edit form (with a confirmation dialog).
  Deleting an item does not touch rows already on the check.
- The model roles are named `itemId` / `entryId`, because `id` cannot be used as a delegate property in QML.
- Prices are shown without a currency (no currency is specified); the list does not show the price.
- Contrast: Material draws white text on amber, which is hard to read, so amber buttons use the dark
  `Style.onAccent` colour.
- Verified on the emulator: add / edit (incl. switching to Food) / delete, validation messages, decimal comma,
  persistence over a restart, back button chain, Czech and English, light and dark theme, landscape.

### Milestone 5 – Adding items to the check *(done)*

- Plus-row action: item picker dialog listing configured items (with category icon); selecting adds a row.
- If nothing is configured, the plus row goes to the Menu Configuration screen with the new-item form opened.
- The same item can be added repeatedly; each selection creates a new row (see 3.3).

**Acceptance:** the full flow *empty app → configure "Pilsner Urquell" → add it to the check → raise the counter*
works and is persisted.

*Implementation notes:*
- The "+" row emits `CheckPage.addRequested`; `Main.qml` opens `ItemPickerDialog` when at least one item is
  configured, otherwise it opens Menu Configuration with the new-item form on top of it (back from the form
  returns to the configuration list).
- `ItemPickerDialog` is a modal dialog with the configured items (sorted like in the configuration). It is as high
  as its content and scrolls when the list is long; choosing an item emits `picked(itemId)` and closes it. The
  chosen item is added with `CheckModel.addMenuItem` (counter 1, a new row each time).
- The check scrolls to the new row after adding it.
- **Focus and the Android back button:** when a page that had the keyboard focus is closed (e.g. the form after
  Save), no item has the focus and Back would leave the application. `Main.qml` therefore gives the focus back to
  the `StackView` whenever `activeFocusItem` becomes null.
- The icon/name/details block of an item is the shared `ItemSummary` component.
- Verified on the emulator: empty menu → form, picker, adding the same item repeatedly (independent rows), 9 items in
  the picker, 12 rows with auto-scroll, persistence over a restart, Czech and English.

### Milestone 6 – Removing items and clearing the check *(done)*

- Long-press on a row → "Do you want to remove this item?" dialog (Yes/No); confirmation removes the row.
- "Clear Check" confirmation and action.
- Haptic feedback on long-press (optional, if trivial with Qt on Android).

**Acceptance:** rows can be removed; the check can be cleared; the state is persisted in both cases.

*Implementation notes:*
- `CheckRow` emits `removeRequested` on a long press of the row (not of the `−` / `+` buttons), `CheckPage`
  forwards it with the row index and the item name, and `Main.qml` asks with a `ConfirmDialog`:
  "Do you want to remove "Pilsner Urquell" from the check?" with **Cancel** / **Remove** buttons (the same
  pattern as "Clear Check", instead of Yes / No; the name tells which of several identical rows is meant).
  Confirming calls `CheckModel.remove(row)`.
- "Clear Check" was implemented in Milestone 3 (confirmation dialog, disabled while the check is empty); its
  persistence is covered by the unit tests and was verified on the emulator.
- **Haptic feedback was not implemented:** Qt has no API for it, so it would need JNI code
  (`View.performHapticFeedback`) that cannot be verified on the emulator. It can be added in Milestone 8 if wanted.
- Verified on the emulator: long press asks about the right row (with a counter of 3 among rows with the same
  name), Cancel keeps all rows, Remove deletes only that row, the result survives an app restart.

### Milestone 7 – Localization completion and review *(done)*

- Audit that every visible string, including accessibility labels and validation messages, has Czech and English
  variants; no `unfinished` entries in the `.ts` files.
- Proof-reading of the Czech texts (diacritics, grammar).
- Verification of locale-aware number formatting.

**Acceptance:** with the device set to Czech, English and another language (→ Czech), no text is missing or
untranslated on any screen or dialog.

*Implementation notes:*
- **Audit result:** every user-visible text goes through `qsTr()` (QML) or `tr()` (C++). The only literal was the
  application name, which is now `qsTr("Pivníček 2.0")` with the same text in both `.ts` files (the Android
  launcher label is set in `CMakeLists.txt` and is the same in both languages). Qt's Material controls contain no
  runtime texts, so no Qt translation catalogs have to be bundled. User data (item names such as
  "Pilsner Urquell") is of course not translated.
- **`tests/tst_translations.cpp`** guards this automatically (it is part of `ctest`): both `.ts` files have the
  same messages; none is `unfinished` or empty; `%1` placeholders and line breaks survive; Czech texts differ from
  the English source (except "OK" and the app name) and use Czech quotes „ “; every `qsTr()` / `tr()` text in
  `qml/` and `src/` is in the `.ts` files and no stale entry is left. After changing a text run the
  `update_translations` target, then fill in both files (lupdate pre-fills similar texts as "unfinished" – check
  them and remove the mark).
- **Proof-reading of the Czech texts** is done. Consistent wording: *Smazat* for deleting a configured item
  (permanent), *Odebrat* for removing a row from the check, *Vymazat* for clearing the check, *účet* for the check.
  The accessible name of the hamburger button is "Hlavní nabídka", to distinguish it from *nabídka* (the menu of
  items). Czech units use a non-breaking space (`500 ml`, `4,7 %`).
- **Number formatting** moved from QML to the C++ singleton `NumberFormat` (`src/numberformat.{h,cpp}`), so that
  it is unit-tested (`tst_numberformat`): decimal comma / point by language, no digit grouping, no needless
  zeros, and the edit form shows values with up to 6 decimals, so that editing an item never rounds its stored value
  (an alcohol of `4,75` stays `4,75`; the list shows up to 2 decimals). Typed numbers accept both `,` and `.`.
- Verified on the emulator with the app language set to cs-CZ, en-US and de-DE (→ Czech): all screens, the dialogs,
  `4,75 %` vs `4.75%`, no QML warnings in the log.

### Milestone 8 – Polish *(done)*

- App icon (adaptive icon) and splash screen.
- Edge-to-edge / safe-area handling on modern Android, soft-keyboard behaviour in the form (focus, scrolling;
  in landscape Android shows its full-screen editor for the text fields).
- Touch target sizes (≥ 48 dp), contrast, dark theme check.
- Handling of lifecycle events (app paused / killed) – verify nothing is lost.

**Acceptance:** UI is comfortable on a small phone and on a large phone; no clipped content behind system bars or
the keyboard.

*Implementation notes:*
- **Icon and splash:** `android/res` holds an adaptive launcher icon (the beer mug of `resources/icons/beer.svg` on
  a cream background, with a monochrome variant for the themed icons of Android 13+) and the colours of the
  splash screen. `android/AndroidManifest.xml` is Qt's template plus `android:roundIcon` and the activity theme
  `Theme.Pivnicek` (`res/values*/themes.xml`): on Android 12+ the system splash screen shows the icon on amber
  (light mode) or on the dark surface colour of the app (dark mode). `CMakeLists.txt` sets
  `QT_ANDROID_PACKAGE_SOURCE_DIR` and `QT_ANDROID_APP_ICON`. (Before this the app showed the Android robot.)
- **Safe areas:** the app bar, the "Clear Check" footer, the check list, the configuration list and the form use
  `SafeArea.margins` on all sides, so nothing is drawn under display cutouts, rounded corners or the navigation
  bar; verified with the emulator's "waterfall" cutout (insets on both sides) in portrait and landscape.
- **Touch targets:** everything tappable is at least 48 dp (`Style.touchTarget`): the `−` / `+` buttons, the toolbar
  buttons, the pencil, Save / Delete / Clear Check, the dialog buttons (`DialogButton`); measured through the
  accessibility tree (`uiautomator dump`), which also confirmed that all buttons have accessible names.
- **Contrast:** amber buttons use dark text; the text buttons of dialogs use a dark amber (light mode) / light
  amber (dark mode) instead of the amber of the theme (1.6:1 on white); error text and the Delete button use
  `Style.error` (`#B3261C` / `#F2B8B5`). Both themes were checked on every screen.
- **Soft keyboard:** in portrait the form stays usable with the keyboard open (Save is visible above it, Enter
  goes to the next field). In landscape Android shows its full-screen editor for text fields; Qt has no way to
  switch that off, so this is accepted.
- **Lifecycle:** all data is written to SQLite at once, so nothing is lost when the app is backgrounded or its
  process is killed (verified with `am kill`: the counter was restored). Rotation and a light/dark change at
  run time keep the state. **A change of the system language while the app is running** is now handled:
  `Localization` (an application event filter) installs the other translator, resets the default locale and
  retranslates the QML (`NumberFormat.revision` makes the numbers formatted in C++ update too).
- **Haptic feedback** (open since Milestone 6) is implemented: a long press on a row calls the QML singleton
  `Haptics.longPress()`, which runs `View.performHapticFeedback(LONG_PRESS)` through JNI on the Android UI thread
  (a no-op on other platforms). The call was confirmed in the log ("Haptic feedback performed: 1"); how it feels
  has to be judged on a real phone.

### Milestone 9 – Release build for real phones (arm64-v8a)

- `Android arm64-v8a` kit release build, signed with a release keystore (stored **outside** the repository).
- Produce APK for side-loading and AAB for Google Play; optionally a multi-ABI package.
- Test on a real arm64 device: clean install, upgrade install (the DB must survive an upgrade), data persistence.
- Final check of the copyright notices and the translations.

**Acceptance:** signed `arm64-v8a` package installs and runs on a physical phone, and the whole functional
specification (section 3) is verified on it.

## 6. Assumptions and open questions

The following were not specified and have been decided (confirmed by the author):

1. **Check rows store a snapshot of the item** (name, price, volume, alcohol), so later editing or deleting a
   configured item does not alter an already running check.
2. **The same configured item can appear on the check multiple times** (each selection adds a new row).
3. **"−" stops at 0**; a row is removed only via long-press.
4. **"Clear Check" asks for confirmation** before deleting everything.
5. **Language** follows the system language (Czech or English), otherwise Czech; there is no in-app language
   switch in the first version.
6. **Android package name** `cz.prokopbocek.pivnicek2`.
7. **No totals** (sum of price, total alcohol) are shown in the first version, though the price is stored so
   this can be added later.

## 7. Out of scope (for now)

- iOS and a desktop version of the app (a desktop toolset is used only for unit tests), cloud sync, multiple checks or history, statistics, export, in-app language switch.

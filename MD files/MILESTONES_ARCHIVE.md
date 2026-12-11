<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Milestones archive

> **History only – not needed for everyday work.** The detailed description and the *Implementation Notes* of the finished
> milestones 0–35v2 (Phase 4.2 included), kept as the technical diary of the project. The text uses the names and the behaviour of its time
> ("Menu Configuration", "Clear Check", "−" stops at 0, Czech as the default language…); the **current** behaviour is only in
> `SPEC.MD`. Section numbers (3.x) refer to `SPEC.MD`; question numbers (Q1–Q35) to the decisions of that time (the ones that
> still hold are in `MD files/DECISIONS_RESOLVED.md`, the superseded ones are in the git history of the old `SPEC.MD`).
> Open and future milestones are in `MD files/MILESTONES.md`.

Each milestone ends in a working, committed state. Every milestone's acceptance criteria also include:
*new files carry the copyright notice (2.2)* and *new UI text exists in Czech and English (2.1)*.

> **Milestones 0–8 (Phase 1) are finished and are kept below as the history of the implementation.** Their text
> uses the names and the behaviour of that time ("Menu Configuration", "Clear Check", "−" stops at 0, Czech as the
> default language…). Where Phase 2 changes something, section 3 describes the **current** behaviour and the
> milestone that changes it (9–20) is listed in *Implementation plan for Phase 2* after them.

## Milestone 0 – Environment and "Hello Pivníček" *(done)*

- Create the CMake Qt Quick project in `Pivnicek_2`, configured for Qt 6.12.0.
- Verify Qt Creator detects JDK, Android SDK and the correct NDK.
- Configure two kits: `Android x86_64` (emulator) and `Android arm64-v8a` (device).
- Set Android package name `cz.prokopbocek.pivnicek2`, app label `Pivníček 2.0`, min/target SDK
  (min SDK per Qt 6.12 requirement, target = installed platform).
- Make `Build_scripts/build.ps1` (section 1.4) work with the real project for both Android toolsets.

**Acceptance:** the empty app starts on `Medium_Phone_API_37.0` (x86_64), and an `arm64-v8a` debug APK builds
successfully (it cannot run on the emulator, but must build and package). Both are produced by
`Build_scripts/build.ps1` into `bin/Debug-android_x86_64` and `bin/Debug-android_arm64_v8a`.

## Milestone 1 – Project skeleton, localization and conventions *(done)*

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

## Milestone 2 – Data layer (SQLite) and models *(done)*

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
  `.\Build_scripts\build.ps1 -Toolset mingw_64 -Test`; the details of each test are also written to `tmp/Debug-mingw_64/tst_*.log`.

## Milestone 3 – Main screen (check) UI *(done)*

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

## Milestone 4 – Menu Configuration screen *(done)*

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

## Milestone 5 – Adding items to the check *(done)*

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

## Milestone 6 – Removing items and clearing the check *(done)*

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

## Milestone 7 – Localization completion and review *(done)*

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

## Milestone 8 – Polish *(done)*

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

---

**Implementation plan for Phase 2 (milestones 9–19; the release, formerly 20, is milestone 36)**

**Milestones 0–19 are done.** The release (the former milestone 20) is the **last milestone, 36**. Phase 3 (milestones 21–30) follows the Phase 2 plan below; its overview is
in *Implementation plan for Phase 3* after milestone 19. Every milestone follows the rules of the
previous ones: copyright header in new files (2.2); all new texts in Czech and English (2.1, guarded by
`tst_translations`); unit tests for the logic and a check on the emulator; both ABIs build; **all tests of earlier
milestones keep passing** (a test that encodes a changed behaviour is changed in the milestone that changes it).

## Overview and order

| # | Milestone | Size | Needs (questions) | Depends on |
|---|-----------|------|-------------------|------------|
| 9  | Licence compliance groundwork (package contents, licence texts, audit) *(done)* | M | Q18 (terms) | – |
| 10 | Terminology and the changed behaviour of the check screen *(done)* | M | Q4, Q5, Q6, Q7 | – |
| 11 | Pre-configured menu *(done)* | S | Q2, Q3 | – |
| 12 | Main menu and settings screen (theme, language) *(done)* | M | Q1, Q8 | 10 |
| 13 | About screen *(done)* | M | Q18 | 9, 12 |
| 14 | Data model: guests, sessions, checks *(done)* | L | Q17 | 11 |
| 15 | Session life cycle on the check screen *(done)* | M | Q9, Q10, Q11 | 10, 14 |
| 16 | Guest dialog *(done)* | S | Q14 | 12, 14 |
| 17 | Sessions screen (closed sessions) *(done)* | M | Q13 | 15 |
| 18 | Beer check *(done)* | L | Q12, Q15 | 15, 16 |
| 19 | Phase 2 polish and verification *(done)* | M | – | 18 |
| 20 → 36 | Release for real phones (the former milestone 9); **moved to the end, after the Phase 3 follow-up** (Q27): see milestone 36 | M | Q16, Q27 | 9, 13, 19, 35 |

Milestones 9, 10 and 11 are independent and can be done in any order. After milestone 13 the application has
all the "Phase 1.1" changes (licence, terminology, pre-configured menu, settings, About) and could be released
(question Q16); milestones 14–19 add the guest / session / beer check functionality.
Size: S ≈ one session of work, M ≈ two, L ≈ three or more.

## Milestone 9 – Licence compliance groundwork *(done)*

Goal: the package contains only LGPL Qt modules, the licence texts exist as files, and a breach is detected
automatically (2.5).

- **CMake:** `qt_import_plugins(pivnicek EXCLUDE_BY_TYPE qmltooling)` for every configuration except Debug (the
  fix verified in 2.5.1 rule 3). Debug builds keep the tooling plugins for debugging in Qt Creator.
- **Manifest:** remove the permissions the application does not need (`INTERNET`, `ACCESS_NETWORK_STATE`,
  `WRITE_EXTERNAL_STORAGE`) with `tools:node="remove"`; check that the merged manifest of the package has none and
  that the application still works.
- **`LICENSES/`:** `LGPL-3.0.txt` and `GPL-3.0.txt` (the official texts from `https://www.gnu.org/licenses/`),
  `FREEWARE.txt` (Czech and English terms of 3.6, confirmed by the author), and
  `THIRD_PARTY_NOTICES.txt` produced by `tools/generate-notices.ps1` from the Qt SBOM files of the used modules
  (qtbase, qtdeclarative, qtsvg) plus the LLVM libc++ notice. `COPYRIGHT` mentions the folder.
- **Audit tools:** `tools/qt-module-allowlist.txt` (the list of rule 1 in machine-readable form);
  `tools/check-apk-libraries.ps1` (opens an `.apk` / `.aab`, lists `libQt6*.so`, fails on anything not on the
  allow-list or on `Quick3D` / `qmldbg`, and on any permission); `.\Build_scripts\build.ps1 -CheckLicenses` runs it on the package
  it has just built.
- **Test `tst_licensing`:** the Qt components in all `CMakeLists.txt` files are on the allow-list; the allow-list
  check itself rejects `Charts`, `Quick3D`, `QuickTimeline`, `NetworkAuth`; the licence texts exist and are not empty.

**Acceptance:** Release APKs for `x86_64` and `arm64-v8a` pass the audit; the Debug APK **fails** it (negative test);
no GPL-only Qt library and no permission is in a Release package; `tst_licensing` passes (also demonstrated to fail
when a forbidden component is added); the application still starts and works.

*Implementation notes (done):*
- **Package contents:** `CMakeLists.txt` calls `qt_import_plugins(pivnicek EXCLUDE_BY_TYPE qmltooling)` unless the
  build type is Debug. The Release packages have 64 native libraries, no `qmldbg_*` plugin and no
  `libQt6Quick3DUtils`; the Debug package has 78 and fails the audit with 14 findings (13 `qmldbg` plugins and
  `libQt6Quick3DUtils`), which is the intended negative test. **Debug packages must never be distributed.**
- **Permissions:** `android/AndroidManifest.xml` removes `INTERNET`, `ACCESS_NETWORK_STATE` and
  `WRITE_EXTERNAL_STORAGE` with `tools:node="remove"`. The only permission left in the package is
  `<package>.DYNAMIC_RECEIVER_NOT_EXPORTED_PERMISSION`, which is declared by a library of the Android toolkit
  and is on the allow-list of the audit.
- **`LICENSES/`:** `LGPL-3.0.txt` and `GPL-3.0.txt` are the unchanged official texts from `gnu.org`;
  `FREEWARE.txt` holds the terms of 3.6 in English and Czech (**confirmed by the author, Q18**);
  `THIRD_PARTY_NOTICES.txt` was generated by `tools/generate-notices.ps1` (51 components, 26 licence texts, 100 KB,
  from the SBOM files of qtbase, qtdeclarative and qtsvg, plus the LLVM libc++ notice). Run the script again when the
  Qt version or the list of the Qt modules changes. The licence texts it downloads are cached in
  `tools/.spdx-cache/` (not in git). `COPYRIGHT` mentions the folder.
- **Audit:** `tools/qt-module-allowlist.txt` has the line types `component`, `library`, `permission` and `deny` (a deny
  entry always wins); `tools/check-apk-libraries.ps1 -Package <.apk/.aab>` lists the libraries of the package (and, for
  an `.apk`, its permissions with `aapt2`) and fails on a library or a permission that is not allowed.
  **`.\Build_scripts\build.ps1 -CheckLicenses`** (Android toolsets) runs it on the packages that were just built:
  `.\Build_scripts\build.ps1 -Configuration Release -Toolset android_arm64_v8a -Aab -CheckLicenses`.
- **`tests/tst_licensing.cpp`** (part of `ctest`): the Qt components of every `CMakeLists.txt` (`find_package`
  `COMPONENTS` and `Qt6::<name>` targets, also over several lines) are on the allow-list; no QML `import` and no C++
  `#include` names a denied module; the check rejects Charts, ChartsQml, Quick3D(+Utils, RuntimeRender),
  QuickTimeline, NetworkAuth, DataVisualization, VirtualKeyboard, Designer, QmlLint and Multimedia, and a deny
  entry beats a (wrongly added) allow entry; the four texts of `LICENSES/` exist and are not empty and the LGPL / GPL
  texts start with their titles. Demonstrated: adding `Charts` to the `find_package` of `CMakeLists.txt` makes the
  test fail.
- **Verified:** the Release packages for `arm64-v8a` (APK + AAB) and `x86_64` pass the audit; the Release `x86_64`
  APK (signed with the debug key for the test) installs and starts on the emulator with the previous data and
  requests no permission; all 7 desktop tests pass.
- Note for running `Build_scripts/build.ps1` from a shell that has no `PATHEXT` / `ComSpec` (e.g. some automation tools): Windows
  PowerShell then cannot start native programs and reports an empty exit code; set both variables.
## Milestone 10 – Terminology and the changed behaviour of the check screen *(done)*

Goal: the changes listed under *Changes to current behavior* in the Phase 2 document (3.2, 3.3).

- **Renames** (2.4): QML files `CheckPage` → `CheckScreen`, `CheckRow` → `EntryRow`, `MenuConfigPage` →
  `MenuConfigurationScreen`, `ItemEditForm` → `ItemConfigurationDialog`; the UI texts and the accessible names use
  the terms; the translations are updated (`tst_translations` keeps them consistent).
- **Main menu entry "Menu"** (the same text in Czech and English, edit icon); the menu configuration screen is titled
  "Menu".
- **"Go to check"** button on the menu configuration screen (pops the navigation to the check screen).
- **New entries start with counter 1** *(milestone 34, 3.17 point 8; milestone 10 had 0)*. `CheckModel::addMenuItem` creates an
  entry with `count 1`; the database accepts 0 ("−" at 1 gives 0).
- **"−" on an entry with counter 0 removes the entry** (no confirmation, question Q7): `CheckModel::decrement`
  removes the row at 0; the unit tests `counterStopsAtZeroAndRowStays` etc. are rewritten for the new rule.
- **Back from the item configuration dialog goes to the check screen** (toolbar arrow and Android back); Save /
  Delete return to the menu configuration screen (question Q6). The navigation of `Main.qml` is reorganised for it.
- **No scrolling bounce:** `boundsBehavior: Flickable.StopAtBounds` and `interactive` only when the content is
  higher than the view, on the check screen (question Q4).
- The text of milestones 0–8 stays as history; section 3 is the current behaviour.

**Tests:** `tst_checkmodel` (entry starts at 1 *(milestone 34; 0 in milestone 10)*; "−" at 0 removes; "−" above 0 decrements; persistence); on the
emulator: all navigation paths, no overscroll with few entries, scrolling still works with many entries.

**Acceptance:** the behaviour of 3.2 and 3.3 verified on the emulator in Czech and English; all earlier tests pass.

*Implementation notes (done):*
- **Renames** (`git mv`, `CMakeLists.txt` `QML_FILES` and the translation contexts updated): `CheckPage` →
  `CheckScreen`, `CheckRow` → `EntryRow`, `MenuConfigPage` → `MenuConfigurationScreen`, `ItemEditForm` →
  `ItemConfigurationDialog`. No new C++ / `QML_ELEMENT` types.
- **Texts:** the title of the menu configuration screen and the main menu entry are "Menu" (Czech: "Menu"); the
  accessible name of the hamburger button is now "Main menu" / "Hlavní nabídka"; new text "Go to check" /
  "Přejít na účet"; the delete message of the item configuration dialog says "Entries already on the check stay
  there." (`tst_translations` allows "Menu" to be the same in Czech).
- **Check model:** `CheckModel::addMenuItem` creates an entry with counter 0 *(counter 1 since milestone 34)*; `decrement` removes the entry at 0
  (no confirmation, Q7); the "−" button is always enabled. `tst_checkmodel` rewritten for the new rules
  (`newEntryStartsWithCounterZero`, `decrementAtZeroRemovesTheEntry`, persistence); all 7 desktop tests pass.
- **Navigation (`Main.qml`):** `goBack()` is used by the toolbar arrow and the Android back button; a page with
  `backGoesToCheck` (the item configuration dialog) pops to the check screen, other pages one level; Save / Delete
  pop one level; "Go to check" (a footer of the menu configuration screen) pops to the check screen.
  `CheckScreen`: `boundsBehavior: StopAtBounds`, `interactive` only when the content is higher than the view.
  Verified on the emulator (English): menu → dialog → back → check; Save → menu screen; "Go to check"; new entry
  at 0; "−" at 0 removes it; no bounce with few entries; 12 entries scroll. Czech texts are guarded by
  `tst_translations` (not looked at on the emulator).

## Milestone 11 – Pre-configured menu *(done)*

- **Migration to schema version 2:** table `setting (key, value)`.
- **`MenuSeeder`** inserts the 12 items of 3.1 when the application starts **for the first time**, i.e. when the
  setting `menu_seeded` is not set; it then sets the flag (so deleted items do not come back). An existing
  Phase 1 installation that already has items is left as it is and gets the flag (question Q3 decides the names).
- The names are taken in the language active at the first start (question Q3); the beer "Pilsner Urquell" is spelled
  correctly (question Q2).
- The item picker, the beer selection (milestone 18) and the menu configuration screen show the seeded items like any
  other.

**Tests:** `tst_menuseeder` – fresh database: 12 items with the right category / volume / alcohol; second start: no
duplicates; after deleting an item and restarting it stays deleted; an upgraded Phase 1 database keeps its items and
is not seeded; schema migration 1 → 2 keeps the old data.

**Acceptance:** a fresh install shows the 12 items in the menu configuration screen and in the item picker; an upgrade
install does not change the existing menu.

*Implementation notes (done):*
- **Files:** new `src/menuseeder.{h,cpp}` (namespace `MenuSeeder`: `items(language)`, `seed(database, language)`; no
  `QML_ELEMENT` type) and `tests/tst_menuseeder.cpp`; `Database` got migration 1 → 2 (table `setting`),
  `setting()` / `setSetting()` and `beginTransaction()` / `commitTransaction()` / `rollbackTransaction()`;
  `Localization::language()` ("cs" / "en") tells `main.cpp` the language of the first start; `main.cpp` seeds before
  the models are created.
- **`CMakeLists.txt` / `tests/CMakeLists.txt`:** `menuseeder.{h,cpp}` added to `PIVNICEK_CORE_SOURCES`; `tst_menuseeder`
  registered. No new UI text, so the `.ts` files are unchanged (the item names are data, not translated).
- **Rule:** if the setting `menu_seeded` is not set, the 12 items are inserted in one transaction (only when the menu is
  empty) and the flag is set; otherwise nothing happens. An upgraded Phase 1 database with items just gets the flag;
  deleted items (even all of them) do not come back. Czech names when the first start is in Czech, otherwise the English
  names of 3.1; prices stay empty.
- **Verified:** all 8 desktop tests pass (`tst_menuseeder`: 9 cases, including a Phase 1 fixture database);
  Debug APKs build for `x86_64` and `arm64-v8a`; on the emulator an upgrade install kept its 1 item (log: "1 configured
  item(s)"), and a clean install showed the 12 items (English names) in the Menu screen.

## Milestone 12 – Main menu and settings screen *(done)*

- **`AppSettings`** (stored in `setting`): `theme` (system / light / dark) and `language` (system / cs / en).
- **Language rule (3.5, 2.1):** `resolveLanguage(systemLanguage, setting)` is a pure function: *setting cs / en wins;
  system → Czech if the system language is Czech, English otherwise.* `Localization` uses it at start and when the
  system language or the setting changes at run time (the machinery of milestone 8 stays). **This replaces the
  Phase 1 rule** (question Q1) and its tests / documentation (milestones 1 and 7).
- **Theme:** `Style.dark` and `Material.theme` follow the effective theme (setting or system); the application bar
  colours, dialogs and the splash colours keep working (milestone 8).
- **Settings screen** (3.5) with two choice lists; **main menu entry "Settings"** (gear icon).

**Tests:** `tst_settings` – `resolveLanguage` for system languages cs, cs_CZ, sk, en_US, de, empty, with and without
an override; persistence of both settings; unknown stored values fall back to *system*. Emulator: the language and
theme change at once and are remembered after a restart; with the system set to Czech / English / German.

**Acceptance:** Czech system → Czech; English or other system → English; overrides win and persist; theme override
works in light and dark.

*Implementation notes (done):*
- **Files:** new `src/appsettings.{h,cpp}` (`QML_ELEMENT` `AppSettings`, uncreatable, created in `main.cpp` and handed to
  `Main.qml` as the required property `appSettings`; properties `theme` "system" / "light" / "dark" and `language`
  "system" / "cs" / "en", stored in the `setting` table; static `resolveLanguage(systemLanguage, setting)`),
  `qml/SettingsScreen.qml`, `resources/icons/settings.svg` (own gear icon), `tests/tst_settings.cpp`; changed
  `localization.{h,cpp}` (`setSettings()`; `apply()` uses `resolveLanguage` and runs again when the setting changes),
  `main.cpp` (opens the database first, then settings → language, theme, seeder), `Main.qml` (main menu entry
  "Settings", `Material.theme` from `Style.dark`), `Icons.qml`.
- **`CMakeLists.txt` / `tests/CMakeLists.txt`:** `appsettings.{h,cpp}` in `PIVNICEK_CORE_SOURCES`, `SettingsScreen.qml` and
  the `settings` icon added, `tst_settings` registered; `.ts` files updated (Czech: Nastavení, Motiv, Jazyk, Podle systému,
  Světlý, Tmavý); `tst_translations` allows "Čeština" and "English" to be the same in both languages.
- **Rules:** Czech only when the system language is Czech (`cs`, `cs_CZ`), English for everything else (also an empty
  system language); "cs" / "en" override it; an unknown stored value means *system*. The default `QLocale` follows the
  language (Czech, the system English locale, or `en_US` on a non-English system). The theme is an override of the
  system colour scheme (`QStyleHints::setColorScheme`, `Unknown` gives it back to the system), so `Qt.styleHints`,
  `Style.dark`, the Material theme and the app bar follow it and a change of the system theme still works for *system*.
- **Verified:** 9 desktop tests pass (`tst_settings`: 24 rows of `resolveLanguage`, persistence, unknown values);
  Debug APKs build for `x86_64` and `arm64-v8a`; on the emulator (English system) Settings opens from the main menu,
  Dark and Čeština apply at once (the app bar and all texts change), both survive a restart, and *System default* returns
  to the light / English look. *Not tried on the emulator:* a Czech or German system language (covered by the unit tests
  of `resolveLanguage`).

## Milestone 13 – About screen *(done)*

- **`AboutScreen`** (3.6): name, version, copyright, freeware terms (Czech / English), data note, "Built with Qt"
  with the addresses of 2.5.1 rule 5 (tappable: `Qt.openUrlExternally`, which needs no permission), expandable full
  texts of the LGPLv3 and GPLv3, expandable third-party notices.
- The texts of `LICENSES/` are compiled into the resources (a CMake step) so they cannot be missing from the package.
- The version comes from the project version (`CMakeLists.txt`) and Qt's version from `qVersion()`; the "Built with
  Qt" text is therefore always right.
- **Main menu entry "About"** (info icon).

**Tests:** the bundled texts are not empty and the LGPL text starts with "GNU LESSER GENERAL PUBLIC LICENSE"
(extension of `tst_licensing`); the displayed Qt version equals the version of the kit. Emulator: portrait,
landscape, dark theme, the very long texts scroll smoothly, links open the browser, Czech and English.

**Acceptance:** everything of rule 4 in 2.5.1 is on the screen; the full licence texts can be read to the end.

*Implementation notes (done):*
- **Files:** new `src/aboutinfo.{h,cpp}` (`QML_ELEMENT` / `QML_SINGLETON` `AboutInfo`: `appVersion`, `qtVersion` = `qVersion()`, the three Qt addresses built from the Qt version, `documentBlocks(Document)`, `freewareTerms()`; it joins the lines of the LGPL / GPL paragraphs, which the official texts wrap at 80 columns, and cuts every text into pieces of about 3000 characters, one QML label each, so that the long texts stay fast), `qml/AboutScreen.qml` (expandable sections created only when opened; the addresses open with `Qt.openUrlExternally`, no permission), `resources/icons/{info,expand,collapse}.svg`, `tests/tst_aboutinfo.cpp`; changed `Main.qml` (main menu entry "About" with the info icon, `openAbout()`), `Icons.qml`, `tst_licensing.cpp`, both `.ts` files.
- **`CMakeLists.txt`:** the four files of `LICENSES/` are resources of the QML module (`qrc:/qt/qml/Pivnicek/licenses/<file>`, list `PIVNICEK_LICENSE_FILES`); `PIVNICEK_VERSION` is defined from the project version for the application and the tests; `aboutinfo.{h,cpp}` in `PIVNICEK_CORE_SOURCES`; `tst_aboutinfo` registered in `tests/CMakeLists.txt`. The *DRAFT* line was removed from `LICENSES/FREEWARE.txt` (the terms are confirmed, Q18); the About screen reads the Czech or English part of that file, so the terms exist only once. `lupdate` prints harmless "unterminated character" warnings for the `.txt` resources.
- **Tests:** `tst_aboutinfo` (10 desktop tests in all pass): the Qt version equals the kit, the application version equals `project(... VERSION)`, the addresses name the version, all three texts are not empty, the LGPL / GPL start with their titles, the paragraphs are joined, the notices keep their lists, the freeware terms in both languages and by locale; `tst_licensing.licenseTextsAreBundled` checks that `CMakeLists.txt` bundles all four files. `all_qmllint` reports nothing for `AboutScreen.qml`.
- **Verified on the emulator (Debug, `x86_64`; `arm64-v8a` also builds):** every item of rule 4 in 2.5.1 is on the screen in English and Czech; the LGPL was read to its end, the GPL and the notices open and scroll; a Qt address opens the browser. *Not tried:* landscape and dark theme of this screen, and a real phone.

*Checkpoint: after milestone 13 a release (milestone 36) of "Phase 1.1" is possible.*

## Milestone 14 – Data model: guests, sessions, checks *(done)*

Goal: the persistent model of 2.4 / 3.7 and the upgrade of existing data, **without changing the visible behaviour**
yet.

- **Migration to schema version 3** (3.10): tables `guest`, `session`, `guest_check`; `check_entry.check_id`.
  **Upgrade of Phase 1 data:** the existing entries become the entries of the standard check of one active session
  (named by the date of the upgrade) of the one implicit guest; with no entries the application starts with a
  session in the new session state (question Q17).
- **C++ classes** `Guest`, `Session` (with the state machine *new → active → closed* and the rules of 2.4: the
  new session has one guest and one check of type *unknown*; starting it sets date, default name `yyyy-mm-dd` and
  the check type), `GuestCheck`; `Database` functions for them; the current session is loaded at start and
  `CheckModel` works on the entries of the current check.
- Cascades: deleting a session deletes its check and entries; deleting a menu item keeps the snapshot (as now).

**Tests:** `tst_session` – the state machine (including forbidden transitions); creating a new session after closing
one; default name and date; migration from a version-2 fixture database with and without entries; cascade delete;
the "last beer of the guest" query (needed in milestone 18) returns nothing / the last beer / nothing when its item
was deleted.

**Acceptance:** the application behaves exactly as after milestone 13 (the standard check works on the new tables);
data of an upgraded installation is intact.

*Implementation notes (done):*
- **Files:** new `src/guest.{h,cpp}` (`Guest`, gender enum, `defaultName(language)`: "Host" / "Guest"), `src/session.{h,cpp}` (`Session` with `SessionState` and the state machine `start()` / `close()`, forbidden transitions return false), `src/guestcheck.{h,cpp}` (`GuestCheck`, `CheckType`; a beer check keeps the beer as a snapshot and `beerCount`), `tests/tst_session.cpp` (28 cases); changed `database.{h,cpp}` (migration 2 → 3, CRUD of guests / sessions / checks, `currentSession()`, `currentCheck()`, `lastBeer(guestId)`), `checkmodel.{h,cpp}`. No `QML_ELEMENT` types.
- **Schema v3:** tables `guest`, `session`, `guest_check` and `check_entry.check_id` (cascade) as in 3.10; `guest_check.menu_item_id` has `ON DELETE SET NULL`, so a deleted item keeps its snapshot and `lastBeer` returns nothing. The data upgrade is C++, not SQL: `Database::ensureCurrentSession()` (called by `open()`; joins an open transaction, so milestone 15 can close and create in one) creates the implicit guest and, when no session is open, a *New* session with one *Unknown* check; entries without a check (Phase 1) become the standard check of an *Active* session named by the date of the upgrade (Q17). The guest name is created once, in the resolved language.
- **API change:** `checkEntries`, `insertCheckEntry` and `clearCheck` of `Database` take the check id; `CheckModel` shows the entries of one check (the current one at start, `setCheckId()` switches, which milestone 15 uses). The visible behaviour is unchanged, "Clear Check" included. `tst_database`, `tst_checkmodel`, `tst_menuseeder` were adapted to the new signatures; `CMakeLists.txt` and `tests/CMakeLists.txt` list the new files and `tst_session`.
- **Verified:** all 11 desktop tests pass; Debug APKs build for `x86_64` and `arm64-v8a`; on the emulator an upgrade install (v2 database with 2 entries) became an active standard-check session `2026-11-15` with both entries intact, a v2 database without entries gave a *New* session, and `+` writes to the new tables.

## Milestone 15 – Session life cycle on the check screen *(done)*

- **`NewSessionView`:** in the *new session* state the check screen shows the title "New session" and **two big
  icons** (beer check, standard check) with captions (3.7); a new icon for the standard check is drawn.
- **Starting a session:** choosing *Standard check* starts it (date, name, type) and shows the standard check of 3.3;
  choosing *Beer check* starts it and opens the beer selection (milestone 18; until then a placeholder "coming
  soon" is not acceptable, so the beer choice is **hidden or disabled** until milestone 18).
- **The name of the session is the title** of the check screen while the session is active.
- **"New session" replaces "Clear Check":** confirmation (question Q10), closes the session, creates a new session in
  the new session state; hidden in the new session state. The `Clear Check` texts and tests are removed / replaced.
- Question Q11 (how the name of the active session can be changed) is answered here.

**Tests:** extension of `tst_session`; emulator: the full cycle new → standard check → new session → new → … ; the
state survives a restart and a process kill in every state; the title in Czech / English.

**Acceptance:** 3.7 verified; nothing is lost when a session is closed.

*Implementation notes (done):*
- **Files:** new `src/sessioncontroller.{h,cpp}` (`QML_ELEMENT` `SessionController`, uncreatable, created in `main.cpp` and handed to `Main.qml` as the required property `sessionController`; properties `started` / `name`, `startStandardCheck()`, `newSession()`; each change is one transaction and switches `CheckModel::setCheckId()` to the check of the new current session), `qml/NewSessionView.qml`, `qml/CheckTypeButton.qml`, `resources/icons/receipt.svg` (own icon of the standard check); changed `Main.qml` (title = session name or "New session", the two views on the check screen, footer "New session" with the confirmation, shown only while the session is active), `Icons.qml`, both `.ts` files, `tst_session.cpp`.
- **`CMakeLists.txt`:** `sessioncontroller.{h,cpp}` in `PIVNICEK_CORE_SOURCES`, the two new QML files in `QML_FILES`, icon `receipt`. "Clear Check" is gone: `CheckModel::clear()`, `Database::clearCheck()`, their tests and the Clear texts of the `.ts` files were removed.
- **Decisions:** the beer check icon is shown but disabled (`NewSessionView.beerCheckAvailable`, to be switched on in milestone 18, which also adds the beer choice to the controller). Q11 stays as decided: the name is changed by tapping the title, which needs the session dialog of milestone 17, so milestone 15 has no rename yet.
- **Verified:** all 11 desktop tests pass (`tst_session` has 5 new cases: new state, start, the full cycle three times with nothing lost, state after a restart in the New and Active state, failed transitions); Debug APKs build for `x86_64` and `arm64-v8a`; on the emulator (Czech) an upgraded active session closed through the confirmation into the new session screen, the standard check started with the date as the title, and both states survived a process kill. *Not tried:* English, landscape, dark theme, the beer icon on a real phone. `qmllint` reports nothing for the new files (old files still have their earlier warnings).

## Milestone 16 – Guest dialog *(done)*

- **`GuestDialog`** (3.9) opened from the main menu entry "Guest"; fields name, age, gender, weight with validation
  (rules of 3.9 / question Q14), decimal comma and point accepted, saved to the guest of the current session.
- Number parsing reuses the code of the item configuration dialog (`ItemData` parsing); validation messages are
  localized.

**Tests:** `tst_guest` – validation (age 0 / 121 / text, weight 0 / 501, empty optional fields), persistence,
the implicit default name. Emulator: edit, restart, language change.

**Acceptance:** guest data can be edited and survives a restart; invalid values are rejected with a message.

*Implementation notes (done):*
- **Files:** new `src/guesteditor.{h,cpp}` (`QML_ELEMENT` `GuestEditor`, uncreatable, created in `main.cpp` and handed to `Main.qml` as the required property `guestEditor`; `guest()`, `validate()` / `save()` with the `InvalidField` flags, `parse()` reusing `ItemData::toOptionalInt` / `toOptionalDouble`), `qml/GuestDialog.qml`, `resources/icons/guest.svg`, `tests/tst_guest.cpp`; changed `Main.qml` (main menu entry "Guest" / "Host" with the person icon, `openGuest()`; Save pops back to the check screen), `Icons.qml`, both `.ts` files.
- **`CMakeLists.txt` / `tests/CMakeLists.txt`:** `guesteditor.{h,cpp}` in `PIVNICEK_CORE_SOURCES`, `GuestDialog.qml` in `QML_FILES`, icon `guest`; `tst_guest` registered. Rules as in 3.9: only the name is required, age 1–120, weight 1–500 kg (comma or point), gender 0–3; the guest saved is the one of the current session.
- **Verified:** all 12 desktop tests pass (`tst_guest`: 35 cases incl. persistence across reopen and across a closed session); Debug APKs build for `x86_64` and `arm64-v8a`; `qmllint` reports nothing for `GuestDialog.qml`. On the emulator (Czech) the menu entry opens the dialog, age 150 shows the localized error, valid values save, and they are still there after the process was killed and restarted. *Not tried:* English, landscape, dark theme.

## Milestone 17 – Sessions screen (closed sessions) *(done)*

- **`SessionModel`** of the closed sessions (newest first) with a summary of each; **`SessionsScreen`** (list) and
  **`SessionDialog`** (edit name, date with a date picker, address; delete with a confirmation); main menu entry
  "Sessions".
- Empty state text; the summary text for both check types, localized with correct plurals (a Czech plural form is
  needed: "1 pivo", "2 piva", "5 piv").

**Tests:** `tst_sessionmodel` – ordering, summary, edit, delete (cascade), an active session is not listed.
Emulator: close several sessions, edit, delete, restart.

**Acceptance:** 3.9 verified; deleting a session removes its data.

*Implementation notes (done):*
- **Files:** new `src/sessionmodel.{h,cpp}` (`QML_ELEMENT` `SessionModel`, uncreatable, created in `main.cpp` and handed to `Main.qml` as the required property `sessionModel`; roles incl. `beerCheck` / `count` / `beerName`, `validate()` / `updateSession()` / `removeSession()` / `entries()`, sorted by date then id, newest first), `qml/SessionsScreen.qml`, `qml/SessionDialog.qml`, `qml/DatePickerDialog.qml` (a `MonthGrid` calendar), `tests/tst_sessionmodel.cpp` (16 cases); changed `database.{h,cpp}` (`closedSessions()`, `checkEntryCount()`), `sessioncontroller.{h,cpp}` (signal `sessionClosed`, which reloads the model), `Main.qml` (menu entry "Sessions" / "Posezení", the two screens), both `.ts` files.
- **`CMakeLists.txt` / `tests/CMakeLists.txt`:** `sessionmodel.{h,cpp}` in `PIVNICEK_CORE_SOURCES`, the three QML files in `QML_FILES`; `tst_sessionmodel` registered. `tst_translations` now reads plural forms (`numerus`), accepts `qsTr("%n …", "", n)` and checks that Czech has 3 and English 2 non-empty forms.
- **Decisions:** the summary text is made in QML (so it follows a language change): a beer check "12 × name" (or "%n beer(s)" when no beer was chosen), a standard check "%n entry(ies)" = the number of entries (rows), Czech "1 položka / 2 položky / 5 položek"; the session dialog also shows the check read-only (Q13). The date is passed to C++ as `yyyy-mm-dd` text; the name must not be empty, the address may be. Editing the date re-sorts the list.
- **Verified:** all 13 desktop tests pass; `qmllint` reports nothing for the three new files; Debug APKs build for `x86_64` and `arm64-v8a`; on the emulator (Czech) a session was closed and appeared in the list, the dialog showed its entries, the calendar changed the date (the row moved down), the address appeared in the row, the deletion with confirmation survived a process kill. *Not tried:* English, dark theme, landscape, a beer check (it exists only after milestone 18; covered by the unit tests), 200 sessions on a device.

## Milestone 18 – Beer check *(done)*

The largest milestone; developed in four steps, each tested before the next one.

1. **Beer selection and default** (3.8 rule 1): `BeerSelectionDialog` (beers only); default = last beer of the guest
   in a beer check, else the first beer of the menu; no beer in the menu → the menu configuration screen.
2. **Beer check screen:** beer name / volume / alcohol, big counter, tally area; the counter is stored in
   `guest_check.beer_count` at once.
3. **The marks:** five hand-drawn SVGs `resources/marks/mark1..5.svg` (drawn for the application, own copyright);
   `BeerMarks` gives the shape of mark *n* of check *c* deterministically (a hash, avoiding two equal neighbours) and
   the **mark size: 2 cm = 20 mm × `Screen.pixelDensity` ÷ device pixel ratio**; `TallyMarks` lays the marks out in
   rows and wraps them.
4. **The gesture** (3.8 rule 4): `SwipeRecogniser` (pure C++, fed with touch points and timestamps; thresholds are
   constants) and a QML handler that draws the finger's line, adds the mark and increments the counter; haptic tick
   (optional). Open points of question Q12 (undo, overflow, a "+" button for accessibility) are implemented as decided.

**Tests:** `tst_swiperecogniser` – down yes; up, left, right, short, slow-and-diagonal, starting on a button no;
`tst_beermarks` – the shape is deterministic, all five shapes occur over many marks, the size is 2 cm at several
densities; `tst_session` – the beer check persists. Emulator: `adb shell input swipe` down gestures create marks; the
picture is identical after a restart; 100+ marks stay readable and fast.

**Acceptance:** 3.8 verified on the emulator (and, in milestone 36, on a phone: whether 2 cm and the gesture
"feel" right has to be judged on a real device).

*Implementation notes (done):*
- **Files:** new `src/swiperecogniser.{h,cpp}`, `src/beermarks.{h,cpp}`, `src/beermodel.{h,cpp}` (the beers of the menu + the default beer), `qml/BeerSelectionDialog.qml`, `qml/BeerCheckView.qml`, `qml/TallyMarks.qml`, `resources/marks/mark1..5.svg`, `tests/tst_swiperecogniser.cpp`, `tests/tst_beermarks.cpp`; changed `sessioncontroller.{h,cpp}` (`startBeerCheck()`, `addBeer()`, `removeLastBeer()`, beer properties), `database.{h,cpp}` (`setBeerCount()`), `haptics.{h,cpp}` (`tick()`), `Main.qml`, `NewSessionView.qml` (the beer icon is enabled), `main.cpp`, both `.ts` files, `tst_session.cpp` (7 new cases).
- **`CMakeLists.txt` / `tests/CMakeLists.txt`:** the three C++ pairs in `PIVNICEK_CORE_SOURCES`, the three QML files in `QML_FILES`, the marks as resources (`qrc:/qt/qml/Pivnicek/marks/mark<n>.svg`); `tst_swiperecogniser` and `tst_beermarks` registered. New `QML_ELEMENT` types: `SwipeRecogniser` (creatable), `BeerMarks` (singleton), `BeerModel` (uncreatable, created in `main.cpp` and handed to `Main.qml` as `beerModel`).
- **Decisions:** the beer selection is a radio list with *Cancel* / *Start* (the default is preselected); the swipe must also end within 2 s (`SwipeRecogniser::maxDurationMs`); the finger stroke is drawn as a straight line from the start to the current point and fades out after a counted swipe; the tally sheet is "paper" (the same in both themes) with every other row shifted by half a mark, and, when the sheet is full, all marks are scaled down together (see the second fix below; originally the rows came closer and the marks overlapped). **Deviation from the formula of 3.8:** `Screen.pixelDensity` of Qt 6.12 is already per device-independent pixel (emulator: 420 dpi, ratio 2.625, value 6.29), so the 2 cm are `20 mm × Screen.pixelDensity` without dividing by the device pixel ratio (`BeerMarks::markLength`); the recogniser's centimetre is `pixelDensity × 10`.
- **Verified:** all 15 desktop tests pass; Debug APKs build for `x86_64` and `arm64-v8a`; `qmllint` reports nothing for the new files (`Main.qml` has only its earlier warnings). On the emulator (Czech): the beer icon opens the selection with the first beer preselected, `adb shell input swipe` down gestures count (up, sideways and short swipes do not), the picture and the counter are identical after a process kill, the long press on the counter asks and takes the last beer back, 106 marks are drawn without delay (but they merge into streaks, the counter stays the readable value), and the closed beer session shows "105 × Pilsner Urquell Small" in the Sessions list. *Not tried:* English, dark theme, landscape, TalkBack, the haptic tick and the feel of 2 cm / the gesture on a real phone (milestone 36), a swipe interrupted by a process kill.

*Fix after milestone 18 – a strict gesture (3.8 rule 4):*
- **Problem:** the line of the finger was drawn from the first touch in any direction, and a beer was counted also for gestures
  with several fingers. A first attempt (a second `PointHandler` that only reported "extra finger") made it worse: handlers
  of one parent are served in the opposite order of their declaration, so the "extra" handler got the first finger and a
  plain swipe was cancelled.
- **Fix (`BeerCheckView.qml` only; `SwipeRecogniser` is as in milestone 18):** nothing is drawn during the touch. Two **equal**
  passive `PointHandler`s share the touch points (a second finger goes to the other handler; it does not matter which
  handler gets which finger) and call `fingerDown` / `fingerMoved` / `fingerUp`. The view counts the fingers: a second
  finger cancels the recogniser and sets `multiTouch`, which stays until the last finger is lifted. When the last finger is
  lifted and the touch was a single-finger one that `SwipeRecogniser.release()` accepts, the line is shown from the press
  to the release position, fades out (250 ms) and only then `countBeer()` adds the beer and the mark (`commitBeer()`;
  an earlier next touch commits it at once).
- **Tests:** the thresholds stay covered by `tst_swiperecogniser` (up, sideways, diagonal beyond 30°, short, slow, started on a
  button: nothing). The finger counting is QML and **was not verified on a device**: `adb shell input` cannot make a
  multi-touch gesture. To try by hand (two fingers, or Ctrl + mouse on the emulator): a one-finger swipe down shows the line
  and counts; a two-finger swipe, a pinch, a finger added mid-swipe, a finger added after one was lifted: nothing; a one-finger
  swipe afterwards works again.

*Second fix after milestone 18 – tally overflow and the mouse wheel:*
- **Overflow:** with many marks the rows were pressed together (down to 12 % of the mark length) and the marks overlapped into streaks.
  `TallyMarks.qml` now keeps the distance of the rows at 1.15 × the mark length and, when the marks do not fit, **scales every mark
  down by the same factor** (`fitScale()`, a bisection; the scale is 1 while everything fits). The marks are rendered once at the
  full size and scaled by the scene graph, so the sheet shrinks smoothly without re-rendering the SVGs. Checked on the emulator with
  180 marks: all of them visible, in 10 rows, no overlap.
- **Mouse wheel:** the emulator (and a connected mouse) sends wheel events, which the `PointHandler`s took for touches and counted
  beers, contrary to 3.8 rule 4. Both handlers of `BeerCheckView.qml` now have `acceptedDevices: PointerDevice.TouchScreen`, and
  `fingerUp()` ignores a release with no finger down. **Not verified:** a wheel could not be produced on the emulator (neither
  `adb shell input mouse scroll` nor a synthesised wheel reached the app), so the cause is deduced from the Qt event handling, not
  reproduced; touch swipes still count (down: yes, up: no) on the emulator. Please try the wheel by hand.

## Milestone 19 – Phase 2 polish and verification *(done)*

- Landscape, dark theme and display cutouts for every new screen; touch targets ≥ 48 dp; contrast (milestone 8
  rules); accessibility: names for the two big icons, the tally marks (read as "12 beers"), the alternative to the
  gesture.
- Life cycle: killing the process in every session state and in the middle of a swipe; language / theme change at run
  time on every new screen.
- Performance: a check with 500 marks; the sessions list with 200 closed sessions.
- **Upgrade test:** install the Phase 1 build (milestone 8 package), create data, install the new build over it,
  verify that nothing is lost (the milestone 14 migration on a real database).
- Review of all translations (`tst_translations` is green; Czech proof-reading of the new texts); a regression run
  of the acceptance criteria of milestones 3–8 as changed by this document.

**Acceptance:** a written checklist of the whole of section 3 passes on the emulator in both languages and themes.

*Implementation notes (done):*
- **Files:** new `ACCEPTANCE.MD` (the written checklist of section 3 with the result of every line, what was not tried and the known limits); changed `qml/BeerCheckView.qml` (landscape layout: beer and counter left, tally right; the sheet carries the accessible name "N beers", the counter is ignored by a screen reader; `point: var` instead of the unknown type `handlerPoint`), `TallyMarks.qml`, `SessionsScreen.qml` (a row is one accessible button with the press action; before, a screen reader got three labels and no tap), `BeerSelectionDialog.qml` and `ItemPickerDialog.qml` (the same for their rows; `ItemSummary.readable`; `pragma ComponentBehavior: Bound` in the picker), `ItemSummary.qml`, `DatePickerDialog.qml` (scrolls and has no title in landscape, 48 dp rows and columns, every day is an accessible button with its long date); tests `tst_session.cpp` (500 beers), `tst_sessionmodel.cpp` (200 sessions), `tst_beermarks.cpp` (500 marks).
- **`CMakeLists.txt` / `tests/CMakeLists.txt`:** unchanged (no new files in the QML module, no new test executable); no new `QML_ELEMENT` types; no new texts, so the `.ts` files are unchanged (`tst_translations` green; the Czech texts of Phase 2 were proof-read, nothing to correct).
- **Decisions:** the date picker dialog is as wide as 7 × 48 dp + 8 dp (the largest that fits a 360 dp phone) so that a day is 48 dp wide; in landscape a calendar of 6 rows cannot be 48 dp high and fit, so it scrolls. The beer lost when the process is killed during the 250 ms fade of a counted swipe is accepted (see `ACCEPTANCE.MD`). Taking a beer back stays a long press (Q12); it has no alternative for a screen reader.
- **Verified:** all 15 desktop tests pass; Debug APKs build for `x86_64` and `arm64_v8a`; `qmllint` reports nothing new (29 warnings, all in files of Phase 1). Emulator: landscape, dark theme, English and Czech, language change at run time, kills in every session state and in the middle of a swipe, 500 marks, 200 closed sessions, and **the upgrade test** (the milestone 8 package built from its commit, data created, this build installed over it: items and check entries survived, the session was named by the date). *Not tried* (needs a real phone, milestone 36): the feel of 2 cm and of the gesture, the haptic tick, a multi-touch swipe and the mouse wheel (`adb shell input` cannot make them), TalkBack itself (only the accessibility tree was read).

## Milestone 20 – Release for real phones *(moved: it is now the last milestone, 36, after the Phase 3 follow-up)*

The release was postponed twice (Q27, and again by the Phase 3 follow-up): see **milestone 36** at the end of section 5.


---

**Implementation plan for Phase 3 (milestones 21–30)**

Source: `Docs/3.0_Pivnicek_phase_3.txt`; the requirements are merged into sections 2.4, 3.11–3.16 and the schema of 3.10.
The rules of Phase 2 apply unchanged: copyright header in new files (2.2); new texts in Czech and English (2.1, guarded by
`tst_translations`); unit tests for the logic and a check on the emulator; both ABIs build; all earlier tests keep
passing; the licence rules of 2.5 hold (a new Android permission is added to the audit allow-list in milestone 29).
Schema changes are new migrations, never edits of old ones (3.10); each one is tested with a fixture database of the
previous version.

| # | Milestone | Size | Needs (questions) | Depends on |
|---|-----------|------|-------------------|------------|
| 21 | Empty sessions are not saved; big before small; haptic feedback of the drawn beer | S | Q19, Q20 | 19 |
| 22 | Selection mode and *Clear all* in the Sessions screen | M | Q21 | 17 |
| 23 | Locations (screen, dialog, menu entry, terminology) | M | Q21 | 22 |
| 24 | Choosing the location when a session starts | S | Q21 | 15, 23 |
| 25 | Guest dialog: pre-filled, new fields, new ranges | M | Q22 | 16 |
| 26 | Beer records, beer history, average beer consumption time | L | Q23, Q25 | 18, 25 |
| 27 | Beer check entry area and the animated glass | M | Q12 | 26 |
| 28 | Alcohol concentration and sober time estimate | M | Q24 | 25, 27 |
| 29 | Reminders of a missed beer (alarms, Java receiver, notification) | L | Q26 | 26 |
| 30 | Phase 3 polish and verification | M | – | 21–29 |

The milestones 21, 22 and 25 are independent of each other; 23 → 24 and 26 → 27 → 28 follow each other. **The release
(former milestone 20, now 36) is postponed until after the Phase 3 follow-up (31–35)** (decided, Q27).

## Milestone 21 – Empty sessions, item order, haptic feedback of the drawn beer *(done)*

Goal: the three small changes of 3.11 (points 1, 4, 5).

- **Empty session (3.11.1):** `SessionController::newSession()` checks whether the current check has no entry (standard
  check: no row; beer check: `beer_count` 0). If so it **deletes** the session and its check (cascade) instead of closing it,
  and creates the new session in the *new session* state in the same transaction; `sessionClosed` is not emitted (nothing
  new in the list). The confirmation texts stay.
- **Order of the sizes (3.11.4):** `MenuItemModel::lessThan` uses the rule of Q20 (category, name without a trailing size word,
  large before small, rest of the name); the size words *Velký / Velká / Large* and *Malý / Malá / Small* are constants
  in `item.{h,cpp}`. `BeerModel` (the filter) inherits the order; the default beer is the first one in the new order.
- **Haptics (3.11.5):** `Haptics.tick()` is replaced by a clearer constant (`CONFIRM`, with `KEYBOARD_TAP` before Android 11)
  and is called at the moment the swipe is accepted (`BeerCheckView` when the line appears), not when the beer is committed.

**Tests:** `tst_session` – a new session with an empty standard check / beer check is deleted (no closed session appears,
ids do not pile up), one with a single entry / beer is closed as before; `tst_menuitemmodel` – "Pilsner Urquell Velký"
before "Malý" and "… Large" before "… Small", other names unchanged, three variants of one name; the seeded menu in
both languages. Emulator: New session on an empty check does not create a row in Sessions; the order in the menu, the
picker and the beer selection. The haptic click is judged on a real phone (milestone 30).

**Acceptance:** 3.11 points 1, 4, 5 verified in Czech and English; all earlier tests pass.

*Implementation Notes:*
- **Files:** `src/sessioncontroller.{h,cpp}` (`newSession()` deletes an empty session instead of closing it, one transaction, no `sessionClosed`; `entryCount()`), `src/item.{h,cpp}` (size-word constants, `ItemData::splitSizeWord()`), `src/menuitemmodel.cpp` (`lessThan` – Q20), `src/haptics.{h,cpp}` (`tick()` → `confirm()`: `CONFIRM`, `KEYBOARD_TAP` before Android 11), `qml/BeerCheckView.qml` (the click comes when the swipe is accepted and at the "+" button).
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types.
- **Tests:** `tst_session`, `tst_menuitemmodel`, `tst_menuseeder`, `tst_item`, `tst_sessionmodel` extended; all 15 desktop tests pass.
- **Verified in the milestone 22 session:** the desktop tests and, on the emulator, that *New session* on a beer check without a beer leaves the Sessions list empty. *Not tried:* the haptic click (a real phone, milestone 30).

## Milestone 22 – Selection mode and *Clear all* in the Sessions screen *(done)*

Goal: 3.11 points 2 and 3, built as a reusable mechanism (milestone 23 uses it again).

- **Shared QML components:** `SelectionBar` (the cancel / select all / trash bin icons at the top right of the application bar, and
  the title "Selected: N") and `SelectableRow` (a row with a long press and a checkbox on the right); the selection itself
  (a set of ids and the "all selected" rule) is C++ in the models, so it is tested: `SessionModel` gets
  `selected` roles, `toggle(row)`, `selectAll()` (selects all, or deselects all when all are selected), `clearSelection()`,
  `selectedCount`, `removeSelected()` and `removeAll()`.
- **Sessions screen:** the long press starts the mode with the pressed row selected; taps toggle; cancel / back leave it;
  select all and the trash bin work as in 3.11.3; the trash bin and *Clear all* ask for a confirmation with the number of
  sessions (Czech plural forms); *Clear all* is a button at the bottom (hidden while empty and while selecting).
- New icons (own drawings): cancel, select all, trash bin. The Android back button leaves the selection mode first
  (`Main.goBack()`).
- Accessibility: a row announces "selected / not selected"; the long press has an accessible action.

**Tests:** `tst_sessionmodel` – long press selection state, toggle, select all (all → none), delete selected (cascade),
remove all, selection cleared after a deletion and when leaving; 200 sessions. Emulator: the whole flow in Czech and English,
back leaves the mode, a restart leaves no selection, dark theme, landscape.

**Acceptance:** 3.11.2 and 3.11.3 verified for the Sessions screen.

*Implementation Notes:*
- **Files:** `src/sessionmodel.{h,cpp}` (role `selected`, properties `selectedCount` / `allSelected`, `toggle()`, `selectAll()`, `clearSelection()`, `removeSelected()`, `removeAll()` – one transaction, the selection is a set of session ids and survives re-sorting), `qml/SessionsScreen.qml`, `qml/Main.qml` (the `SelectionBar` in the application bar, `goBack()` leaves the selection mode first), `qml/Icons.qml`, `translations/*.ts`, `tests/tst_sessionmodel.cpp` (11 new tests, 200 sessions).
- **`CMakeLists.txt`:** `qml/SelectionPage.qml`, `qml/SelectionBar.qml`, `qml/SelectableRow.qml` in the QML module; icons `cancel` and `selectall` (own drawings; the trash bin is the existing `delete.svg`). No new `QML_ELEMENT` types.
- **Shared mechanism for milestone 23:** `SelectionPage` (the base page: `selecting`, `selectedCount`, `allSelected`, `selectAllRequested` / `deleteRequested`, `cancelSelection()`, the title "Selected: N"), `SelectionBar` (three icons), `SelectableRow` (long press, checkbox, accessibility). A screen derives from `SelectionPage`, binds the counts to its model and clears the selection when the mode ends and when the screen is destroyed. `SelectableRow` has `focusPolicy: Qt.NoFocus`, otherwise the Android Back key does not reach the `StackView` after a tap on a row.
- **Verified:** all 15 desktop tests pass, `qmllint` reports nothing for the new files (the warnings of `Main.qml` were there before); on the emulator (Debug x86_64) in English and Czech: long press, taps, select all / deselect all, trash bin with the plural confirmation, *Clear all*, Back leaves the mode first, rows read as "selected / not selected" in the accessibility tree, a restart leaves no selection. *Not tried:* dark theme and landscape of the new controls, 200 sessions on the emulator (only in the unit test), TalkBack itself, the haptic feedback of the long press.

## Milestone 23 – Locations *(done)*

Goal: 3.12 without the choice at the session start.

- **Migration to schema version 4** (3.10): table `location`.
- **`LocationModel`** (`QML_ELEMENT`, uncreatable, created in `main.cpp` and handed to `Main.qml` as the required property
  `locationModel`): sorted by name, `add`, `rename`, `remove`, `validate` (required, unique, case-insensitive), the selection
  functions of milestone 22 (the same interface; a small C++ base class or helper if it avoids duplication), `removeAll`.
- **`LocationsScreen`** (list + "+" button at its end + *Clear all* + the selection mode) and **`LocationDialog`** (name,
  OK / Cancel; also used to rename); **main menu entry "Locations" / "Podniky"** below "Sessions", pin icon.
- **Terminology:** *address* → *Location* / *Podnik* in the session dialog and the Sessions list (the model role `address`
  may be renamed `location`; the column stays).

**Tests:** `tst_location` – add, rename, duplicates, empty name, ordering, delete, select, remove all, persistence;
migration 3 → 4 keeps the data; the session text of a deleted location is unchanged. Emulator: add, rename, delete,
selection, Clear all, restart, Czech / English.

**Acceptance:** 3.12 (the screen, the dialog, the menu entry, the selection) verified; the word *address* appears nowhere in
the user interface.

*Implementation Notes:*
- **Files:** `src/location.h`, `src/locationmodel.{h,cpp}` (`LocationModel`: `validate`, `add`, `rename`, `remove`, `removeSelected`, `removeAll`), `src/selectablelistmodel.{h,cpp}` (the shared selection moved out of `SessionModel`, which now derives from it; role `address` → `location`), `src/database.{h,cpp}` (migration 3 → 4, table `location`, `locations()` / `insertLocation()` / `updateLocation()` / `removeLocation()`), `src/main.cpp`, `qml/LocationsScreen.qml`, `qml/LocationDialog.qml`, `qml/Main.qml` (menu entry below Sessions), `qml/SessionDialog.qml` and `qml/SessionsScreen.qml` (*Address* → *Location* / *Podnik*), `qml/Icons.qml`, `translations/*.ts`, `tests/tst_location.cpp`.
- **`CMakeLists.txt`:** the new sources, `qml/LocationsScreen.qml`, `qml/LocationDialog.qml`, icon `pin` (own drawing); `tests/CMakeLists.txt`: `tst_location`. New `QML_ELEMENT` type: `LocationModel` (uncreatable); `SelectableListModel` is `QML_ANONYMOUS`.
- **Decisions:** `LocationDialog` is a modal `Dialog` (OK is disabled while the name is empty or taken; the message appears under the field), placed in the upper part of the window so that the keyboard does not cover it; `LocationChoiceDialog` and `last_location` stay in milestone 24.
- **Verified:** all 16 desktop tests pass (`tst_location`: 22 tests incl. migration 3 → 4 and 200 locations), `qmllint` reports nothing for the new or changed files; on the emulator (Debug x86_64, upgrade of an existing database) in English and Czech: add, duplicate (case-insensitive) rejected, rename (re-sorted, stored after a restart), long press, select all, trash bin with the plural confirmation, *Clear all*. *Not tried:* dark theme and landscape of the new screens, TalkBack.

## Milestone 24 – Choosing the location when a session starts *(done)*

Goal: the "choice dialog" and the session name of 3.12.

- **`LocationChoiceDialog`** (radio list, **OK** / **Skip**); shown after the choice of the check type when the menu of locations has
  at least one entry; the last used location (setting `last_location`) is selected, else the first.
- **`SessionController`:** `startStandardCheck(location)` / `startBeerCheck(...)` take the chosen location (or none); the
  session gets `address = location` and the name `<Location> - yyyy-mm-dd`; the setting `last_location` is updated by OK
  (not by Skip). For a beer check the order is type → location → beer selection; cancelling the location dialog or the beer
  selection keeps the *new session* state.
- No location configured: the flow is unchanged.

**Tests:** `tst_session` – name with and without location, `last_location` after OK and after Skip, a deleted last location
→ the first one, an empty location list; both check types. Emulator: Czech and English, the order with the beer check, the
back button.

**Acceptance:** 3.12 "Choosing the location when a session starts" verified; a session named `U Fleků - 2026-11-17`
appears in the Sessions screen.

*Implementation Notes:*
- **Files:** `src/sessioncontroller.{h,cpp}` (`startStandardCheck(locationId = -1)` / `startBeerCheck(menuItemId, locationId = -1)`: the session gets the location text as `address` and the name `<Location> - yyyy-mm-dd`; `last_location` is written in the same transaction, only for a chosen location; an unknown id fails and changes nothing), `src/session.{h,cpp}` (`defaultName(date, location)`), `src/location.h` (`lastLocationKey()`), `src/locationmodel.{h,cpp}` (`defaultLocationId()`: the last used location, else the first, else -1), `qml/LocationChoiceDialog.qml`, `qml/Main.qml` (`startCheck()` / `locationDecided()`: type → location → beer), `translations/*.ts`, `tests/tst_session.cpp` (7 new tests).
- **`CMakeLists.txt`:** `qml/LocationChoiceDialog.qml` in the QML module; no new `QML_ELEMENT` types.
- **Decisions:** the controller takes the location **id** (the setting stores an id, and the name is looked up in the database); *Skip* is a `ResetRole` button that emits `skipped()` and closes the dialog, so Back / a tap outside only rejects and starts nothing; a beer check with an empty beer menu skips the location dialog and goes straight to the beer configuration as before.
- **Verified:** all 16 desktop tests pass, `all_qmllint` reports nothing for the new code (the old warnings of `Main.qml` remain); on the emulator (Debug x86_64, English): no location → the old flow, with two locations the dialog appears with the first one selected, OK → beer selection → Start gives the session `Zlaty - 2026-11-17`. *Not tried on the emulator:* Czech, Skip, Back, the standard check path, the remembered last location after a restart (the last three are covered by unit tests), dark theme, landscape.

## Milestone 25 – Guest dialog: pre-filled, new fields, new ranges *(done)*

Goal: 3.13.

- **Migration to schema version 5** (3.10): `height_cm`, `avg_beer_minutes`, `avg_edited_at` (NULL), `beer_grace_minutes`; old rows are brought into the
  new ranges by `UPDATE` statements (an existing guest outside a range gets the default; gender 0 and 3 → male).
- **`Guest` / `GuestEditor`** (`guest.{h,cpp}`, `guesteditor.{h,cpp}`): the gender enum shrinks to male / female (the values 1 and
  2 are kept), new fields with the defaults and ranges of 3.13; `validate()` returns the fields that are out of range and
  `save()` **replaces them with their defaults** (Q22); the dialog shows the replaced values with the info line.
- **`GuestDialog.qml`:** gender as two radio buttons, the height, the beer grace period and the average beer consumption time
  fields, every field pre-filled; numbers accept comma and point where decimals are allowed (the weight).
- The default of a guest created implicitly (`ensureCurrentSession`) is the new default set.

**Tests:** `tst_guest` is rewritten for the new ranges (boundaries 17 / 18 / 100 / 101, weight 39,9 / 40 / 400 / 400,1, height 139 / 140
/ 220 / 221, grace -1 / 0 / 1000 / 1001, average 0 / 1 / 1000 / 1001, empty and text → default); migration 4 → 5 with a Phase 2 fixture
(empty age, gender "other", weight 501) and with valid values that must survive. Emulator: Czech and English, the reset
info line, restart.

**Acceptance:** 3.13 verified; an upgraded guest keeps its valid values.

*Implementation Notes:*
- **Files:** `src/guest.{h,cpp}` (non-optional values with `default...` constants, `Gender` = male / female, new fields incl. `avgEditedAt`), `src/guesteditor.{h,cpp}` (`validate()` and `save()` take the seven values; `save()` replaces wrong values by their defaults and returns the `InvalidField` flags of the replaced ones, `SaveFailed` (-1) on failure), `src/database.{h,cpp}` (migration 4 → 5, guest columns, `defaultGuestName()`), `qml/GuestDialog.qml`, `translations/*.ts`, `tests/tst_guest.cpp`, `tst_session.cpp`, `tst_location.cpp` (the 3 → 4 fixture also drops the new guest columns).
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types.
- **Decisions:** the dialog has no per-field error texts any more; after a save that replaced values it refills the fields and shows the info line, and the next *Save* (nothing to replace) leaves it. `save()` does not touch `avg_edited_at` – setting it for a changed average belongs to milestone 26, together with the calculated value.
- **Verified:** all 16 desktop tests pass (`tst_guest` rewritten: all boundaries, 4 → 5 migration with a Phase 2 fixture and with valid values kept), `qmllint` reports nothing for `GuestDialog.qml`; on the emulator (Debug x86_64, upgraded database, English): the dialog is pre-filled with the defaults, age 5 + *Save* shows the reset info line with 35 in the field, *Save* again leaves. *Not tried:* Czech, dark theme, landscape, a restart.

## Milestone 26 – Beer records, beer history, average beer consumption time *(done)*

Goal: the data and the screen section of 3.14 that do not need the new entry area.

- **Migration to schema version 6** (3.10): table `beer_record`.
- **`BeerRecord`** and the **calculation of the average** (`beerrecord.{h,cpp}`, pure logic): `averageConsumptionMinutes(startValue,
  editedAt, recordTimes)` – only records added after `editedAt` count; none or one → the starting value; two → `(A₀ + d₁)/2`; three or
  more → the mean of the last two intervals; clamped to 1–1000 (3.14, Q23). Nothing is stored for it.
  `SessionController::addBeer()` writes the record (time `QDateTime::currentMSecsSinceEpoch()`) in the same transaction as
  `beer_count`; `removeLastBeer()` deletes the last record.
- **`BeerHistory.qml`** at the bottom of `BeerCheckView`: shows the last record folded; touch / swipe up unfolds it to the
  middle of the screen with a scroll bar; touch / swipe down folds it (Q25). The area of the counting gesture excludes it
  (`isOnButton()` is extended). A model of the records of the current check (`BeerHistoryModel`, roles `time` and text) is
  exposed by `SessionController` or created in C++.
- **The guest dialog** (field of milestone 25) shows the current calculated average; a changed value is stored as the new
  `avg_beer_minutes` together with `avg_edited_at`, an unchanged value is not stored (`GuestEditor` gets the current average and the
  flag "edited").
- A Phase 2 beer check without records works (empty history).

**Tests:** `tst_beerrecord` – no / one record gives *A₀*; two give `(A₀ + d₁)/2`; three or more the mean of the last two intervals (also
with 500 records); clamping (a zero interval, a 20-hour interval); records before `editedAt` are ignored and the calculation starts again
from the new *A₀*; taking a beer back changes the average back; `tst_guest` – an unchanged value does not override, a changed one sets
`avg_edited_at`; `tst_session` – records written and deleted with the check; migration 5 → 6; a check with 500 records. Emulator: the history
folds and unfolds by touch and swipe, a swipe down in the history counts no beer, the records survive a process kill,
Czech and English.

**Acceptance:** 3.14 "Beer history" and "Average beer consumption time" verified; a swipe in the history never counts a beer.

*Implementation Notes:*
- **Files:** `src/beerrecord.{h,cpp}` (`BeerRecord`, pure `BeerRecords::averageConsumptionMinutes()`), `src/beerhistorymodel.{h,cpp}` (roles `time`, `text`, properties `count`, `newestText`), `src/database.{h,cpp}` (migration 5 → 6 with table `beer_record` and its index, `insertBeerRecord()`, `beerRecordTimes()`, `removeLastBeerRecord()`), `src/sessioncontroller.{h,cpp}` (`addBeer()` / `removeLastBeer()` write the record and the counter in one transaction, property `beerHistory`), `src/guesteditor.{h,cpp}` (`guest()` returns the current calculated average rounded to minutes; `save()` stores a different value with `avg_edited_at`, an equal one nothing), `qml/BeerHistory.qml`, `qml/BeerCheckView.qml` (history at the bottom, `isOnButton()` excludes it), `translations/*.ts`.
- **`CMakeLists.txt`:** the four new sources, `qml/BeerHistory.qml`; `tests/CMakeLists.txt`: `tst_beerrecord`. New `QML_ELEMENT` type: `BeerHistoryModel` (uncreatable).
- **Decisions:** the unchanged-value rule compares the typed whole minutes with the rounded calculated average (so no extra "edited" flag is passed from QML); the history unfolds only when it has more than one record; an unfolded list that fits is folded by a swipe down (`DragHandler`), one that scrolls is folded by a swipe down at its top (`Flickable` overshoot), a touch always toggles; the schema fixtures of `tst_guest` / `tst_location` also drop `beer_record`.
- **Verified:** all 17 desktop tests pass (`tst_beerrecord` new: 18 tests; `tst_session`, `tst_guest` extended), `qmllint` reports nothing for the new or changed files; on the emulator (Debug x86_64, English, upgraded database with a record-less check of 13 beers): empty history text, "+" adds records, swipe up unfolds, swipe down folds, the counter never changed by a swipe in the history, the records survive a process kill. *Not tried:* Czech, dark theme, landscape, a scrolling history (more than half a screen of records), TalkBack, a real touch screen (the emulator injects the swipes with `adb input`).

## Milestone 27 – Beer check entry area and the animated glass *(done)*

Goal: 3.14 "Entry area" and "The glass".

- **`BeerEntryArea.qml`** replaces the beer name / counter / "+" block of `BeerCheckView`: row 1 looks like `EntryRow` (the
  `−` button added, without the category icon, same height), row 2 has the big glass on the left and, for now, placeholders for the
  alcohol concentration (middle) and the sober time estimate (right), which milestone 28 fills. `−` removes the last beer with the
  confirmation of the long press and is disabled at 0. Landscape layout kept.
- **`BeerGlass.qml`** and the C++ function `BeerFill::state(elapsedMs, averageMinutes)` → 0…19 (`beerfill.{h,cpp}`, pure
  logic) with a timer that wakes at the next change of the state; a new vector drawing `resources/icons/beer_glass.svg`
  (own copyright); an accessible name with the fill in percent.
- The state is computed from the last beer record and the average (3.14); empty without a record.

**Tests:** `tst_beerfill` – full at 0, empty at and after *A*, every one of the 20 states reachable, monotone, the
boundaries, *A* = 1, a negative elapsed time (clock change) → full. Emulator: the glass is full after a beer, empties over
time (a short average set in the guest dialog for the test), the right state after a restart, both themes, landscape, `−`
and the confirmation.

**Acceptance:** the entry area looks and measures like an entry of the standard check (compared on a screenshot); the glass
shows 20 states.

*Implementation Notes:*
- **Files:** `src/beerfill.{h,cpp}` (`BeerFill::state()` and `msToNextChange()`, pure; the wake-up is at most one step of average / 19), `src/sessioncontroller.{h,cpp}` (properties `lastBeerAt` and the calculated `averageBeerMinutes`, recalculated at load, beer, beer taken back and by the slot `refreshAverage()`), `src/beerhistorymodel.h` (`newestTime`, `timesOldestFirst()`), `src/main.cpp` (`GuestEditor::guestChanged` → `refreshAverage`), `qml/BeerEntryArea.qml`, `qml/BeerGlass.qml`, `qml/BeerCheckView.qml` (the old name / counter / `AddButton` block replaced, `isOnButton()` asks the entry area), `qml/ItemSummary.qml` (`showIcon`), `qml/Icons.qml`, `resources/icons/beer_glass.svg`, `translations/*.ts`, `tests/tst_beerfill.cpp`, `tests/tst_session.cpp`.
- **`CMakeLists.txt`:** `src/beerfill.{h,cpp}`, `qml/BeerEntryArea.qml`, `qml/BeerGlass.qml`, icon `beer_glass` (own drawing); `tests/CMakeLists.txt`: `tst_beerfill`. New `QML_ELEMENT` type: `BeerFill` (`QML_SINGLETON`, static invokables).
- **Decisions:** the SVG draws only the glass (stroke `#A06A00`, 3:1 on both themes) and `BeerGlass` draws the beer and the foam as rectangles in its interior, so the 20 states move smoothly; the concentration and sober time places of row 2 are empty items until milestone 28; the long press on the counter and `−` both emit `decrementRequested()` (one confirmation dialog); `−` is disabled at 0.
- **Verified:** all 18 desktop tests pass (`tst_beerfill` new: 10 tests, `tst_session` 2 new), `all_qmllint` reports nothing for the new or changed files; on the emulator (Debug x86_64, English, upgraded database): the glass is full after a beer, with a guest average of 1 minute it empties over the minute (states seen at 25 s and 50 s), it is empty after a restart, the accessible name reads "Beer glass, 100 % full", `−` opens the confirmation (Back cancels), dark theme and landscape look right. *Not tried:* Czech on the emulator, a side-by-side screenshot measurement of the row against a standard check entry, TalkBack, a real touch screen.

## Milestone 28 – Alcohol concentration and sober time estimate *(done)*

Goal: 3.15.

- **`AlcoholCalculator`** (`alcoholcalculator.{h,cpp}`, pure C++): the formula of the author with English names (`Gender`,
  `Result{ alcoholGrams, concentration, hoursToSober }`), same constants; the Czech identifiers of the source document are
  not copied. Besides the function of the document (volume, hours since the start) it has `estimate(guest, beer, recordTimes, averageMinutes, now)`,
  which first computes the **consumed volume** from the beer records (the consumed fraction of every beer, 3.15) and then calls it.
- **Display:** the middle of row 2 of the entry area (concentration with `‰`, `NumberFormat`) and its right part (the sober
  time estimate: date and time ↔ remaining `HH:MM:SS` by touch, "Sober" at 0, "–" without records). Inputs are read from
  the guest, the check snapshot and the beer records; refresh at every beer, once a minute, and each second for the countdown.
- The About screen gets the sentence that the estimate is not a measurement (3.15).

**Tests:** `tst_alcohol` – the example of the document (male, 35, 80 kg, 180 cm, 2000 ml, 5 %, 3 h) with both Watson and the
fallback Widmark factor (`height ≤ 0`), a female case, 0 % alcohol, concentration never below 0, `hoursToSober`; the **consumed
fraction** (the example of the document: average 30 min, 5 min elapsed → 1/6 of the beer; 30 min or more → the whole beer; two beers
with different ages; a changed average), the sober time moving later while a beer is consumed and constant afterwards,
`NumberFormat` of `0,45 ‰` / `0.45 ‰`. Emulator: values after 1 and 4 beers (right after adding, after 5 minutes and after the whole average
time) against a hand calculation, the toggle by touch, the countdown, Czech and English.

**Acceptance:** 3.15 verified against the hand-calculated values; the formula test passes.

*Implementation Notes:*
- **Files:** `src/alcoholcalculator.{h,cpp}` (pure `AlcoholCalculator`: `calculate()` = the formula of the document, `consumedFraction()`, `consumedVolumeMl()`, `estimate(guest, beerVolumeMl, beerAlcoholPercent, recordTimes, averageMinutes, nowMs)`), `src/sessioncontroller.{h,cpp}` (properties `alcoholPromile` and `soberAt` with `alcoholChanged`, slot-like `refreshAlcohol()` called at load, beer, beer taken back, guest edit and once a minute by a `QTimer`), `src/numberformat.{h,cpp}` (`promille()`, `countdown()`), `qml/BeerEntryArea.qml` (concentration and the tappable sober time in row 2; refresh when the screen appears and the application becomes active), `qml/AboutScreen.qml` (the "not a measurement" section), `translations/*.ts`, `tests/tst_alcohol.cpp`, `tests/tst_session.cpp`.
- **`CMakeLists.txt`:** `src/alcoholcalculator.{h,cpp}`; `tests/CMakeLists.txt`: `tst_alcohol`. No new `QML_ELEMENT` types (`AlcoholCalculator` is not exposed to QML).
- **Decisions:** `soberAt` is `-1` without beer records ("–") and the time of the calculation at 0 per mille ("Sober"); the one-second countdown is a QML `Timer` that runs only while the remaining time is visible and calls `refreshAlcohol()` when it reaches 0; the sober time control is excluded from the counting gesture (`isOnButton()`); the "–" is not a translatable text.
- **Verified:** all 19 desktop tests pass (`tst_alcohol` new: 26 test results incl. the example of the document, 1.30937 ‰ with Watson and 0.97857 ‰ with the fallback factor; `tst_session` 2 new), `all_qmllint` reports nothing for the new or changed files; on the emulator (Debug x86_64, English, a running check of 3 beers): `1.25 ‰` matches the hand calculation, a touch toggles date and time ↔ `HH:MM:SS`, the countdown ticks every second and equals 1.25 / 0.15 h. *Not tried on the emulator:* Czech, dark theme, landscape, the values right after adding a beer / after 5 minutes / after the whole average time (covered by unit tests), the "Sober" state, TalkBack.

## Milestone 29 – Reminders of a missed beer *(done)*

Goal: 3.16.

- **`ReminderSchedule`** (pure C++): due time of the *k*-th notification (k = 1…3), the number of due notifications at a given
  time, pausing after the third, grace 0 → one notification; tested.
- **Android part (3.16):** a Java `BroadcastReceiver` in `android/src/…` (declared in `android/AndroidManifest.xml`; the Gradle build
  compiles it) that posts the notification from the data of the alarm, creates the notification channel "Reminders" and opens the
  application's activity when the notification is tapped; the alarms are set with `AlarmManager.setAndAllowWhileIdle` (no exact-alarm
  permission).
- **`Notifier`** (`QML_ELEMENT` singleton; JNI like `Haptics`, a no-op on other platforms): `schedule(series)` / `cancel()` for the
  alarms, the permission `POST_NOTIFICATIONS` through `QCoreApplication::requestPermission`.
  **Manifest and audit:** `POST_NOTIFICATIONS` is added to `android/AndroidManifest.xml` and to `tools/qt-module-allowlist.txt`
  (a permission entry), the About data note and the privacy text of milestone 36 mention it; `tst_licensing` and the audit are
  updated.
- **`SessionController`** reschedules the series at every beer, a beer taken back, an edit of the average or the grace period, the
  start / end of the session and the start of the application (3.16); overdue notifications are not replayed.
- The texts are localized (the text is part of the alarm, so a change of the language reschedules); the notification does not show
  the name of the guest.

**Tests:** `tst_reminders` – the times with several averages and graces (also 0 and 1000), three notifications and then silence, a new beer
restarting the series, grace 0 → one notification, clock changes; the audit passes with the new permission and still fails for any other
one. Emulator: a short average and the grace 0 / 1 set for the test, the notifications appear three times **with the application
minimized and with the screen off**, tapping one brings the application to the front, the permission dialog, denying the permission, pausing
after the third, a new beer cancels and restarts the series, the series is rescheduled after a process kill.
*Not verifiable on the emulator:* the behaviour of a real phone in a long Doze (milestone 30 / a real phone).

**Acceptance:** 3.16 verified; Release packages pass `.\Build_scripts\build.ps1 -CheckLicenses` with the one new permission.

*Implementation Notes:*
- **Files:** `src/reminderschedule.{h,cpp}` (pure: `dueTime()`, `dueCount()`, `pendingTimes()`, grace 0 → one notification), `src/notifier.{h,cpp}` (JNI; `schedule()`, `cancel()`, `requestPermission()`), `android/src/cz/prokopbocek/pivnicek2/ReminderReceiver.java` (alarms, channel "Reminders", notification, tap → launcher intent, permission request), `android/AndroidManifest.xml` (`POST_NOTIFICATIONS`, the receiver), `src/sessioncontroller.{h,cpp}` (`rescheduleReminders()` at every beer, beer taken back, guest edit, language change, session start / end and application start), `src/main.cpp`, `src/localization.{h,cpp}` (`languageApplied`), `qml/AboutScreen.qml`, `tools/qt-module-allowlist.txt`, `tests/tst_reminders.cpp`, `tests/tst_licensing.cpp`, `tests/tst_session.cpp`, `translations/*.ts`.
- **`CMakeLists.txt`:** `src/reminderschedule.{h,cpp}`, `src/notifier.{h,cpp}`; `tests/CMakeLists.txt`: `tst_reminders`. New `QML_ELEMENT` type: `Notifier` (`QML_SINGLETON`).
- **Verified:** all 20 desktop tests pass. On the emulator (Debug x86_64, API 37) with an average of 1 minute and a grace period of 1 minute: the permission dialog appears at the first beer, three alarms are scheduled (`Scheduled 3 reminder(s)`, the alarms are listed by `dumpsys alarm` as `RTC_WAKEUP … .ReminderReceiver`), the receiver posted a notification while the application was in the background (the channel `reminders` exists with a notification time equal to the alarm). *Not verified:* tapping the notification, the screen off, the pause after the third notification, a process kill with reminders pending (another process kept reinstalling the application on the same emulator during the test).
- **Found when the author's test failed:** the `bin/Debug-android_x86_64` package that was tested had been built **before** the milestone (it contained neither the receiver nor `POST_NOTIFICATIONS`): the build of the interrupted session never finished. The package was rebuilt and the notifications work in it. After every milestone the package in `bin/` must be rebuilt (`Build_scripts/build-x86_64.ps1`) before it is tested.

## Milestone 29a – Polish from the author's test (`Docs/3.1_pivnicek_phase_3_polish.txt`) *(done)*

Goal: the six remarks of the author after testing milestones 21–29. Done before milestone 30.

1. **Dates by language.** Czech shows dates as `DD-MM-YYYY`, English as `YYYY-MM-DD` (`NumberFormat::formatDate()` / `formatDateTime()`, also
   QML `NumberFormat.date()` / `dateTime()`): the default name of a session, the beer history and the sober time estimate. The history
   follows a change of the language at once (`BeerHistoryModel::refreshTexts()`). The stored values stay ISO; a name that was already stored
   is data and is not changed. *(Changes 2.1, 3.7, 3.14, 3.15.)*
2. **The glass looks like the beer icon of the item configuration** (`beer.svg`): a mug with a handle, ribs in the beer and a foam cap whose
   bubbles rise above the rim when it is full (`resources/icons/beer_glass.svg`, `qml/BeerGlass.qml`). *(Changes 3.14.)*
3. **The menu and the memory of the last choice.** The pre-configured menu of 3.1 is created only on a database without any item
   (decided in milestone 11), so a database that already had items before the first start of Phase 2 keeps its own items; a fresh
   installation was checked on the emulator: all 12 items are there, large before small. The real defect found: the last beer was remembered
   only through the beer check of the guest, and since milestone 21 a session without a beer is **deleted with its check**, so the choice
   was forgotten. The beer chosen last is now stored in the setting `last_beer` when a beer check starts (`BeerModel::defaultItemId()` reads it
   first). *(Changes 3.8 rule 1.)* **Answered in milestone 30:** the author says "just 2 items": it is the *Choose a beer* dialog, two is right (only beers; the menu has all 12 items).
4. **The fold / unfold button of the beer history works** (`BeerHistory.qml`: the button had no action of its own and the handler of the
   whole section did not reach it; now the button toggles and the section handler leaves its area out).
5. **Loading animation** (`qml/LoadingScreen.qml`, over the whole window when the application starts): a beer level that starts at 20 % of
   the screen and sloshes and bubbles for 1.5 s, jumps to 70 % and stays there for 2 s, then rises to the top in 1 s (4.5 s together), and
   fades out. It takes the touches while it is shown. It is only decoration: nothing waits for it.
6. **The sun in the beer mug** (top right corner of the glass): with a full mug it smiles and has 8 rays; as the beer goes the smile becomes a
   straight line (at the half) and a frown, and the rays get shorter (they stay in all directions); under 50 % a cloud comes far from the sun
   (darker as it empties), later a second one, both approach the sun and cover it at 15 %, where the flashes of lightning start; rain under 30 %.
   The animations run only while the glass is visible. *(Changes 3.14: the glass.)*
7. **Polish of the glass (29b).** The mug is a bellied "puclak" drawn entirely in QML (`qml/BeerGlass.qml`: the body outline is computed, the beer
   and the foam follow it, so the shading is the same at any fill); the old `beer_glass.svg` and `Icons.beerGlass` are removed. The sun keeps its
   8 rays (shorter instead of fewer) and the clouds come closer in stages instead of appearing in place.

*Implementation Notes:*
- **Files:** `src/numberformat.{h,cpp}`, `src/session.cpp`, `src/beerhistorymodel.{h,cpp}`, `src/main.cpp`, `src/beermodel.{h,cpp}` (`lastBeerKey()`), `src/sessioncontroller.cpp`, `qml/BeerGlass.qml`, `qml/BeerEntryArea.qml`, `qml/BeerHistory.qml`, `qml/LoadingScreen.qml`, `qml/Main.qml`, `resources/icons/beer_glass.svg`, `translations/*.ts`, `tests/tst_numberformat.cpp`, `tests/tst_session.cpp`, `tests/tst_beerrecord.cpp`.
- **`CMakeLists.txt`:** `qml/LoadingScreen.qml`. New QML type `LoadingScreen` (no C++ `QML_ELEMENT`). `BeerGlass` now imports `QtQuick.Shapes` (Qt Quick Shapes is on the allow-list of 2.5.1).
- **Verified:** all 20 desktop tests pass (new: `datesFollowTheLanguage`, `theDefaultNameOfASessionHasTheDateOfTheLanguage`, `theDefaultBeerSurvivesASessionThatWasDeletedForHavingNoBeer`; the date tests of `tst_session` / `tst_beerrecord` now set the English locale instead of relying on the locale of the machine), `all_qmllint` reports nothing for the new or changed files (the warnings of `Main.qml` and of older files are those of before). On the emulator (Debug x86_64, English): the loading animation (stages at 20 %, 70 %, 100 % seen in screenshots), the mug with the foam and the sun in the states "half" and "empty" (cloud, rain, lightning), the fold / unfold button in both directions. *Not tried:* Czech on the emulator, the dark theme and landscape for the new glass and the loading animation, the full and the frowning sun states in screenshots, TalkBack. The emulator database had been cleared (`pm clear`) for the test.

## Milestone 30 – Phase 3 polish and verification *(done)*

- Landscape, dark theme, cutouts, touch targets ≥ 48 dp and contrast (milestone 8 rules) for every new screen and dialog:
  selection mode, Locations, the location choice, the reworked guest dialog, the entry area, the history, the glass.
- Accessibility: the selection state, the fill of the glass, the concentration (read as "0,45 per mille"), the sober time
  estimate, the history.
- Life cycle: kill the process in every state, also with reminders pending and with the history unfolded; the change of the
  language and the theme at run time on every new screen.
- Performance: 200 sessions with selection; 500 beer records; the screen with a timer for the glass, the concentration and the
  countdown does not redraw more than needed.
- **Upgrade test:** install the milestone 19 package, create data (beer check with beers, guests with Phase 2 values, sessions), install
  the Phase 3 build over it and verify that nothing is lost and the migrations 3 → 6 are right.
- Review of all translations (Czech proof-reading of the new texts), the update of `ACCEPTANCE.MD` for sections 3.11–3.16,
  and the regression run of the earlier acceptance criteria.

**Acceptance:** the written checklist of sections 3.11–3.16 passes on the emulator in both languages and themes; what needs a
real phone (the haptic click, the feel of the gesture and of the glass, reminders while the phone sleeps) is listed for milestone 36.

*Implementation Notes:*
- **Files:** `ACCEPTANCE.MD` (new Phase 3 part: the checklist of 3.11–3.16, the upgrade test, the known limits), `qml/Style.qml` (`modalDim`), `qml/BeerSelectionDialog.qml`, `ConfirmDialog.qml`, `DatePickerDialog.qml`, `ItemPickerDialog.qml`, `LocationChoiceDialog.qml`, `LocationDialog.qml` (a dark dim behind the dialog in the dark theme: the Material style dims it with a light colour), `qml/LoadingScreen.qml` (the title is dark over the beer), `translations/pivnicek_cs.ts` (the singular "která ho používala" of the Locations delete dialog).
- **`CMakeLists.txt` / `tests/CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types; no new texts.
- **Verified:** all 20 desktop tests pass; `all_qmllint` reports nothing new. Emulator (Debug x86_64, API 37): the screens of 3.11–3.16 in cs / en, light / dark, portrait / landscape; 500 beer records and 200 sessions with *select all*; kills in the selection mode, with the history unfolded and **with reminders pending (`am kill`: the notification still arrives and tapping it starts the application)**; the permission denied; **the upgrade test** (a package built from the milestone 19 commit with data, the Phase 3 build installed over it: database 3 → 6, nothing lost, the guest values migrated). Details in `ACCEPTANCE.MD`.
- **Decisions and findings:** the reminders are scheduled even when the permission is not given yet (it is asked at the same moment as the first beer) and the receiver checks it when the alarm fires. The "just 2 items" of milestone 29a is the *Choose a beer* dialog (the two beers of the menu): the menu has all 12 items. *Not tried:* a real phone (milestone 36), the language change while a Locations dialog is open, TalkBack itself (the accessibility tree was read).

---

**Implementation plan for the Phase 3 follow-up (milestones 31–35) and the release (milestone 36)**

Source: `Docs/3.2_pivnicek_phase_3_followup.txt` (the author's remarks after testing Phase 3); merged into 3.5 and 3.14–3.17 (notes
**[Phase 3 follow-up]**). The rules of the previous phases apply unchanged: copyright header in new files (2.2); new texts in Czech and
English (2.1, guarded by `tst_translations`); unit tests for the logic and a check on the emulator; both ABIs build; all earlier tests keep
passing (a test that encodes a changed behaviour is changed in the milestone that changes it); the licence rules of 2.5 hold; **after
every milestone the package in `bin/` is rebuilt before it is tested** (lesson of milestone 29). No schema migration is needed (3.10).
Questions Q28–Q32 (6.4) were confirmed by the author (2026-11-18); they are decisions.

| # | Milestone | Size | Needs (questions) | Depends on |
|---|-----------|------|-------------------|------------|
| 31 | Alcohol metering: the setting, the corrected consumed volume in code and tests | S | Q30 | 28 |
| 32 | Back does not fold the application; notifications switch; reminders only while the application runs | M | Q28, Q29 | 29 |
| 33 | Beer check display: clouds of the sun, sober time estimate, beer history | M | Q31 | 29a |
| 34 | Standard check entry starts at 1; the total price of the beer check in a handwriting font | M | Q32 | 18, 33 |
| 35 | Phase 3 follow-up polish and verification | S | – | 31–34 |
| 35a | Phase 3 UI tweaks: the melting foam, the fixed "+" buttons, the defaults of a new item | S | – | 35 |
| 36 | **Release for real phones (the former milestone 20; the last milestone)** | M | Q16, Q27 | 9, 13, 19, 35 |

The milestones 31, 32 and the first half of 34 (the standard check) are independent; 33 and the second half of 34 both change `BeerCheckView`,
so 33 goes first. Size: S ≈ one session of work, M ≈ two.

## Milestone 31 – Alcohol metering *(done)*

Goal: 3.15 (the corrected consumed volume) and 3.17 point 1. The text of the specification was already corrected; this milestone brings
the code, the tests and the user interface in line.

- **Corrected `AlcoholCalculator::consumedVolumeMl`** (done by the author in the source): the newest beer by its consumed fraction, every older
  beer in full. Tidy it: no `size_t` arithmetic on an empty list (`numRecords - 1`), the "sorted oldest first" precondition is documented
  and kept by the callers (`SessionController`, `BeerHistoryModel::timesOldestFirst()`), the indentation is the 4 spaces of the other files.
  **Tests that encoded the old behaviour change**: `tst_alcohol::twoBeersOfDifferentAges` (and every test that adds up several fractions,
  e.g. `theSoberTimeMovesLaterWhileABeerIsConsumedAndThenStays`) now expect `(n − 1) × volume + volume × fraction(newest)`.
- **`AlcoholMetering` enum** (`Continuous`, `Immediate`) in `alcoholcalculator.h`; `estimate()` gets it as a parameter and implements the
  `TODO` (`volume = n × beerVolumeMl` for `Immediate`). `AppSettings` gets an `immediateValue` constant next to `continuousValue`
  (the literal `"immediate"` is in the code), and its new code gets the indentation of the file.
- **Wiring:** `main.cpp` passes `AppSettings` to `SessionController` (or connects `alcoholMeteringChanged` to `refreshAlcohol()`); the
  concentration and the sober time are recalculated at once when the setting changes and use it at every refresh.
- **Settings screen:** a section **"Alcohol metering" / "Měření alkoholu"** with two radio buttons **"Continuous" / "Průběžné"** (default) and
  **"Immediate" / "Okamžité"** (3.5); accessible names; both themes, landscape.
- With *Immediate* the one-second refresh of the concentration while the newest beer is consumed (3.15) is not needed (the value does not
  rise gradually); the once-a-minute refresh stays (the elimination).

**Tests:** `tst_alcohol` – the corrected sum (one beer; two; three; the newest older than *A*), `Immediate` = `n × volume`, `Immediate ≥ Continuous`
at any time, the two modes equal when the newest beer is already consumed; `tst_settings` – the default `continuous`, an unknown or damaged value →
`continuous`, `immediate` survives a restart, `alcoholMeteringChanged` is emitted only on a real change; `tst_session` – the property
`alcoholPromile` changes when the setting changes. Emulator: add 2 beers, switch the setting, the concentration and the sober time change at once
and match the hand calculation; Czech and English.

**Acceptance:** 3.15 and 3.17 point 1 verified; the setting survives a restart; all earlier tests pass.

*Implementation Notes:*
- **Files:** `src/alcoholcalculator.{h,cpp}` (corrected `consumedVolumeMl`, the `AlcoholMetering` enum, the parameter of `estimate()`), `src/appsettings.{h,cpp}` (`alcoholMetering`, `immediateValue()`), `src/sessioncontroller.{h,cpp}` (`setSettings()`, `metering()`, the recalculation when the setting changes), `src/main.cpp`, `qml/SettingsScreen.qml` (the section *Alcohol metering*), `translations/pivnicek_{cs,en}.ts`.
- **Tests:** `tst_alcohol`, `tst_settings` and `tst_session` extended as listed above.
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types.

## Milestone 32 – Back does not fold the application; notifications switch; reminders only while the application runs *(done)*

Goal: 3.17 points 2, 3 and 4.

- **Back (Q29):** `Main.qml` `Keys.onBackPressed` always sets `event.accepted = true`; with `depth > 1` it goes back, otherwise it does nothing.
  Verify on the emulator (API 37) both the button and the **back gesture**: with the predictive back of Android 13+ the system can fold the
  activity without asking QML, so the manifest / activity setting (`android:enableOnBackInvokedCallback`) and the behaviour of Qt 6.12 are checked and
  the way that really keeps the application open is used. Dialogs, the selection mode and the date picker keep closing with Back as before.
- **Notifications switch:** `AppSettings` property `notifications` (bool, key `notifications`, default on), the switch **"Notifications" / "Oznámení"**
  in the settings screen (3.5). `SessionController::rescheduleReminders()` schedules nothing while it is off and calls `Notifier::cancel()` when it
  is turned off; the permission is not asked for while it is off; when it is turned on, the series of an active beer check with a beer record is scheduled
  and the permission asked if it has not been asked yet.
- **Only while the application runs (Q28):** when the user dismisses the application from the recent apps, the pending alarms and the notifications
  on the screen are cancelled and no notification is posted until the application is started again (it reschedules from the beer records at start, as now).
  Two mechanisms are possible and the milestone chooses by an experiment on the emulator, documenting the result: **(a)** a small Java `Service`
  (`stopWithTask="false"`) whose `onTaskRemoved()` cancels the alarms and the posted notifications; **(b)** the `ReminderReceiver` checks at the time
  of the alarm whether the application still has a task in the recent apps (`ActivityManager.getAppTasks()`) and posts nothing when it has not.
  (b) does not depend on the vendor calling `onTaskRemoved()`, (a) removes a notification that is already on the screen; both together are the safe
  choice. A notification tapped while the application is running still brings it to the front. No new permission is added (the audit allow-list is unchanged).
- Remove the statements about delivery "even when the application is not active" from `ACCEPTANCE.MD` and from the About / privacy texts, if present.

**Tests:** `tst_settings` – `notifications` default, persistence, unknown value; `tst_session` – with the switch off nothing is scheduled (through the seam
that `tst_session` already uses for the notifier, or a new one), turning it off cancels, turning it on schedules; `tst_licensing` – the audit still fails for
any other permission. Emulator (the notifications are only judged on a package built after the milestone): Back on the check screen does not fold
(button and gesture), Back on other screens goes back; with an average of 1 minute and a grace period of 1 minute the notification arrives with the application
**minimized**; it does **not** arrive after the application is swiped away from the recent apps (and a posted one disappears); it does not arrive with the switch off;
starting the application again reschedules the series.
*Not verifiable on the emulator:* the behaviour of vendors' task killers (milestone 36, a real phone).

**Acceptance:** 3.17 points 2–4 verified; Release packages still pass `.\Build_scripts\build.ps1 -CheckLicenses`.

*Implementation Notes:*
- **Files:** `qml/Main.qml` (Back always accepted), `qml/SettingsScreen.qml` (the *Notifications* switch), `src/appsettings.{h,cpp}` (`notifications`, stored as `on` / `off`, default on), `src/sessioncontroller.{h,cpp}` (`notificationsOn()`, `applyNotifications()`, `rescheduleReminders()` cancels while off), `src/notifier.h`, `translations/pivnicek_{cs,en}.ts`; tests in `tst_settings` and `tst_session`.
- **Android:** new `android/src/cz/prokopbocek/pivnicek2/ReminderService.java` (`stopWithTask="false"`, `onTaskRemoved()` cancels the alarms and the notification) declared in `android/AndroidManifest.xml`; `ReminderReceiver.java` starts / stops it and **both mechanisms (a) and (b) are used**: `onReceive()` posts nothing and cancels the rest when `ActivityManager.getAppTasks()` is empty. No permission added; `CMakeLists.txt` unchanged (the whole `android/` directory is the package source); no new `QML_ELEMENT` types.
- **Back:** `android:enableOnBackInvokedCallback="true"` was already in the manifest; on the emulator (API 37, gesture navigation) both the Back key and the edge swipe leave the check screen open, close a dialog, and go back from Settings.
- **Verified:** desktop tests 20/20, `qmllint` clean, Debug x86_64 package rebuilt into `bin/`. Emulator: three alarms pending after a beer; the switch off → 0 pending alarms and the service stopped, on → 3; with the application minimized the notification arrives; swiped away from the recent apps → the notification disappears, no alarm stays pending and none fires; starting the application again schedules the series. *Not isolated:* mechanism (b) alone (the service cannot be stopped from `adb` as it is not exported) and vendors' task killers (milestone 36).

## Milestone 33 – Beer check display: clouds of the sun, sober time estimate, beer history *(done)*

Goal: 3.17 points 5, 6 and 7 (and the dates of 2.1).

- **Clouds (`qml/BeerGlass.qml`):** the two clouds come from the left and from the right of the sun instead of from the bottom: they appear at the
  height of the sun, **one on each side**, far away (under 50 %, the first one a little before the second, as now) and come closer in the stages
  that exist now until they cover the sun (under 15 %). The smile, the rays, the lightning, the rain and their thresholds do not change; the animations
  still run only while the glass is visible; both themes; the clouds stay inside the clipping of the glass area.
- **Sober time estimate (`qml/BeerEntryArea.qml`, `NumberFormat`):** the remaining time is `HH:MM` (`NumberFormat::countdown()` rounds up to whole minutes,
  hours are not wrapped at 24); the one-second `Timer` is replaced by a refresh once a minute (aligned with the clock); the label is
  **"Sober at" / "Střízlivý v"** in the date and time view and **"Sober in" / "Střízlivý za"** in the remaining time view; when sober the label is hidden and the
  value shows "Sober" / "Střízlivý"; the accessible name follows the view. The recalculation of the concentration is not touched.
- **Beer history (`BeerHistoryModel`, `qml/BeerHistory.qml`):** the roles `dateText` (left, normal), `timeText` (`HH:mm`, right, **bold**) and `newDay` (true when
  the date of the record differs from the date of the previous, older record; false for the oldest record), and the date of a row with `newDay` is **bold** (3.17 point 7);
  the folded section shows the newest record in the same layout; the date text follows the language (`NumberFormat`, 2.1) and is refreshed when it changes; the history
  keeps working as in milestone 26 (fold / unfold, scrolling, outside the counting gesture).

**Tests:** `tst_numberformat` – `countdown` as `HH:MM` (0 → "00:00" only when sober, 59 s → "00:01", 61 s → "00:02", 26 h → "26:00"), the date and time
of both languages; `tst_beerrecord` – the model roles: no seconds, `newDay` across midnight (a record at 23:58 and one at 00:03, three days), time zone and DST safe (the day
is taken in the local time); `tst_translations`. Emulator: screenshots of the glass at about 45 %, 30 % and 10 % (clouds from both sides, closer each time), the
sober time in both views and both languages, a history across midnight (the system clock of the emulator or the records of the test database).

**Acceptance:** 3.17 points 5–7 verified in Czech and English, light and dark.

*Implementation Notes:*
- **Files:** `qml/BeerGlass.qml` (the clouds come from the left and the right of the sun inside a clipping item), `qml/BeerEntryArea.qml` (*Sober at* / *Sober in*, a refresh once a minute), `qml/BeerHistory.qml` (date left, bold time right, bold date of a new day), `src/beerhistorymodel.{h,cpp}` (roles `dateText`, `timeText`, `newDay`; `text` has no seconds), `src/numberformat.{h,cpp}` (`countdown()` is `HH:MM` rounded up), `translations/pivnicek_{cs,en}.ts`.
- **Tests:** `tst_alcohol::countdownText`, `tst_beerrecord` (the roles, `newDay` across midnight, the language of the date), `tst_session` (no seconds); desktop tests 20/20, no `qmllint` warning in the changed files.
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types.
- **Verified:** Debug x86_64 package rebuilt into `bin/` and installed on the emulator: the history row (date normal, time bold), *Sober in 08:08* after a touch, the glass with the sun at 0 % (clouds over the sun) and 100 %.

## Milestone 34 – Standard check entry starts at 1; total price of the beer check *(done)*

Goal: 3.17 points 8 and 9.

- **Standard check:** a new entry starts with counter 1 (`src/checkmodel.cpp` sets `entry.count = 0` today); "−" at 1 gives 0 and at 0 removes the entry (unchanged);
  an entry with counter 0 still counts as an entry (Q19). The tests and the text of milestone 10 that encode the counter 0 are changed (`tst_checkmodel`, `tst_session`,
  `tst_database` where they add an entry with the default count).
- **Total (C++):** `SessionController` properties `hasBeerTotal` and `beerTotal` (`price × beer_count` from the snapshot of the beer check; `hasBeerTotal` is false for
  an empty price, a price ≤ 0 and for 0 beers), with a change signal at every beer and every beer taken back; the text is formatted by `NumberFormat`
  (locale decimal separator, at most 2 decimals, no currency).
- **Handwriting font:** choose one font that is under the **SIL Open Font License 1.1** (or a licence just as permissive), has the digits, the decimal comma and point
  and the Czech letters, and whose file is small (candidates: *Caveat*, *Patrick Hand*, *Kalam*; the choice and the link to its licence are written
  down in the implementation notes). The file goes to `resources/fonts/`, the licence text to `LICENSES/` (e.g. `OFL-1.1.txt`) with the copyright line of the font author, the
  notice into `THIRD_PARTY_NOTICES.txt` (`tools/generate-notices.ps1`) and into the About screen (`AboutInfo`); the font file is not covered by the "created by Prokop Bocek"
  rule (2.2: the `COPYRIGHT` note says so). `tst_aboutinfo` / `tst_licensing` check that the notice is not empty.
- **`qml/BeerTotal.qml`:** the number in the font, in the colour of the marks, at the bottom right of the tally area; under it **two hand-drawn lines** (a `Shape`,
  slightly curved, tilted and of varying width, like the marks; a deterministic variation derived from the check, so that it looks the same after a restart); the
  tally area reserves a strip for it so that the marks never overlap it (the sheet is rescaled as in 3.8 rule 5, only while the total is visible); the size follows
  the physical pixel density and the font scale; the accessible name is "Total: N" / "Celkem: N"; it is not part of the counting gesture area (`isOnButton()`).

**Tests:** `tst_checkmodel` – a new entry has counter 1, "−" twice removes it; `tst_session` – the total for a price set, a price of 0, an empty price, 0 beers, a beer
taken back, a later edit of the item's price does not change the check (snapshot), the value after a restart; `tst_numberformat` – the total in both languages; `tst_aboutinfo`
/ `tst_licensing` – the font notice and the licence text are bundled and not empty, the font file is in the resources. Emulator: a beer with a price (set in the Menu) and
without, 1 / 5 / 50 beers (the marks shrink, no overlap), Czech and English, light and dark, landscape, the font is really the bundled one (not a system fallback).

**Acceptance:** 3.3 and 3.17 points 8 and 9 verified; the package passes `.\Build_scripts\build.ps1 -CheckLicenses` (a font is not a Qt module); the About screen shows the font's notice.

*Implementation Notes:*
- **Files:** `src/checkmodel.{h,cpp}` (a new entry has counter 1), `src/sessioncontroller.h` (`hasBeerTotal`, `beerTotal`, notified by `changed`; the text is made by `NumberFormat.number(total, 2)`), `src/aboutinfo.{h,cpp}` (`Document::FontLicense`), `qml/BeerTotal.qml`, `qml/TallyMarks.qml` (`reservedBottom`: the marks are laid out above the strip, at most 40 % of the sheet), `qml/BeerCheckView.qml` (the total is excluded from the counting gesture in `isOnButton()`), `qml/AboutScreen.qml`, `translations/pivnicek_{cs,en}.ts`.
- **Font:** *Patrick Hand* (Patrick Wagesreiter, SIL OFL 1.1, https://fonts.google.com/specimen/Patrick+Hand; 210 KB; digits, `,` `.` and the Czech letters – the Latin-ext subset) in `resources/fonts/PatrickHand-Regular.ttf`, the licence with its copyright line in `LICENSES/OFL-1.1.txt`; the notice is in `THIRD_PARTY_NOTICES.txt` (`tools/generate-notices.ps1` adds the font and reads the text from `LICENSES/OFL-1.1.txt`), in the About screen (a new expander) and in `COPYRIGHT` (the font is not the work of the author of the application).
- **`CMakeLists.txt`:** `PIVNICEK_FONT_FILE` resource (`qrc:/qt/qml/Pivnicek/fonts/PatrickHand-Regular.ttf`), `OFL-1.1.txt` in `PIVNICEK_LICENSE_FILES`, `qml/BeerTotal.qml`; no new `QML_ELEMENT` type (`BeerTotal` is a QML component). Tests: `tst_checkmodel`, `tst_session` (the total, price 0 / empty / negative, 0 beers, beer taken back, snapshot, restart), `tst_numberformat`, `tst_aboutinfo`, `tst_licensing`.
- **Verified:** desktop tests 20/20, no `qmllint` warning in the changed files; Debug x86_64 package on the emulator: a beer with a price of 42.5 – *85*, *977,5* and *3527,5* in the bundled font with two lines under it, the marks shrink at 83 beers without touching it; no total without a price. *Not done:* the standard check on the emulator, English, dark theme and landscape (milestone 35), `.\Build_scripts\build.ps1 -CheckLicenses` (needs a Release package, milestone 36).

## Milestone 35 – Phase 3 follow-up polish and verification *(done)*

- Landscape, dark theme, cutouts, touch targets ≥ 48 dp and contrast for the new settings (the radio buttons, the switch), the new history rows, the sober time label
  and the total; the font scale of the system.
- Accessibility: the radio buttons and the switch (the state is read), the label of the sober time in both views, the history rows (date and time in one sentence), the total.
- Life cycle: kill the process in every state (also with the total shown and with reminders pending); the change of the language and of the theme at run time on every
  changed screen (the labels "Střízlivý v / za", the history dates, the settings texts, the total).
- **Upgrade test:** install the milestone 30 package, create data (a beer check with beers and a price, a standard check, the guest), install this build over it: nothing is
  lost; the two new settings have their defaults (`continuous`, notifications on); the consumed volume uses the corrected formula.
- Review of all translations (Czech proof-reading of the new texts), the update of `ACCEPTANCE.MD` for 3.17 (and the removal of what no longer holds: counter 0, seconds,
  notifications "even when the application is not active"), the regression run of the earlier acceptance criteria.

**Acceptance:** the written checklist of 3.17 passes on the emulator in both languages and themes; what needs a real phone (the haptic click, the feel of the gesture, the
glass, the behaviour of the reminders with the phone asleep and after a swipe from the recent apps, the legibility of the handwriting font) is listed for milestone 36.

*Implementation Notes:*
- **Files:** `qml/SettingsScreen.qml` (the *Notifications* switch has the role `CheckBox`, so that Android reports it as a clickable, checked control; it was a non-clickable text), `qml/BeerEntryArea.qml` (the sober time value is always two lines and shrinks to its column, so that in landscape the date no longer runs into the concentration), `qml/AboutScreen.qml` and `translations/pivnicek_{cs,en}.ts` (the notification text says that the reminders work only while the application runs and can be switched off; Czech "pivní účet" instead of "pivní kontrola").
- **`ACCEPTANCE.MD`:** new section *3.17 – the whole checklist (milestone 35)* with the **upgrade test from the milestone 30 package** (the databases before and after are identical, the new settings have their defaults), the earlier rows for sober time and history updated, "milestone 20" references changed to 36, two known limits added (the text sizes do not follow the system font scale; the unfolded history covers the total). `CMakeLists.txt` unchanged; no new `QML_ELEMENT` types.
- **Verified:** desktop tests 20/20, `all_qmllint` reports nothing in the changed files; Debug x86_64 package rebuilt into `bin/` and run on the emulator: Czech / English, light / dark, portrait / landscape, the clouds at 42 / 32 / 11 %, the history across two days, the total (*91*, *136,5*), kill with the alarms pending, the language and the theme changed at run time.
- **Left for milestone 36 (a real phone):** the haptic click, the feel of the gesture, the frame rate of the glass, the legibility of the handwriting font, the reminders with the phone asleep and after a swipe from the recent apps, TalkBack, `.\Build_scripts\build.ps1 -CheckLicenses` on the Release package.

## Milestone 35a – Phase 3 UI tweaks (`Docs/3.3_pivnicek_phase_3_UI_tweaks.txt`) *(done)*

Goal: 3.18 (and the notes in 3.1, 3.2, 3.12 and 3.14). It comes before the release (milestone 36), which stays the last one.

- The foam of `BeerGlass.qml` melts with the level and is gone at the half of the mug.
- The "+" buttons of the menu configuration screen and of the locations screen are in a fixed strip under the list.
- A new item has an empty name; the volume and alcohol are 500 ml / 5 % for a beer and 40 ml / 40 % for a drink.

**Tests:** `tst_menuitemmodel::newItemDefaultsFollowTheCategory` (the defaults of the three categories; the old test of the "Pilsner Urquell" default was replaced).

**Acceptance:** 3.18 verified on the emulator; the glass at a full, 3/4, half and empty mug (foam full, half, gone, none) and a long list of items / locations with the "+" always visible are left for the
real-phone check of milestone 36.

*Implementation Notes:*
- **Files:** `qml/BeerGlass.qml` (`foam`), `qml/MenuConfigurationScreen.qml` and `qml/LocationsScreen.qml` (the `addBar` strip; the empty-list hint is the list footer), `qml/ItemConfigurationDialog.qml` (`selectCategory()`), `src/item.{h,cpp}` (`MenuItemData::forNewItem()`; `defaults()` stays only as a sample item of the tests), `src/menuitemmodel.{h,cpp}` (`itemDefaults(int category)`), `tests/tst_menuitemmodel.cpp`.
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types.
- **Verified:** desktop tests 20/20; no new `qmllint` warning (the eight old *unqualified access* warnings of the two QML files remain: seven now); Debug x86_64 package on the emulator: the menu screen with the fixed "+", the new item dialog with an empty name, 500 / 5 for a beer and 40 / 40 after the switch to Drinks. *Not verified on the emulator:* the locations screen, the foam at the individual levels, a list long enough to scroll.

## Milestone 35b – Sobriety threshold and category toolbar (`Docs/3.4_pivnicek_phase_3_sobirety_threshold.txt`) *(done)*

Goal: 3.19 (and the notes in 3.2, 3.3, 3.10, 3.13 and 3.15; questions Q33–Q35 of 6.5 are **proposed, awaiting the author's
confirmation**). It comes before the release (milestone 36), which stays the last one.

- The guest dialog gets the **Sobriety threshold** field (‰, default 0.3, range 0–1, decimal); migration **7** adds
  `guest.sobriety_threshold`; the sober time estimate counts toward the threshold (`AlcoholCalculator::calculate` gets a
  `soberThreshold` parameter, default 0; `estimate()` passes the guest's value). The concentration display is unchanged;
  the beer check screen needs no QML change (`soberAt` equals *now* at or below the threshold, which already shows "Sober").
- The category toolbar of the item configuration dialog becomes the shared **`CategoryBar.qml`**; the menu configuration
  screen and the item picker of the standard check filter their lists with it through **`MenuCategoryModel`** (a
  `QSortFilterProxyModel` over `MenuItemModel`, created in QML). The "+" of the menu screen passes the selected category to
  the new-item dialog. The beer selection of the beer check is untouched.

**Tests:** `tst_guest` (the field, the validation rows, migration 4→7), `tst_alcohol` (`theSoberTimeCountsTowardTheSobrietyThreshold`,
`aConcentrationAtOrBelowTheThresholdIsSober`, `theEstimateUsesTheThresholdOfTheGuest`), `tst_menuitemmodel`
(`categoryModelShowsOnlyTheSelectedCategory`, `categoryModelFollowsTheSourceModel`); the downgrade fixtures of `tst_guest`,
`tst_location` and `tst_session` drop the new column.

**Acceptance:** 3.19 verified on the emulator; what needs a real phone stays listed for milestone 36.

*Implementation Notes:*
- **Files:** `src/guest.h`, `src/database.cpp` (migration 6→7, the guest columns), `src/guesteditor.{h,cpp}` (`SobrietyInvalid` = 128, the eighth parameter), `src/alcoholcalculator.{h,cpp}`, `qml/GuestDialog.qml` (the `thresholdField`); new `src/menucategorymodel.{h,cpp}` and `qml/CategoryBar.qml`; `qml/ItemConfigurationDialog.qml`, `qml/MenuConfigurationScreen.qml`, `qml/ItemPickerDialog.qml`, `qml/Main.qml` (`openItemConfiguration(itemId, category)`); `translations/pivnicek_{cs,en}.ts` (6 new texts).
- **`CMakeLists.txt`:** `src/menucategorymodel.{h,cpp}` in `PIVNICEK_CORE_SOURCES`, `qml/CategoryBar.qml` in `QML_FILES`.
- **New `QML_ELEMENT` types:** `MenuCategoryModel` (creatable from QML, properties `menuItemModel`, `category`, `count`).
- **Verified:** desktop tests 20/20; `all_qmllint`: no new warning (3 of the old 7 remain in `MenuConfigurationScreen.qml`; the 4 of `ItemConfigurationDialog.qml` disappeared with the toolbar extraction); the Debug x86_64 APK builds. *Not verified on the emulator:* the whole of 3.19 (the toolbar on both screens, the threshold field, the earlier sober time).

## Milestone 35c – Confirmation dialogs: OK / Cancel, larger font (`Docs/4.0_pivnicek_phase_4_drinks.txt`) *(done)*

- Every confirmation dialog (`ConfirmDialog`: remove entry, remove last beer, delete item, delete session(s) / locations, *Clear all*, *New session*)
  has the buttons **OK / Cancel** (Czech **OK / Zrušit**) – the action-specific texts ("Remove", "Delete", "Close session") are dropped from the buttons;
  the **title and the message carry the action** (Q42).
- The text of the dialog (title, message, buttons) is **2 steps larger** than now, defined once in `Style` / `ConfirmDialog`, not per dialog (Q42).
  The dialog still fits a small phone and a large system font (the buttons do not clip, the message wraps).
- **Review of the texts** (the author asks for suggestions): read every title and message together with the new OK / Cancel buttons and check that
  they make sense as a question answered by OK / Cancel; the changed wording is applied in both `.ts` files and **listed in the Implementation Notes
  as a proposal** for the author. The Czech wording uses the form "… ?" with the action in the title.
- Files: `qml/ConfirmDialog.qml` and its 11 users, `qml/Style.qml`, `translations/*.ts`; `tst_translations` stays green; `ACCEPTANCE.MD` texts of the dialogs.

**Acceptance:** every confirmation dialog of the application shows OK / Cancel (Czech OK / Zrušit) in the larger font, and the wording was reviewed.

*Implementation Notes:*
- **Files:** `qml/ConfirmDialog.qml` (no `confirmText`; own header; OK / Cancel; sizes from `Style`), `qml/Style.qml` (`baseFontSize`, `fontStep`, `confirmFontSteps`, `confirmFontSize()`), the 6 files that use it (`Main.qml`, `BeerCheckView.qml`, `ItemConfigurationDialog.qml`, `SessionDialog.qml`, `SessionsScreen.qml`, `LocationsScreen.qml`) lost their `confirmText`; `translations/pivnicek_{cs,en}.ts` (Czech *Zrušit* in the `ConfirmDialog` context, 2 new titles).
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types.
- **Proposed wording (applied, for the author's review):** *Clear all* → titles **"Delete all sessions" / "Delete all locations"** (Czech *Smazat všechna posezení / všechny podniky*; the screens keep the *Clear all* button); the *New session* question → title **"Close session"** (*Uzavřít posezení*; the message is unchanged); the other titles and messages already read as questions for OK / Cancel and are unchanged. The input dialogs (location, beer selection, pickers) keep their own buttons (*Zrušit*).
- **Verified:** desktop tests 20/20; `all_qmllint`: 25 warnings before and after (none new); the Debug x86_64 APK checked on the emulator in Czech (the *Close session* dialog: larger title, message and buttons, *Zrušit* / *OK*, Cancel works). Not checked: the other dialogs by hand, the dark theme, a large system font.

## Milestone 35d – Editable session name on the check screen; no sun at counter 0 (`Docs/4.0_pivnicek_phase_4_drinks.txt`) *(done)*

- **The name of the session in the application bar reacts to touch** on both the standard check and the beer check: touching it opens a dialog to **edit the name**
  (the existing `SessionDialog` fields are reused or a smaller name-only dialog is made; Q11 already says that the title opens it – verify what exists first).
  The name is required (not empty after trimming); the date and the location of the active session are not touched here. The new session state (title "New session")
  is not editable.
- **The sun does not appear when the beer counter is 0** (the glass at 0 is empty anyway, 3.14): `BeerGlass` draws the sun, clouds, rain and lightning only with a
  counter greater than 0; when the counter drops back to 0 the sun disappears.
- Tests: the name editing in `tst_session` (trim, empty rejected, saved to the database); the visibility rule is a pure function if it is not a plain binding.

**Acceptance:** touching the session name edits it (both check types, persisted); a beer check with counter 0 shows the glass without the sun.

*Implementation Notes:*
- **Files:** `src/sessioncontroller.{h,cpp}` (`renameSession(name)`: trims, rejects an empty name and the New state, stores through `Database::updateSession`, emits `changed()`), `qml/Main.qml` (the title label is a tap target while a session is active, Accessible button; `sessionNameDialog`), `qml/BeerGlass.qml` (`beerCount`, `weatherVisible`: the sun, clouds, rain and lightning are hidden at counter 0), `qml/BeerEntryArea.qml`; `tests/tst_session.cpp` (3 tests); `translations/pivnicek_{cs,en}.ts` (6 texts in the new dialog).
- **`CMakeLists.txt`:** `qml/SessionNameDialog.qml` added to `QML_FILES`; a smaller name-only dialog was made because `SessionDialog` is the page of a *closed* session (it also has the date and the location). No new `QML_ELEMENT` types in C++.
- **Verified:** desktop tests 20/20; `all_qmllint`: no new warning in the touched files; the Debug x86_64 APK builds and installs; on the emulator (Czech) the touch on the title opens the dialog with the current name and *Zrušit* closes it. Not checked by hand: typing a new name (covered by the unit tests), the glass at counter 0 and the beer check title.


## Milestone 35e – Wine category (`Docs/4.0_pivnicek_phase_4_drinks.txt`) *(done)*

- A **fourth category `wine`** between *Drinks* and *Food* in every category toolbar (`CategoryBar`: the menu configuration screen, the item configuration dialog, the item
  picker) and in the sort order of every item list (beer, drink, wine, food; 3.1, 3.11). Czech **Víno**, icon: a wine glass (new SVG, own copyright). A stored value that
  keeps the existing rows valid and a separate display rank (Q36); no existing data is renumbered.
- **Item fields:** like Beer / Drinks (volume and alcohol required). The **default of a new wine item** is 100 ml and 12 % (Q36; the item configuration defaults
  of 3.18 get a third row).
- **Two pre-configured items:** *Red wine* / *Červené víno* (100 ml, 13 %) and *White wine* / *Bílé víno* (100 ml, 11 %), price empty. They are created **once**:
  on the first start by `MenuSeeder` as before, and **once on upgrade** for a menu that was seeded earlier (a new setting key, e.g. `wine_seeded`; if the user deleted
  the old items they do not come back, and the wine items are not added again after they were deleted). `MD files/MENU_PRESETS.md` gets the two rows.
- A standard check can contain wine entries (category icon in `EntryRow`, the secondary text with volume and alcohol); the **beer check** is touched only by 35g and later.
- Tests: `tst_item`, `tst_menuseeder` (both paths: fresh and upgrade), `tst_menuitemmodel` (sort order, filter by the wine category), `tst_translations`.

**Acceptance:** the Wine category is in all toolbars between Drinks and Food, a fresh and an upgraded menu contain the two wine items once, and a wine entry can be put on a standard check.

*Implementation Notes:*
- **Files:** `src/item.{h,cpp}` (`ItemCategory::Wine = 3`; `ItemData::isValidCategory()` and `ItemData::categoryRank()`: the display rank beer, drink, wine, food is separate from the stored value; wine default 100 ml / 12 % in `forNewItem()`), `src/menuitemmodel.cpp` (sort by the rank, validation of the category), `src/menuseeder.{h,cpp}` (`wineItems()`, the flag `wine_seeded`: one transaction, fresh start gets all 14 items, an already seeded menu gets the two wine items once), `qml/CategoryBar.qml`, `qml/Icons.qml`, new `resources/icons/wine.svg`; `translations/pivnicek_{cs,en}.ts` (*Wine* / *Víno*); tests `tst_item`, `tst_menuitemmodel`, `tst_menuseeder` (fresh and upgrade paths).
- **`CMakeLists.txt`:** `wine` added to `PIVNICEK_ICONS`; no new `QML_ELEMENT` types; no schema change (`category` is an `INTEGER`, the version stays 7).
- **Docs:** `SPEC.MD` 3.1, 3.11, 3.18, 3.19, 2.1, 2.4, section 4; `MENU_PRESETS.md`, `DATABASE.md`, `DECISIONS_RESOLVED.md` (Q36 points to 3.1, 3.18).
- **Verified:** desktop tests 20/20; `all_qmllint`: no new warning (the 25 known ones remain); the Debug x86_64 APK builds. *Not checked on the emulator:* the toolbar with four buttons on a narrow screen, the wine icon.


## Milestone 35f – Average beer consumption time as a property of the beer check (`Docs/4.0_pivnicek_phase_4_drinks.txt`) *(done)*

- **Data model (migration 8, tested with a fixture database of version 7):** `guest_check` gets its own average consumption time: `avg_beer_minutes REAL` and
  `avg_edited_at INTEGER` (Q37). Existing beer checks get the guest's current values.
- **Creation:** when a beer check is created (the type is chosen) the guest's configured value is **copied** to the check. Later changes of the guest dialog
  (3.13) **never change an existing check**; the guest value is only the default for the next beer checks. `guest.avg_edited_at` stays in the schema but is no longer used.
- **Calculation (3.14):** the *A₀* of the formula is the value of the **check**, and the "override" rule (only the records after `avg_edited_at` count) is the same, now
  per check. `BeerRecord`'s pure function is unchanged; `SessionController`, the glass, `AlcoholCalculator` input and `ReminderSchedule` (3.16) read the check's value.
- **Guest dialog (3.13):** the field *Average beer consumption time* now shows and edits the **configured value of the guest** (no longer "the current calculated
  value"); the "only when changed" override logic of 3.14 moves out of the guest dialog. The label / hint says that it is the default for new beer checks.
- The check's value is not editable on the check screen until 35i (the editing dialog); a closed session keeps its value.
- Tests: `tst_database` (migration 8), `tst_guest`, `tst_beerrecord`, `tst_session` (the copy at creation, the guest edit not affecting an existing check), `tst_reminders`.

**Acceptance:** two beer checks started with different guest values keep their own averages; changing the guest value does not change the running check; upgrading keeps the running check's glass and reminders as they were.

*Implementation Notes:*
- **Files:** `src/database.cpp` (migration 8; `checkColumns`, `readGuestCheck`, `insertGuestCheck`, `updateGuestCheck` carry the two columns), `src/guestcheck.h` (`avgBeerMinutes`, `avgEditedAt`), `src/sessioncontroller.cpp` (`calculateAverage()` reads the check; `start()` copies the guest's value into a new beer check and recalculates), `src/guesteditor.{h,cpp}` (shows and stores the configured value as it is; the override logic and the current-average helper are gone), `qml/GuestDialog.qml` (hint under the field), `translations/pivnicek_{cs,en}.ts` (1 text).
- **Tests:** `tst_session` (copy at start, a guest edit leaves a running check alone, two checks keep their own averages, migration 7 → 8 from a fixture), `tst_guest` (the dialog shows and stores the configured value; the check is not touched); the fixtures of older versions in `tst_guest`, `tst_location`, `tst_session` also drop the two new columns. `tst_beerrecord` and `tst_reminders` needed no change (pure functions; the check's value is passed in).
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types. Schema version 7 → 8; the migration sets the values only on beer checks (`type = 2`), other checks read as the default.
- **Verified:** desktop tests 20/20; `all_qmllint`: nothing in `GuestDialog.qml` (the known warnings of other files remain); the Debug x86_64 build compiles. *Not checked on the emulator:* the hint text in the guest dialog and an upgrade of a real version-7 database.


## Milestone 35g – Entries with a history of additions; the beer check as a list of entries; primary entry (`Docs/4.0_pivnicek_phase_4_drinks.txt`) *(done)*

The biggest change of the data model; **the user interface stays as it is** (one beer, one counter) – it is only moved onto the new model.

- **Data model (migration 9, tested with a fixture of version 8 that has a beer check with beers and records, a beer check with beers and no records, a standard check, an empty beer check):**
  - a new table of **addition records of an entry** (`entry_record`: `entry_id` → `check_entry` ON DELETE CASCADE, `added_at` ms UTC) replaces the check-level `beer_record`; **every entry**
    (standard and beer check) has a history (an entry is recorded when it is created with counter 1 and at every "+"; a "−" deletes its last record);
  - the **beer check becomes a list of entries** (`check_entry` rows, like the standard check) and `guest_check.primary_entry_id` marks the primary entry; the migration turns the
    snapshot columns of the beer check (`name`, `price`, `volume_ml`, `alcohol`, `beer_count`) into one primary entry and its `beer_record` rows into its `entry_record` rows
    (the old columns stay, unused: columns are never dropped);
  - **rules** (enforced in C++ and tested): a beer check allows only the categories **beer, wine and drink**; **one entry per item, no duplicates** (the standard check still allows duplicates);
    exactly one primary entry per beer check; **removing the primary entry makes the first entry of the check the new primary entry**; the last entry of a beer check cannot be removed.
- **C++:** `GuestCheck` / `Database` / `SessionController` work with entries and the primary entry; `BeerHistoryModel` reflects the **records of the primary entry**; `last_beer` and the beer
  selection (3.8 rule 1) now choose the first **primary item**, and the selection dialog of the beer check shows **3 categories: Beer, Wine, Drinks** (`CategoryBar` with a restricted category list;
  default selection: the last primary item, else the first item of the first non-empty of the three categories; the beer check offers only these categories, 3.19 rule 4 is replaced).
  The average (3.14, 35f), the glass (3.14) and the reminders (3.16) are calculated from the primary entry's records.
- The session summary (3.9: "12 × Pilsner Urquell Velký") shows the primary entry, with "+ N more" when there are standard entries (wording in Czech and English).
- **`SPEC.MD`:** 2.4 (terminology), 3.8, 3.14, 3.16, 3.7 / 3.9 and section 4; `DATABASE.md` (version 9).
- Tests: `tst_database` (migration 9 from every fixture; the rules above), `tst_session`, `tst_checkmodel`, `tst_beerrecord`, `tst_reminders`; all behaviour tests of the beer check keep passing unchanged.

**Acceptance:** after the upgrade a running beer check looks and behaves exactly as before (counter, history, glass, reminders, closed sessions); the model enforces the rules above.

*Implementation Notes:*
- **Files:** `src/database.{h,cpp}` (migration 9: `entry_record`, `guest_check.primary_entry_id`; the beer columns of `guest_check` are read from and written to the primary entry; `insertCheckEntry` / `removeCheckEntry` / `setPrimaryEntry` enforce the rules of the beer check; `insertEntryRecord`, `entryRecordTimes`, `removeLastEntryRecord`, `checkCounterTotal`; `insertBeerRecord`, `beerRecordTimes`, `removeLastBeerRecord`, `setBeerCount`, `lastBeer` work on the primary entry), `src/guestcheck.h` (`primaryEntryId`; `beer` / `beerCount` are the primary entry), `src/checkmodel.{h,cpp}` (a record for a new entry and every "+", "−" deletes the last), `src/sessioncontroller.{h,cpp}` (beer, wine or drink as the primary item; the check model is reloaded on start; a beer check is empty when the counters sum to 0), `src/sessionmodel.{h,cpp}` (roles `beerCategory`, `moreEntries`).
- **`CMakeLists.txt`:** `src/beermodel.*` renamed to `src/primaryitemmodel.*` (`PrimaryItemModel`, `QML_ELEMENT`: category filter, `offeredCount`, `defaultItemId()`, `defaultCategory()`; the former `BeerModel`); no other change.
- **QML:** `BeerSelectionDialog.qml` (category toolbar Beer / Drinks / Wine), `CategoryBar.qml` (`categories` property), `Main.qml` (`primaryItemModel`), `SessionsScreen.qml` (summary "12 × Pilsner Urquell Velký + 2 more"), `SessionDialog.qml` (icon of the primary category); `translations/pivnicek_{cs,en}.ts` (3 texts).
- **Tests / verified:** new `tests/legacyschema.h` (turns a current database back to version 8); `tst_database` (migration 9 from a fixture with a recorded beer check, a beer check without records, a standard check and an empty beer check; the rules), `tst_checkmodel`, `tst_session`, `tst_sessionmodel`; the fixtures of older versions in `tst_guest`, `tst_location`, `tst_session` call the helper. Desktop tests 20/20, `all_qmllint` without new warnings, Debug x86_64 APK built; on the emulator a version-8 database with running and closed beer checks was upgraded in place (primary entries and records correct) and a wine beer check was started and counted. *Not checked:* an `arm64-v8a` build.

## Milestone 35h – Alcohol calculation and total price from all entries (`Docs/4.0_pivnicek_phase_4_drinks.txt`) *(done)*

- **`AlcoholCalculator`** (3.15) adds the **standard entries**: they are **fully consumed** (`count × volumeMl` each, with their own alcohol %), and their history **does not count** toward the
  average consumption time. The primary entry is counted as now (the newest addition by its consumed fraction, the older ones in full; *Immediate* metering counts it in full). The grams of alcohol are
  summed over the entries before the formula; the start of the elimination is the **first addition record of any entry** of the check (Q38). Without any record the concentration is 0 and the estimate "–".
- **Total price (3.17 rule 9):** the total of the beer check is the **sum over all entries** of `price × count` (an entry without a price counts 0); it is shown when the sum is greater than 0 and
  hidden otherwise; accessible name as before. The standard check still has no total (decision 4).
- `SPEC.MD` 3.15, 3.17 (and decision 4 of `DECISIONS_RESOLVED.md`) are rewritten.
- Tests: `tst_alcohol` (primary + standard entries, Immediate, entries without records, a female / male fixture of known numbers), `tst_session` (the total).

**Acceptance:** the unit tests give the expected concentration and total for a check with a primary entry and standard entries; a check with only the primary entry gives the same numbers as before.

*Implementation Notes:*
- **Files:** `src/alcoholcalculator.{h,cpp}` (`StandardEntry`, `calculateFromGrams`, `alcoholGramsOf`; `estimate()` takes the standard entries and starts the elimination at the first record of any entry), `src/sessioncontroller.{h,cpp}` (`updateEntries()` caches the total and the standard entries with their records; the total is the sum over all entries; the controller reacts to rows added / removed / changed in `CheckModel`).
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types, no QML change.
- **`SPEC.MD`:** 3.15, 3.17 rule 9; `DECISIONS_RESOLVED.md` (key decision 4, Q32, Q38).
- **Tests / verified:** `tst_alcohol` (standard entries in full, grams summed before the formula, elimination from the first record of any entry, entries without records, counter 0, Immediate), `tst_session` (the total over all entries, the standard entries raise the concentration, survive a restart); desktop tests 20/20, Debug x86_64 build; `qmllint` not needed (no QML change). *Not checked:* the emulator and an `arm64-v8a` build (the standard entries cannot be created in the user interface before 35i / 35l).

## Milestone 35i – Check editing dialog (`Docs/4.0_pivnicek_phase_4_drinks.txt`) *(done)*

- **Touching the glass animation** (`BeerGlass` in the entry area, 3.14) opens the **check editing dialog**, a full-screen page like the item configuration dialog (the touch on the glass does not
  count a beer and does not start the gesture of 3.8). The dialog works on a **draft**; nothing changes until the user presses **OK** and confirms in a **confirmation dialog** (the one of 35c,
  which lists the changes: the new average, the added / removed entries, the new primary entry; Q40). *Cancel* / Back discards the draft.
- **Average beer consumption time:** the editable value of the check (the field of the guest dialog, 1–1000 minutes, comma and point, the replace-by-default rule is **not** used here: an invalid value blocks OK
  with a localized message). A changed value is the **override** of 3.14: it becomes the check's *A₀* and only the records after the edit count (`guest_check.avg_edited_at`, Q37).
- **List of entries** (visually the same rows as the standard check, `EntryRow`; Q40): the **primary entry is highlighted**; **touching an entry makes it the primary entry**; a big **"+" row below the list**
  opens the item picker with the 3 categories (Beer, Wine, Drinks) and **adds the entry with counter 1** (an item that is already on the check is not offered / cannot be added twice, Q40);
  an entry is **removed** by the standard check's gestures (long press with a confirmation); removing the primary entry **automatically selects the first entry** as the primary one; **with one entry left it cannot be removed**.
  The counters are shown in the rows but are counted on the check screen (35l), not in this dialog (Q40).
- **Change of the primary entry:** the old primary entry becomes a standard entry (fully consumed, 35h); the glass, the average, the beer history and the reminders now follow the new primary entry's own records.
  An entry that is added by the dialog gets its first addition record at the moment of the confirmation.
- Tests: the draft logic is C++ (`CheckEditor`, `QML_ELEMENT`, unit-tested in `tst_checkeditor`: the rules of 35g in the draft, the change summary, apply / discard), the reminders are rescheduled after a change.

**Acceptance:** the dialog opens from the glass, every change is applied only after OK + the confirmation, the rules of the primary entry hold, the glass / history / total / reminders follow the result.

*Implementation Notes:*
- **Files:** new `src/checkeditor.{h,cpp}` (`CheckEditor`, `QML_ELEMENT` / `QML_UNCREATABLE`, a `QAbstractListModel` that is the draft: entries, primary entry, average text, `begin()`, `setPrimary()`, `addItem()`, `remove()`, `changeSummary()`, `apply()`), `src/sessioncontroller.{h,cpp}` (`CheckEdit`, `applyCheckEdit()`: one transaction, then `reloadEntries()` and the reminders again; `primaryEntryId()`), `src/database.{h,cpp}` (`setCheckAverage()`, `forgetEntryItem()`: lets a removed item be added again in the same edit), `src/menucategorymodel.{h,cpp}` (`excludedItemIds`), `src/main.cpp` (the `checkEditor` initial property).
- **QML:** new `qml/CheckEditDialog.qml` (a page: average field, entries, "+" row, Cancel / OK, the confirmation); `BeerEntryArea.qml` (touch handler on the glass, `editRequested`, excluded from the counting gesture), `BeerCheckView.qml`, `Main.qml` (`checkEditDialog`); `EntryRow.qml` (`showButtons`, `primaryEntry`: highlight and accent bar), `ItemPickerDialog.qml` (`categories`, `excludedItemIds`); `translations/pivnicek_{cs,en}.ts` (16 texts).
- **`CMakeLists.txt`:** `checkeditor.*` in the core sources, `CheckEditDialog.qml` in the QML module; `tests/CMakeLists.txt`: `tst_checkeditor`. New `QML_ELEMENT` type: `CheckEditor`. No schema change (version stays 9).
- **Tests / verified:** `tst_checkeditor` (21 cases: the draft rules, nothing changes before `apply()`, primary change with its own records, added / removed entries, remove and re-add of an item, the average override, total / alcohol / reminders follow, invalid edits are refused as a whole, the picker exclusion); desktop tests 21/21, `all_qmllint` without new warnings; on the x86_64 emulator the dialog was opened from the glass, an item was added, made primary and the average changed, and the confirmation listed the changes and applied them. *Not checked:* an `arm64-v8a` build, the Czech texts on the emulator, the long press removal on the emulator.
- **Decisions in the implementation:** the average field shows the *current calculated* average in whole minutes and is an override only when the typed value differs from it (`avg_edited_at` = the moment of OK; the first record of an added entry, made at that moment, does not count toward the new average); OK without any change just closes the dialog.

#### Milestone 35j – Glass animations by the primary category

- **Two new animated glasses**, vector drawings with their own copyright, in the style of the beer mug (20 states 0…19, `fillState` unchanged): a **drink glass** (a shot glass; primary
  category *drink*) and a **wine glass** (primary category *wine*); the beer mug stays for *beer*. The **emptying animation is based on the primary category** and follows a change of the primary entry at once.
- The sun, the clouds, the rain and the lightning (3.14, 3.17, 35d) stay with all three glasses; the contrast is sufficient in both themes; the accessible name tells the fill in percent (and the kind of the glass).
- The glass component is split so that the sun is shared (`GlassSun.qml`) and the vessel is chosen by the category; the pure state function stays unit-tested.

**Acceptance:** a beer, wine and drink primary entry each show their own glass emptying over the average time; switching the primary entry switches the glass.

*Implementation Notes:*
- **Files:** `qml/BeerGlass.qml` split into `EntryGlass.qml` (state, timer, accessible name, `Loader` of the vessel by `category`), `GlassVessel.qml` (base: `shownLevel`, `filled`, `slice()`, `rib()`), `BeerMug.qml` (the old mug, unchanged drawing), new `WineGlass.qml` and `ShotGlass.qml`, `GlassSun.qml` (sun, clouds, rain, lightning); `qml/BeerEntryArea.qml` (`EntryGlass`, `category`), `src/sessioncontroller.h` (`beerCategory` property of the primary item), `tests/tst_session.cpp`, `translations/pivnicek_{cs,en}.ts` (the new accessible names).
- **`CMakeLists.txt`:** the six new QML files replace `BeerGlass.qml`; no new `QML_ELEMENT` C++ types; no schema change.
- **Verified:** desktop tests 21/21, `all_qmllint` without new warnings (only the known baseline), the x86_64 Debug package on the emulator: the primary entry switched between beer, wine and drink in the check editing dialog and the right glass appeared each time (empty and full state, sun and clouds with the wine and drink glass). *Not checked:* an `arm64-v8a` build, the Czech texts on the emulator, the dark theme.
- **Decisions in the implementation:** the vessels share the scene of 96 × 80 units with the weather on the right; the wine and drink glasses use a neutral glass outline (`#6C8190`, over 4:1 on both themes), the wine is red and the drink amber; the foam exists only on the mug.

#### Milestone 35k – Tally marks of wine and drinks; the tally of all entries

- **New marks** (`resources/marks/`, own copyright, SVG, 5 variants each with small differences in shape and thickness, hand-drawn look): **wine = the letter V**, **drinks = a little man (panáček), painted by hand** (Czech
  tally slang; Q39). Beer keeps the five bars. The shape of a mark is picked at random as in 3.8 rule 3 (a deterministic pseudo-random function, now of the entry and the mark's index within the entry, so a mark never
  changes when other entries change). A mark is still about 2 cm long (the drawing is fitted to the same size).
- **The tally area shows the marks of all entries** of the check (Q39): each entry's marks are drawn with the mark of its category, grouped by entry in the order of the entries on the check; the counting
  **gesture and the "+" button of the check screen still add only to the primary entry** (a mark of the primary category appears); the long press on the counter removes the last mark of the primary entry.
  The sheet rescales so that the marks never overlap (3.8 rule 5) and never cover the total (3.17).
- `BeerMarks` is extended (category → mark set, per-entry seed); `TallyMarks.qml` draws a list of (category, seed) marks; the new SVGs are listed in `CMakeLists.txt` and `THIRD_PARTY_NOTICES` is not touched
  (own artwork).
- Tests: `tst_beermarks` (determinism, the five variants of each of the three sets, stability when another entry changes).

**Acceptance:** beer, wine and drink entries show bars, V's and little men; every set uses all five variants; the layout stays right with many marks.

*Implementation Notes:*
- **Files:** `src/beermarks.{h,cpp}` (three sets of marks: `markSet()`, `mark()`, `marks()`, `source()`, `aspect()`; the seed of `shape()` is now the id of the entry), `src/sessioncontroller.{h,cpp}` (`tallyMarks`: one mark per counted unit of every entry, entry after entry, rebuilt in `updateEntries()`), `qml/TallyMarks.qml` (draws a list of marks; a V and a man are 2/5 wide, a bar 1/5, all in cells of the same width), `qml/BeerCheckView.qml`, `translations/pivnicek_{cs,en}.ts` (the accessible name of the tally is now "%n mark(s)").
- **New resources:** `resources/marks/wine1..5.svg` (letters V) and `drink1..5.svg` (little men), own artwork, 40 × 100 viewBox, ink colour; `CMakeLists.txt` lists the three sets in `PIVNICEK_MARK_FILES`; no new `QML_ELEMENT` types; no schema change.
- **Tests / verified:** `tst_beermarks` (sets, five shapes in each set, the files exist, marks of a whole check, a mark keeps its picture when another entry changes), `tst_session` (the tally of a beer check with a wine entry, a standard check has none); desktop tests 21/21, `all_qmllint` without new warnings, the x86_64 Debug package builds, installs and starts on the emulator; the 15 drawings were rendered side by side and checked by eye. *Not checked:* a mixed tally on the emulator screen (the layout with many marks of the three sets), an `arm64-v8a` build, the Czech texts on the emulator.
- **Decisions in the implementation:** the marks of a beer check made before this milestone may have another shape sequence than before (the seed is the entry, no longer the check); the gesture, the "+" button and the long press still work on the primary entry only.

#### Milestone 35l – Unfoldable list of entries under the primary entry

- **Touching the primary entry** (row 1 of the entry area, 3.14) **unfolds a list of the entries downward; touching it again folds it** (Q41). The list shows the **standard entries** (the primary entry is the row above) with their
  **"+" and "−" buttons**; it **does not allow changing or removing the primary entry**, and it does not allow removing any entry either (that is done in the editing dialog, 35i): "−" stops at 0.
- A "+" on a standard entry records an addition for that entry (35g) and raises the total (35h) and the alcohol concentration (standard entries count as fully consumed); the primary entry keeps its own "+" / "−"
  in row 1. The unfolded list lies over the tally area, is **not part of the gesture area** (3.8 rule 4: swipes in it never count a beer) and scrolls when it does not fit; the beer history (3.14) is
  folded while the list is unfolded, or the two do not overlap on a small screen (the one opened last wins).
- The state (folded / unfolded) is not stored. Haptics, accessibility names and TalkBack actions as for `EntryRow`.
- Tests: the counters of the standard entries (`tst_checkmodel` / `tst_session`); the unfold state is plain QML.

**Acceptance:** the list folds and unfolds, the buttons change the counters, the total and the alcohol concentration follow, and the primary entry cannot be changed or removed there.

*Implementation Notes:*
- **Files:** new `src/standardentrymodel.{h,cpp}` (`StandardEntryModel`, `QML_ELEMENT` / `QML_UNCREATABLE`: a proxy of `CheckModel` without the primary entry; `increment()` / `decrement()` map to the check model, "−" stops at 0), `src/sessioncontroller.{h,cpp}` (the `standardEntries` property; the model follows `primaryEntryId()` at every `changed()`), `tests/tst_standardentrymodel.cpp`, `translations/pivnicek_{cs,en}.ts` (3 texts).
- **QML:** new `qml/StandardEntryList.qml` (the list over the tally, `EntryRow` delegates), `qml/BeerEntryArea.qml` (the row toggles the list, chevron, the whole row is out of the gesture area), `qml/BeerCheckView.qml` (the list under the entry area, mutual exclusion with the beer history, folds by itself), `qml/EntryRow.qml` (`removable`: no long-press removal and "−" disabled at 0).
- **`CMakeLists.txt`:** `standardentrymodel.*` in the core sources, `StandardEntryList.qml` in the QML module; `tests/CMakeLists.txt`: `tst_standardentrymodel`. New `QML_ELEMENT` type: `StandardEntryModel`. No schema change.
- **Tests / verified:** `tst_standardentrymodel` (5 cases: the list without the primary entry, "+" / "−" with records and stop at 0, total and alcohol follow, a new primary entry swaps the rows, the list is empty after the session ends); desktop tests 22/22, `all_qmllint` without new warnings (baseline 28); on the x86_64 emulator the list unfolded and folded, "+" raised the concentration and the tally, and unfolding the beer history folded the list. *Not checked:* an `arm64-v8a` build, the Czech texts and landscape on the emulator, TalkBack.

#### Milestone 35m – Phase 4 UI reduction

Source: `Docs/4.1_pivnicek_phase_4_UI_reduction.txt`; the interpretations are Q43–Q47 (`MD files/DECISIONS.md`).

- **Less text:** the small explanatory texts of the check editing dialog ("Only the beers added…", "Touch an entry to make it the primary one…") and of the guest dialog ("The default for new beer checks…") and the heading *Check* of
  the session dialog are removed; "Average beer consumption time" becomes **"Average consumption time"** in the check editing dialog.
- **Check editing dialog:** *OK* applies the draft at once (no list of changes); *Back* (the arrow, the Android button) and *Cancel* with changes ask **"Discard these changes?"** (with the list) and leave only when confirmed (Q43).
- **Beer check screen:** the **glass row is above the primary entry**, so the list of the standard entries unfolds directly under the entry; the chevron is gone: touching the row unfolds the list, **a touch anywhere outside the list folds it** (Q44).
- **Session dialog:** the date is a read-only line edit in the date format of the language (2.1) that opens the calendar on a touch; Save / Delete are fixed at the bottom; the summary is a separate card with the non-editable list of the
  entries with a counter > 0 (both check types) and the total when it is > 0 (Q45).
- **Bugs:** the category of an existing item cannot be changed in the item configuration dialog (Q46); the tally marks are ordered **by the time of their addition over the whole check**, not entry by entry (Q47).
- Tests: `tst_beermarks` (the order by time), `tst_session` (the tally), `tst_sessionmodel` (the summary of both check types, the total).

**Acceptance:** every point of the author's document works on the emulator; the unit tests pass and `qmllint` reports nothing new.

*Implementation Notes:*
- **Files (C++):** `src/beermarks.{h,cpp}` (`marks()` takes the addition times of every entry and orders the marks by time; a mark without a record comes first), `src/sessioncontroller.cpp` (`updateEntries()` passes the record times), `src/sessionmodel.{h,cpp}` (`entries()` for both check types without the entries with counter 0, new `total()`).
- **Files (QML):** `qml/CheckEditDialog.qml` (`handleBack()`, the discard confirmation), `qml/Main.qml` (`goBack()` asks the page first), `qml/BeerEntryArea.qml` (row order, no chevron, `isOnEntryToggle()`), `qml/BeerCheckView.qml` (the fold on a touch outside), `qml/GuestDialog.qml`, `qml/ItemConfigurationDialog.qml`, `qml/SessionDialog.qml` (reworked).
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types. Translations: the Czech and English `.ts` files (7 new texts, 9 obsolete ones removed).
- **Tests / verified:** 22 of 22 desktop tests pass; `qmllint` adds two warnings of the accepted `Main.qml` kind (a property of the page in `StackView.currentItem`); checked on the x86_64 emulator.

## Milestone 35n – Phase 4 polish and verification *(done)*

- Every point of `Docs/4.0_pivnicek_phase_4_drinks.txt` and `Docs/4.1_pivnicek_phase_4_UI_reduction.txt` was compared with the code and checked on the emulator (both ABIs build; all unit tests pass; `qmllint` clean of new warnings) and what did not match was fixed.
- **Upgrade test:** the milestone 35b package installed, data created, this build installed over it: nothing lost; the check has its own average; the two wine items exist once; the beer check is one primary entry with its history; the reminders are scheduled.
- Life cycle: the process killed with the check editing dialog open and a draft pending; the language and the theme changed at run time on the new screens.
- Review of the translations of Phase 4, the update of `Docs/ACCEPTANCE.MD` for 35c–35m, the rewrite of the leftovers in `DECISIONS_RESOLVED.md` (the *Section* column of Q37 and Q39–Q42 now points to `SPEC.MD` sections, Q40 no longer says that OK asks a question).

**Acceptance:** all points of the author's Phase 4 documents are verified; `SPEC.MD`, `DATABASE.md` and `DECISIONS_RESOLVED.md` describe the behaviour of the code.

*Implementation Notes:*
- **Files:** `qml/CheckEditDialog.qml` (the label is "Average consumption time" without the suffix "(minutes)", as `Docs/4.1` says), `src/checkeditor.cpp` ("New average consumption time: %1 min"), `qml/Main.qml` (a stale comment), `tests/tst_checkeditor.cpp`, `translations/pivnicek_{cs,en}.ts` (2 texts changed), `SPEC.MD` 3.14, `Docs/ACCEPTANCE.MD` (the Phase 4 section), `MD files/DECISIONS_RESOLVED.md`.
- **`CMakeLists.txt`:** unchanged; no new `QML_ELEMENT` types.
- **Verified:** 22 of 22 desktop tests pass; x86_64 and arm64-v8a Debug packages build; `qmllint` reports the 29 known warnings of the older files (`Main.qml`, `CheckScreen.qml`, `MenuConfigurationScreen.qml`, `Style.qml`) and nothing new; upgrade test 35b (database 7) → 35n (database 9) on the x86_64 emulator, see `Docs/ACCEPTANCE.MD`.
- **Left for the author:** the Release arm64 build tree `tmp/Release-android_arm64_v8a` is configured with `--sign` and fails without a keystore (milestone 36); wording questions that are not part of the Phase 4 documents (*beer* in "Add a beer" / "Remove last beer" / the reminder text for a wine or a drink primary entry; the repeated "Discard" of the discard dialog, Q43) are listed in `Docs/ACCEPTANCE.MD`.

## Milestone 35o – Phase 4.2 refactoring: folder structure *(done)*

- Create `src/Entities/`, `src/Repositories/`, `src/Models/` and `src/Services/` and move the existing files with `git mv` (history stays): `Models/` = every `QAbstractListModel` and its bases (`menuitemmodel`, `menucategorymodel`, `checkmodel`,
  `checkeditor`, `standardentrymodel`, `sessionmodel`, `locationmodel`, `primaryitemmodel`, `beerhistorymodel`, `selectablelistmodel`); `Services/` = the stateless logic (`alcoholcalculator`, `beerrecord`, `reminderschedule`);
  `Entities/` = the data classes (`item`, `guest`, `guestcheck`, `session`, `location`); `Repositories/` stays empty until 35q. Everything else (`main`, `database`, `sessioncontroller`, `guesteditor`, `appsettings`, `menuseeder`, `beerfill`,
  `beermarks`, `swiperecogniser`, `notifier`, `localization`, `numberformat`, `haptics`, `aboutinfo`) stays in `src/` (Q58).
- `CMakeLists.txt` and `tests/CMakeLists.txt`: the source lists name the new paths; the four folders are added to `target_include_directories` of the application and of the tests, so `#include "item.h"` keeps working in the code and in the
  tests. **Verify that the generated QML type registration still finds the `QML_ELEMENT` headers** (the comment at the include directories of `CMakeLists.txt` says it includes the headers by name); if not, include the headers with the folder
  prefix instead.
- No code change apart from `#include` and `CMake` lines; the architecture tree of `SPEC.MD` section 4 is rewritten with the folders.

**Acceptance:** both ABIs build, all unit tests pass, `qmllint` is clean, the application behaves exactly as before (a short pass over the check screen, the beer check and the menu on the emulator); `git log --follow` still shows the history of a moved file.

*Implementation Notes:*
- **Files:** 35 files moved with `git mv` (history kept): `src/Entities/` (`item`, `guest`, `guestcheck`, `session`, `location.h`), `src/Models/` (the ten list models and bases, `checkeditor`), `src/Services/` (`alcoholcalculator`, `beerrecord`, `reminderschedule`), `src/Repositories/` (empty, `.gitkeep`); `tests/tst_translations.cpp` now scans `src/` recursively for the `tr()` texts of the C++ classes (otherwise it would have skipped the moved models).
- **`CMakeLists.txt`:** the source list names the new paths; the new variable `PIVNICEK_INCLUDE_DIRS` (`src` and the four folders) is used by the application and, in `tests/CMakeLists.txt`, by every test, so `#include "item.h"` is unchanged everywhere; the generated QML type registration finds the `QML_ELEMENT` headers through it (no folder prefix needed). No new `QML_ELEMENT` types, no change of code apart from the CMake lines.
- **Verified:** desktop build, 22 of 22 desktop tests pass, `qmllint` reports only warnings of the known kinds (30 lines in `Main.qml`, `CheckScreen.qml`, `MenuConfigurationScreen.qml`, `Style.qml`; no QML file changed); the Android Debug packages (x86_64 and arm64-v8a) build.


## Milestone 35p – Phase 4.2 refactoring: entity classes *(done)*

- **One class in one file** in `src/Entities/` for each entity of the basic set: `Options`, `Guest`, `Session`, `Check` (renamed from `GuestCheck`), `Entry` (from `CheckEntryData`), `Category`, `Item` (from `MenuItemData`), plus `Location` (Q53). Every entity has an `id`
  (`Options` has the constant id 1, Q51); a `Category` has the id of its stored value 0–3 and a display rank (Q52); the entities refer to each other **only by id** (`Entry::checkId` / `itemId`, `Check::sessionId` / `guestId` /
  `primaryEntryId`, `Session::guestId`); simple texts (`Session::address`, names) have no class.
- The entities are plain, copyable value classes (copy constructor and assignment defaulted and checked by a `static_assert` / test: a modified copy is how an entity is changed, 35q); **no SQL, no `QSqlQuery`, no Qt Quick / QML types, no
  `QVariantMap`** in them (Q55): the `QML_ELEMENT` / `Q_NAMESPACE` of `ItemCategory`, `toVariantMap()` and the `QVariant` conversions (`ItemData::toOptionalDouble` …) move to `src/Models/` (the QML name `ItemCategory` stays).
- `Entry` keeps the id of its item (`itemId`, -1 = none), its counter, its position, its addition times (`additionTimes`, oldest first; Q54, there is no record entity) and — for now — always the stored values of the item (`ItemValues`: category, name, price, volume,
  alcohol), so the behaviour stays the snapshot of today; `Check` loses `beer` / `beerCount` (the primary entry is read through `primaryEntryId`; the places that used the two fields read the `Entry`).
- **The mapping database ↔ entity is one separate file** (`src/databasemapping.{h,cpp}`): the column lists, reading an entity from a `QSqlQuery` and binding an entity to a prepared statement, one function pair per entity; `Database` (still the access
  layer in this milestone) uses it and keeps no column names of its own. The schema is unchanged (version 9, no migration).

**Acceptance:** the entity headers include no Qt SQL / Qt Quick header (a test greps `src/Entities/` for them, like `tst_licensing` does for the modules); all unit tests pass with the same behaviour; both ABIs build; the data of an existing database
(an upgrade over the 35b / 35n package) loads unchanged.


*Implementation Notes:*
- **Files:** new `src/Entities/` `category`, `entry`, `options` and `check` (renamed from `guestcheck` with `git mv`), `item` rewritten (`ItemValues`, `Item`); new `src/databasemapping.{h,cpp}` (columns, statements, `readX` / `bindX` per entity; `Database` uses it for every entity statement; the partial writes — counter, primary entry, rule queries, the plain `DELETE`s — keep their own SQL until 35r / 35s); `src/Models/variantconversion.{h,cpp}` (the `QVariant` conversions and `toVariantMap`) and `src/Models/itemcategoryqml.h`; the consumers (`SessionController`, models, `MenuSeeder`, `AppSettings` keys) use `Item` / `Entry` / `Check`; `Check` has no `beer` / `beerCount` (`SessionController` reads the primary `Entry`); `Database::options()` / `setOptions()` read and write the `Options` entity (used from 35q on); `Database::checkEntries` fills `Entry::additionTimes` with one extra query. `Session::defaultName` still formats the date with `NumberFormat` (a plain static function; the entity includes no Qt Quick header).
- **`CMakeLists.txt`:** the new sources are in `PIVNICEK_CORE_SOURCES`; `tests/CMakeLists.txt` adds `tst_entities` (the entity headers include no SQL / QML header, plain copyable value classes, the mapping of every entity and of `Options` through a database file); `tests/testhelpers.h` replaces the old "write the beer with the check" call of the tests.
- **New `QML_ELEMENT` types:** none new; `ItemCategory` for QML is now `ItemCategoryQml` (`QML_NAMED_ELEMENT(ItemCategory)`, `Q_NAMESPACE` in `src/Models/itemcategoryqml.h`, values checked by a `static_assert`); the plain `ItemCategory::Value` is in `Entities/category.h`.
- **Verified:** 23 of 23 desktop tests pass; the x86_64 and arm64-v8a Debug builds compile; `qmllint` reports only the known warnings; on the x86_64 emulator the 35o package was replaced by this one with `adb install -r`: the database dump is identical before and after, the running beer check (wine primary entry, tally, total, history, alcohol) is shown as before.

## Phase 4: drinks, wine and the multi-entry beer check (milestones 35c–35n, all done) and the refactoring (35o–35v2)

Sources: `Docs/4.0_pivnicek_phase_4_drinks.txt` (35c–35l), `Docs/4.1_pivnicek_phase_4_UI_reduction.txt` (35m) and `Docs/4.2_pivnicek_phase_4_refactoring.txt` (35o–35v, described in the
section *Phase 4.2: refactoring* below). The questions that interpret the first one, **Q36–Q42** in
`MD files/DECISIONS_RESOLVED.md`, were **confirmed by the author**; the milestones below implement them as written (a later change of a decision changes the milestone).
The interpretations made in 35m (**Q43–Q47**) and those of the refactoring document (**Q48–Q61**) were **confirmed by the author** and are in `MD files/DECISIONS_RESOLVED.md`. The milestones are numbered 35c–35v so that the (optional) release
stays milestone 36. Implement them **in this order** (each one builds on the previous; one milestone per session). Until a milestone is
done, `SPEC.MD` keeps describing the old behaviour; the milestone that finishes a behaviour replaces the text of `SPEC.MD` (and
`DATABASE.md`, `MENU_PRESETS.md`, the architecture tree of section 4). **Exception:** the sub-milestones 35q1–35u3 of Phase 4.2 do not touch the documentation; 35v2 does it for all of them.

## Phase 4.2: refactoring (milestones 35o–35v)

Source: `Docs/4.2_pivnicek_phase_4_refactoring.txt`. It restructures the code (folders, entities, repositories, services) and adds one UI component (`EntryDisplay`). It changes **one behaviour**: open checks follow the
configuration (35t), which replaces key decision 1 of `DECISIONS_RESOLVED.md` ("entries store a snapshot of the item"). Everything else keeps the behaviour of `SPEC.MD` exactly.

**Order.** 35n (the verification of 4.0 / 4.1, done) fixed a verified baseline and the upgrade test that the refactoring is then measured against. 35o and 35p (done) and 35q1–35s2 are pure refactoring steps (no change of behaviour, no schema
change, the schema stays at version 9); every step ends in a building, working application with all unit tests passing. 35t is the only change of behaviour. 35u1–35u3 build the new UI component on the final models and wire it, 35v1 verifies
everything again and 35v2 synchronises the documentation. 35q–35v were split into the atomic sub-milestones of the table (one architectural layer or a small set of files each). One (sub-)milestone per session; the confirmed interpretations behind the milestones are Q48–Q61 in `MD files/DECISIONS_RESOLVED.md`.

**Rules for all of 35o–35v:**

- Qt modules, licences and permissions do not change (`CMakeLists.txt` `target_link_libraries` stays; SPEC 2.5 holds). No new UI text is expected; if some appears it exists in Czech and English (SPEC 2.1).
- The tests of earlier milestones keep their meaning: when an API they call moves, the test is moved to the new API (it tests the same behaviour); no test is dropped without an equivalent. The QML parts have no unit tests, so each
  sub-milestone that touches QML is checked on the emulator and with `qmllint`.
- The classes are not renamed gratuitously: the new names of the author's document are used (`Check`, `Item`, `Entry`, `Options`, `CheckCalculationService`, `AlcoholCalculationService`, `IRepository`, `EntryDisplay`); the QML-visible names
  (`ItemCategory`, `CheckModel`, …) stay unless the sub-milestone says otherwise.
- **Documentation is deferred.** The intermediate sub-milestones (**35q1 through 35u3**, including 35t) must **NOT** update `SPEC.MD`, `MD files/DATABASE.md` or `MD files/DECISIONS_RESOLVED.md` (and not the *Section* column of Q48–Q61); until 35v2 they keep describing the
  state before the refactoring (35t's behaviour included). An intermediate sub-milestone only marks its own row `[x] done` in the table of `MILESTONES.md`; its description stays in this section (it is the source of detail for the later steps) and all descriptions of
  35q1–35v1 are moved to `MILESTONES_ARCHIVE.md` by 35v2. **All documentation updates are done in 35v2** (`SPEC.MD`, `DATABASE.md`, `DECISIONS_RESOLVED.md`, `Docs/ACCEPTANCE.MD`).
- **Atomic steps.** Every sub-milestone is one session, touches one architectural layer or a small set of files, ends in a building application (both ABIs) with all unit tests passing, and is not started before the previous one is done (order: 35q1, 35q2, 35q3, 35r1, 35r2,
  35s1, 35s2, 35t, 35u1, 35u2, 35u3, 35v1, 35v2).

## Milestone 35q1 – Core `IRepository<T>` and `Repositories`

The generic core only: **no SQL, no change of the application** (no model, controller or `Database` code is touched).

- `src/Repositories/irepository.h`: the class template **`IRepository<T>`** (Q56) with the entities in a `std::map<qint64, std::shared_ptr<const T>>` ordered by id; `get(id)` returns `std::shared_ptr<const T>` (null when missing), the content can be iterated
  (`begin()` / `end()`, range-for over the entities), `add(entity)` returns the new id, **`update(copy)`** replaces the entity of that id and `remove(id)` deletes it. Reading is `const` only: an entity is changed by taking a copy,
  changing the copy and calling `update`. **Every `add` / `update` / `remove` writes to the database first** (through the mapping of 35p) and changes the map only when the write succeeded (it returns `false` otherwise, the content is unchanged). The storage
  is a protected virtual hook set implemented per entity, so the template itself knows no SQL. The change notification (a template cannot be a `QObject`) is a non-template `RepositoryNotifier` with the signals `added(id)`, `changed(id)`, `removed(id)` that every
  repository owns; the models connect to it.
- **`Repositories`** (`src/Repositories/repositories.{h,cpp}`): the holder of the repositories and the **global instance** `Repositories::instance()` (Q57); production code uses it, a test installs its own (`Repositories::setInstance` / a scoped helper) and removes it
  afterwards. It is C++ only, QML reaches the data through models and controllers. In this step it holds no concrete repository yet (they are added by 35q2 and 35r1). `Repositories::transaction()` is a RAII scope that groups the writes of several repositories into one atomic
  change (no nesting), as `Database::beginTransaction` does today; it works on a small abstract transaction hook, so that a fake storage can implement it in the tests and the production implementation (delegating to `Database`) can be installed later.

**Acceptance:** unit tests with a **fake storage** (no database): the template (add / get / update with a copy / remove / iteration in id order / a failing write leaves the content unchanged / notifications), `Repositories::instance` / `setInstance` / the scoped helper,
`Repositories::transaction()` (commit, rollback, no nesting); both ABIs build; all earlier tests pass unchanged (nothing else changed).

## Milestone 35q2 – Configuration repositories

The repositories of the configuration entities with their SQLite tests. **The existing models, controllers and the `Database` SQL stay untouched** (the repositories exist beside them and are not used by the application yet).

- Repositories of this milestone, each on `IRepository<T>` and the mapping of 35p: `ItemRepository` (the menu), `CategoryRepository` (read-only, filled in code, no table, Q52), `OptionsRepository` (the one `Options` entity stored in the `setting` table by the mapping; its fields: theme, language, alcohol
  metering, notifications, the id of the last used location, the id of the last beer item and the two seeding flags; Q51), `GuestRepository`, `LocationRepository`. They load everything when the application starts (Q56) — `Repositories` owns them and loads them eagerly.
- The production transaction hook of 35q1 is connected to `Database`.

**Acceptance:** unit tests of each repository on a temporary database file (add / get / update / remove, loading of an existing schema-9 database, notifications, a failing write leaves the content unchanged; `OptionsRepository` reads and writes the `setting` rows exactly as `Database` does today; `CategoryRepository` content);
`Repositories::transaction()` over the real database; the schema stays at version 9; both ABIs build; all earlier tests pass unchanged.

## Milestone 35q3 – Wire configuration models and clean `Database`

- `MenuItemModel`, `MenuCategoryModel`, `PrimaryItemModel`, `LocationModel`, `AppSettings`, `GuestEditor`, `MenuSeeder` and the item / location / guest / options part of `SessionController` read through the repositories and write through `update` of a copy (the models refresh from the `RepositoryNotifier` signals).
- The SQL of these entities leaves `Database`, which keeps the connection, the migrations, the transactions and the generic statements (the SQL of the runtime entities stays until 35r2).

**Acceptance:** the existing tests of the models, the settings, the guest, the locations and the seeder pass on the new API; both ABIs build; on the emulator the menu, the guest dialog, the settings and the locations work and survive a restart; the start of the
application is not noticeably slower (the repositories are loaded eagerly).

## Milestone 35r1 – Runtime repositories

The repositories only; **the models and `SessionController` stay untouched** (the repositories exist beside the old access, not used by the application yet).

- `SessionRepository`, `CheckRepository` and `EntryRepository` on `IRepository<T>` and the mapping of 35p. The addition times of an entry are part of the `Entry` and are written through the mapping: a new tail is inserted, a removed tail deleted (Q54).
- The rules that `Database` enforced for the entries of a beer check (only beer / wine / drink, one entry per item, the first entry is the primary entry, removing the primary entry makes the first entry primary, the last entry cannot be removed; SPEC 3.8) are called from
  the repository through the same code, unchanged, until 35s2 moves them to `BeerCheckRulesService`. The session life cycle stays in `Session` / `SessionController` (the facade of QML).
- Registered in `Repositories` and loaded with it (Q56).

**Acceptance:** unit tests of each repository on a temporary database file (add / get / update / remove, the addition times of an entry, the rules above, notifications, a failing write leaves the content unchanged, a transaction over several repositories); a database written by the previous build is read
unchanged and the schema version stays 9; both ABIs build; all earlier tests pass unchanged.

## Milestone 35r2 – Wire runtime models

- `CheckModel`, `StandardEntryModel`, `CheckEditor`, `BeerHistoryModel`, `SessionModel` and `SessionController` read through the repositories (the check of the active session, its entries, its closed sessions) and write through `update` of a copy; every operation
  that wrote several tables in one transaction (`applyCheckEdit`, starting / closing a session, deleting a session with its checks and entries) uses `Repositories::transaction()`. The models refresh from the `RepositoryNotifier` signals.
- `Database` no longer contains any entity-specific method: only the connection, the migrations (never edited), the transactions and the generic execution used by the mapping.

**Acceptance:** all tests of the database, session, check, check editor, session model and standard entry model are moved to the repositories and pass; a database written by the previous build is read unchanged and the schema version stays 9; both ABIs build; on the emulator
a full session (start, beers, entries, the editing dialog, closing, the session dialog, deleting) works and survives killing the process in each state.

## Milestone 35s1 – Pure calculation services

`src/Services/`: **stateless** classes (no members, no global access: everything they need is passed in), each with unit tests. No behaviour changes; callers are changed only as far as the move of an existing class requires.

- **`CheckCalculationService`**: the total of a check (the sum over its entries of `price × count`, an entry without a price counting 0; SPEC 3.17 rule 9). New; it replaces the places that each sum the entries today (the beer check total of `SessionController`,
  the total of `SessionModel::total`, Q45) — the replacement itself is done by 35s2.
- **`AlcoholCalculationService`**: the formula of SPEC 3.15 (the current `AlcoholCalculator`, same numbers, taking the `Entry` and `Guest` entities).
- the existing pure logic is moved under the same rule: the **average beer consumption time** (from `beerrecord`) and the **reminder schedule** (`reminderschedule`); they are renamed `…Service` only where that fits (Q58). `BeerFill`, `BeerMarks`, `SwipeRecogniser` are presentation helpers and stay in `src/`.

**Acceptance:** the unit tests of the alcohol calculation, the average and the reminders pass unchanged in their numbers (moved to the new classes); new tests of the total (an entry without a price, price 0, several entries, an empty check); both ABIs build; all earlier tests pass.

## Milestone 35s2 – `BeerCheckRulesService` and cleanup

- **`BeerCheckRulesService`** (`src/Services/`): the rules of the beer check listed in 35r1 (only beer / wine / drink, one entry per item, the first entry is the primary entry, removing the primary entry makes the first entry primary, the last entry cannot be removed), moved out of the repository code (they work on
  the repositories passed to them, inside a transaction). The repositories keep only storage.
- `SessionController`, `CheckEditor` and the models call all the services (35s1 and this one); `CheckCalculationService` replaces every sum of entries; no formula or business rule is left in a model, a repository or QML.

**Acceptance:** the rules of the beer check have a test for each rule (including refusing a duplicate item, food, removing the last entry, removing the primary entry); all earlier tests pass in their numbers; both ABIs build; on the emulator the alcohol concentration, the sober time, the total, the reminders and the check editing dialog behave as before.

## Milestone 35t – Open checks reflect the configuration

The one change of behaviour of Phase 4.2 (Q48–Q50). It replaces key decision 1 of `DECISIONS_RESOLVED.md`, SPEC 3.1 / 3.8 / 3.14 where they say "snapshot", and the notes of `DATABASE.md` — **those documents are rewritten by 35v2**, not by this milestone (see the rules above).

- **Open check = the check of a session that is not closed** (the *new session* and *active* states, SPEC 2.4). Its entries show the **current** name, price, category, volume and alcohol of the item they refer to by `itemId`: editing an item in the menu configuration screen
  changes the entry on the check screen, in the beer check (the name, the volume and the alcohol of the primary entry, the alcohol concentration and the sober time, the total) and in the check editing dialog at once. The models refresh from the
  `RepositoryNotifier` of `ItemRepository` (35q).
- **Closing the session freezes its entries**: when *New session* closes a session, every entry of its check stores the current values of its item (`ItemValues`: name and price as the author's document says, and also the category, volume and alcohol, which the closed
  session shows, Q48) and from then on the entry shows only these values; the later editing or deleting of the item never changes a closed session. Closing and freezing are one transaction.
- **Deleting an item that an open check uses** (Q49): allowed; the entries that refer to it first store the current values of the item (as at closing) and lose the `itemId` (the entry stays, exactly as today), so the check keeps showing it. An entry that has no item (an item deleted in
  an earlier version, a migrated entry) keeps its stored values; the data of an existing database needs no migration (the snapshot columns exist since version 1).
- Unchanged on purpose (Q50): the average beer consumption time of the check (Q37, copied from the guest when the beer check starts), the category of an existing item (it cannot be changed, Q46, so the glass and the marks never change under an open check), the addition
  records and the tally; the rule "one entry per item" works on `itemId`. An edit of the volume or the alcohol of an item changes the alcohol calculation of the open check retroactively (all its counted beers); an edit of the price changes its total.
- The confirmation text of deleting an item (if it promises that checks keep the item) is updated in the code (Czech and English); `SPEC.MD`, `DECISIONS_RESOLVED.md` (key decision 1 rewritten: the snapshot note added with the confirmation of Q48 is replaced by the final text) and `DATABASE.md` are left to 35v2.

**Acceptance:** unit tests: editing an item changes the entry, the total and the alcohol estimate of an open check; closing freezes the five values and a later edit / delete does not change the closed session; deleting an item used by an open check keeps the entry; an upgrade
from an existing database (open check with entries whose item was edited after they were added: they now show the current item; closed sessions unchanged). On the emulator: edit the price of an item on a running standard check and a running beer check, close the session, edit the item again, open the
session dialog.

## Milestone 35u1 – Unified model roles and `EntryDisplay.qml`

The component and the roles only; **no screen uses `EntryDisplay` yet** (the screens are wired by 35u2 and 35u3).

- **Common roles (Q60).** `CheckModel`, `StandardEntryModel`, `CheckEditor` and the model of the closed summary get the same role names of an entry: `entryId`, `category`, `name`, `volumeMl`, `alcohol`, `count`, `primary`. The QML that reads these models today is changed to the new role names so that
  every screen keeps working unchanged.
- **`EntryDisplay`** (`qml/EntryDisplay.qml`, uses the shared row delegate of `EntryRow`): the one component that shows entries wherever entries are shown (Q60): the standard check screen, the unfolded list of the standard entries of the beer check, the list of the check editing
  dialog and the summary of a session in the session dialog. (The primary entry row with the glass of the beer check area is one row of the same delegate, and the tally is not a list of entries: both stay, Q60.)
- It shows a list of entries (the model is any model with the common roles above), highlights the primary entry
  when there is one, and shows the check total when the option says so. It **has no scrollbar and does not scroll** (a column of rows, its height is its content, Q61): the parent (a `Flickable`) scrolls, keeping the rules of SPEC 3.3 (no bounce, moves only when the entries do not fit, scrolls to the entry that was just added).
  It reports the touches as signals (`entryClicked`, `entryLongPressed`, `incrementRequested`, `decrementRequested`, `addRequested`, each with the entry id).
- **Modes are not an enum.** The behaviour is controlled by independent options, each a `bool` property (Q59): `readOnly` (no "+" / "−" buttons), `removable` ("−" at 0 and the long press remove the entry), `noFood` (the picker offers beer, drinks and wine only), `uniqueItems` (one entry per item, the picker hides the
  items already present), `highlightPrimary`, `selectablePrimary` (a touch makes the entry primary), `showCategoryIcon`, `showAddButton` (the empty row with the big "+" that opens the item picker), `hideEmptyEntries` (counter 0 not listed), `showTotal`. The three modes are
  only combinations, set by the screens (35u2 and 35u3), which must keep today's behaviour:

  | Option | Standard check | Beer check (the list under the primary entry) | Closed check | Check editing dialog |
  |--------|----------------|-----------------------------------------------|--------------|----------------------|
  | `readOnly` | no | no | **yes** | **yes** (counters are counted on the check screen) |
  | `removable` | yes | no | – | yes (long press) |
  | `noFood` / `uniqueItems` | no / no | – (no add) | – | yes / yes |
  | `highlightPrimary` / `selectablePrimary` | no / no | no / no | no / no | yes / yes |
  | `showCategoryIcon` | yes | yes | yes | yes |
  | `showAddButton` | yes | no | no | yes |
  | `hideEmptyEntries` | no | no | yes | no |
  | `showTotal` | **no** (SPEC 3.17, key decision 4) | no (`BeerTotal` stays on the tally) | yes (Q45) | no |

  The business rules behind `noFood` and `uniqueItems` are enforced by the services of 35s, not by the component.

**Acceptance:** `qmllint` clean (including the new file, registered in the `qt_add_qml_module` of `CMakeLists.txt`); the unit tests of the models pass on the new role names; both ABIs build; on the emulator every existing screen still looks and behaves exactly as before (the component is not used yet).

## Milestone 35u2 – `EntryDisplay` on the main screens

- `CheckScreen` and `StandardEntryList` use `EntryDisplay` (the columns *Standard check* and *Beer check (the list under the primary entry)* of the table in 35u1); their own list code is removed. The parent `Flickable` scrolls, keeping the rules of SPEC 3.3 (no bounce, moves only when the entries do not fit, scrolls to the entry that was just added).

**Acceptance:** `qmllint` clean; on the emulator both screens behave exactly as in `Docs/ACCEPTANCE.MD` (the list of the standard check with "+", "−", long press, the big "+" and the picker; the folding list of the beer check with its fold rules); long lists scroll through the parent only, with no bounce;
the screens look the same in both themes, both languages, portrait and landscape; both ABIs build; all unit tests pass.

## Milestone 35u3 – `EntryDisplay` in the dialogs and removal of the old QML

- `CheckEditDialog` and the summary in `SessionDialog` use `EntryDisplay` (the columns *Check editing dialog* and *Closed check* of the table in 35u1); their own list code and the duplicated row code of the summary are removed; `EntryRow` becomes an internal part of `EntryDisplay`.
- The obsolete QML row / list code is deleted (nothing outside `EntryDisplay` draws an entry row any more, except the primary entry row of the beer check area and the tally, Q60).

**Acceptance:** `qmllint` clean; on the emulator the dialogs behave exactly as in `Docs/ACCEPTANCE.MD` (the editing dialog with the highlight, the touch to
choose the primary entry, the long press to remove, the big "+"; the session summary with the counters and the total); long lists scroll through the parent only, with no bounce; the dialogs look the same in both themes, both languages, portrait and landscape; both ABIs build; all unit tests pass.

## Milestone 35v1 – Code, tests and emulator verification

No documentation is changed here (that is 35v2).

- All unit tests pass, both ABIs build, `qmllint` is clean; the repositories, the services and the entities have no leftover of the old access layer (`Database` has no entity-specific method; no model reads the database directly; no business rule outside `Services/`).
- A review of the comments in the code that still name the old classes (`GuestCheck`, `MenuItemData`, `AlcoholCalculator`, `Database::…`) and their correction.
- **Regression pass** of everything that 35n verified (the baseline) on the emulator, and the **upgrade test** again: install the 35n package, create data (beer check with entries and records, standard check, closed sessions, changed settings), install this build over it: nothing is lost,
  the open check follows the menu, the closed sessions are unchanged, the reminders still work, killing the process in every state loses nothing.

**Acceptance:** all unit tests pass on both ABIs, `qmllint` is clean, the regression pass and the upgrade test are done on the emulator with the result noted in the commit message / the notes of the milestone; the folder structure, entities, repositories, services and `EntryDisplay` are the ones of `Docs/4.2_pivnicek_phase_4_refactoring.txt`.

*Implementation Notes:*
- **Files:** the comments of `src/Entities/location.h` and `session.h` (the repository, not `Database`, stores them); the test helpers `guestCheck` / `guestCheckOf` / `insertGuestCheck` / `updateGuestCheck` renamed to `checkById` / `checkOf` / `insertCheck` / `updateCheck` (`tests/testhelpers.h` and its callers). `CMakeLists.txt` and the QML are unchanged; no new `QML_ELEMENT` types. A search found no other leftover of the old names and no SQL, business rule or direct database access outside `Repositories/`, `Services/` and `Database`.
- **Verified:** desktop tests 28/28 (`ctest --timeout 15`), `x86_64` and `arm64-v8a` Debug builds clean; `all_qmllint` reports only the 26 warnings of `Main.qml`, `MenuConfigurationScreen.qml` and `Style.qml` that existed before 4.2 (files untouched since 35n).
- **Upgrade test (emulator, x86_64):** the 35n package (built from commit 51c092d) with a beer check (3 × large, small, wine, tally records), a closed standard check, a closed beer check, dark theme and immediate metering; the current build installed over it: the database dump was identical (schema 9), the settings and the three reminder alarms survived, the open check followed an edited menu item (small beer 300 → 250 ml) while the closed session kept 300 ml, a process kill right after adding a beer lost nothing and the reminders were rescheduled.

## Milestone 35v2 – Final documentation sync *(done)*

The only milestone of Phase 4.2 that changes the documentation; it describes the final code, including everything that 35q1–35u3 left undocumented. No code changes.

- `SPEC.MD`: section 2.4 terminology (*Menu* is the content of the item repository, *open / closed check*, *Options*); section 4 architecture and the test list; the "snapshot" text of 3.1 / 3.8 / 3.14 replaced by the behaviour of 35t (no leftover of the "snapshot" text).
- `MD files/DATABASE.md`: the notes about the access layer and the notes about the snapshot columns (35t).
- `MD files/DECISIONS_RESOLVED.md`: the *Section* column of Q36–Q42 and Q48–Q61 points to `SPEC.MD` sections instead of milestone numbers; key decision 1 is rewritten (the snapshot note added with the confirmation of Q48 is replaced by the final text).
- `Docs/ACCEPTANCE.MD`: updated for 35o–35u.
- The descriptions of 35q1–35v1 (with their *Implementation Notes*) are moved to `MILESTONES_ARCHIVE.md`; only the table rows stay.

**Acceptance:** `SPEC.MD`, `DATABASE.md`, `DECISIONS_RESOLVED.md` and `Docs/ACCEPTANCE.MD` describe exactly the code and the behaviour of the application (including 35t); no milestone number is left in the *Section* column of Q36–Q61.

*Implementation Notes:*
- **Files:** `SPEC.MD` (2.4 terminology: *Menu*, *open / closed check*, *Options*; 3.1 / 3.8 / 3.9 / 3.14 / 3.15 / 3.17 the snapshot text replaced by the behaviour of 35t and the class names `AlcoholCalculationService`, `Item::forNewItem`; section 4: architecture, the data flow, `EntryDisplay` and its options, the test list), `MD files/DATABASE.md` (the access layer, the values of an entry in open and closed checks), `MD files/DECISIONS_RESOLVED.md` (key decision 1 rewritten, the *Section* column of Q48–Q61), `Docs/ACCEPTANCE.MD` (the Phase 4.2 checklist).
- **Moved:** the descriptions of 35q1–35v1 (with their notes) and the rules of Phase 4.2 are here; `MILESTONES.md` keeps only the table rows and the optional milestone 36.
- No code, `CMakeLists.txt` or `QML_ELEMENT` change.

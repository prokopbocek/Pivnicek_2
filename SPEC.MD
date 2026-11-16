<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Specification

> Copyright © 2026 Prokop Bocek. Created by Prokop Bocek.

## 1. Overview

**Pivníček 2.0** is an upgraded version of the old Android application *Pivníček*, which is no longer available on
Google Play for modern phones. It is a simple "restaurant check" (tab) that lets the user add beers, drinks and
food, and keep a counter for each of them. Items are configured by the user in the menu configuration screen.
The check is persistent and is restored the next time the application starts.

The work is divided into two phases:

- **Phase 1** (milestones 0–8, **done**): the check screen with a standard check, the menu configuration screen,
  persistence, Czech / English, polish.
- **Phase 2** (milestones 9–20, see section 5; **9–16 done**, the rest planned): licence compliance for the free Qt licence and an
  *About* screen; a simplified Menu and a settings screen; a pre-configured menu; and the concepts of *guest*,
  *session* and a second type of check, the *beer check* with hand-drawn tally marks.
  Its requirements come from the author's document `Pivnicek_phase_2.txt`, which is merged into this specification.

The terminology of section 2.4 is used throughout this document (the text of the finished milestones 0–8 uses the
earlier names; section 2.4 maps them).

### 1.1 Technology

| Area            | Decision                                                                                  |
|-----------------|-------------------------------------------------------------------------------------------|
| Language        | C++17 (or newer) for logic and data, QML for UI                                           |
| Framework       | Qt 6.12.0 (installed in `C:\Qt\6.12.0`), Qt Quick + Qt Quick Controls 2, Qt SQL, Qt LinguistTools |
| Build system    | CMake (Qt-bundled CMake/Ninja from `C:\Qt\Tools`), `qt_add_executable` + `qt_add_qml_module` |
| Target OS       | Android only (for now)                                                                    |
| Persistence     | SQLite via Qt SQL (`QSQLITE` driver), file stored in `QStandardPaths::AppDataLocation`    |
| Languages       | Czech and English; the default follows the system language (see 2.1)                       |
| Licence of Qt   | Free **LGPLv3** licence only: no GPL-only / commercial-only Qt modules (see 2.5)          |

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
- **The language follows the system by default** (Phase 2 rule, replaces the earlier "Czech is the default"):
  **Czech if the system language is Czech, English otherwise.** The user can override it in the settings screen
  (3.5), and the choice is remembered. The default `QLocale` follows the chosen language, so numbers are formatted
  accordingly. *(Phase 1, milestones 0–8, implemented "English if the system language is English, Czech
  otherwise"; milestone 12 changed this, see question Q1 in section 6.)*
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

### 2.4 Terminology

These terms are used in the specification, in the user interface and (where practical) in the code. They come from
the author's Phase 2 document.

| Term | Meaning |
|------|---------|
| **Menu configuration screen** | The screen where the items are configured. Opened from the main menu entry **Menu**. |
| **Main menu** | The dropdown menu in the top right corner of the application bar (hamburger icon). |
| **Check screen** | The main screen, where entries are added to / removed from the check. |
| **Configuration entity** | An entity that has exactly one instance in the system, generated by configuration or pre-configured: category, item, menu, guest. |
| **Item configuration dialog** | The dialog where an item is edited (today implemented as a full-screen page, `ItemEditForm`). |
| **Category** | A pre-configured configuration entity; at this time one of `{beer, drink, food}`. |
| **Item** | A configuration entity that belongs to one of the categories (name, price, volume, alcohol). |
| **Menu** | A configuration entity: the list of items. |
| **Check** | A runtime entity representing a real check in a pub. There are two types: **standard check** (the current functionality: multiple entries, each with a counter) and **beer check** (one beer only, advanced beer functionality, see 3.8). |
| **Entry** | A runtime entity: an instance of an item on a check (with a counter). |
| **Guest** | A configuration entity representing the owner of a check; it belongs to a session. At least one guest exists implicitly in the system. A guest can have one or more checks of one or both types. |
| **Session** | A runtime entity representing a whole event in the pub, like one evening; it can consist of one or more guests. It has a **date**, an optional **address** and a **name**. At least one active session exists implicitly in the system (see below). |

**Session states.**

- **New session** – the initial state. It contains implicitly one guest with one empty check; the type of that
  check is *unknown*. The session stays in this state until the user starts it (by choosing the type of the check).
- **Active** – the session was started: it got the current date, a name (by default the current date in
  `yyyy-mm-dd` format) and the proper check type (standard or beer).
- **Closed** – the session was closed (by pressing *New session*, which also creates a fresh session in the
  *new session* state). Closed sessions are kept and can be edited or deleted (3.9).

**Mapping of earlier names** (used in the text of milestones 0–8 and in the code):

| Earlier name | Term of this specification |
|--------------|----------------------------|
| Menu Configuration screen / `MenuConfigPage` | menu configuration screen (`MenuConfigurationScreen`, milestone 10) |
| toolbar menu / hamburger menu | main menu |
| main screen / `CheckPage` | check screen (`CheckScreen`, milestone 10) |
| check row / `CheckRow` | entry (`EntryRow`, milestone 10) |
| configured item / menu entry | item |
| item form / `ItemEditForm` | item configuration dialog (`ItemConfigurationDialog`, milestone 10) |
| "Clear Check" | replaced by **New session** (milestone 15) |

### 2.5 Licensing: the free (open-source) licence of Qt

The application is **freeware** and uses Qt under the free **GNU LGPL version 3** (the installed Qt is the
open-source edition: `C:\Qt\licenseInfo.txt` says `License type [Opensource]`). This brings obligations, which this
section turns into rules. *(This is an engineering checklist, not legal advice.)*

#### 2.5.1 Rules

1. **Only Qt modules that are available under the LGPLv3 may be used.** Modules that Qt offers only under the
   GPL (or commercially) must **not** be linked, imported from QML, deployed in the package, or added later.
   The licence of a module is the `SPDX-License-Identifier` in its headers (`C:\Qt\6.12.0\<kit>\include\<Module>`):
   `… OR LGPL-3.0-only …` is allowed; `LicenseRef-Qt-Commercial OR GPL-3.0-only` is **not**.
   Checked on the installed Qt 6.12.0:
   - **Allowed** (and used): Core, Gui, Network, OpenGL, Qml (+ QmlMeta, QmlModels, QmlWorkerScript, QmlIntegration),
     Quick (+ QuickLayouts, QuickShapes, QuickEffects, QuickTemplates2, QuickControls2 with its styles), Sql, Svg;
     build and test tools: LinguistTools, Test.
   - **Forbidden (GPL-only in this installation):** Qt Charts (+ ChartsQml), the whole **Qt Quick 3D** family
     (Quick3D, Quick3DUtils, Quick3DRuntimeRender, Quick3DParticles, Quick3DXr, Quick3DHelpers, Quick3DAssetUtils,
     Quick3DAssetImport, Quick3DIblBaker, Quick3DGlslParser), **Qt Quick Timeline**, **Qt Network Auth**, and the
     Qt Designer / QML tooling libraries. Any other add-on must be checked before it is used.
2. **Qt is linked dynamically** (the default on Android: `libQt6*.so` inside the package). Never link Qt statically,
   and do not modify Qt. (If Qt is ever modified, the modifications must be published under the LGPL.)
3. **Release packages must not contain the QML tooling (debugging) plugins.** `androiddeployqt` bundles Qt's
   `qmltooling` plugins by default, even in a Release build, and one of them (`qmldbg_quick3dprofiler`) pulls in
   `libQt6Quick3DUtils`, which is **GPL-3.0-only**. *(Verified on the current project: the Release APK contained
   `libQt6Quick3DUtils_arm64-v8a.so` and 13 `qmldbg_*` plugins.)* The remedy was verified in a scratch build:
   `qt_import_plugins(pivnicek EXCLUDE_BY_TYPE qmltooling)` for every configuration except Debug removes all of
   them. **Debug packages (which still contain them) must never be distributed.**
4. **The About screen (3.6) shows** the application name, version and copyright; the freeware terms of the
   application; **"Built with Qt"** with the Qt version and the addresses from which Qt can be downloaded
   (source code included); that Qt is used under the LGPLv3; the **complete text of the LGPLv3 and of the GPLv3**
   (the LGPL is an additional permission on top of the GPL and refers to it); and the notices of the third-party
   code inside Qt and of the C++ runtime.
5. **Source code of Qt:** because unmodified Qt is used, a link to Qt's official source archive is sufficient:
   `https://download.qt.io/official_releases/qt/6.12/6.12.0/single/qt-everywhere-src-6.12.0.tar.xz`
   (and the module archives under `…/6.12.0/submodules/`); general download page `https://www.qt.io/download-open-source`
   (all three addresses were reachable on 2026-11-15). The addresses are checked again at every release, and the
   source archive of the exact version should be kept with the release artifacts in case the link disappears.
6. **The freeware terms of the application must not forbid what the LGPL grants:** replacing the Qt libraries
   with a modified version of the same Qt, and reverse engineering to the extent needed to debug such
   modifications. The terms apply to the application's own code only.
7. **Third-party notices.** Qt contains third-party code (for example FreeType, HarfBuzz, libpng, libjpeg,
   PCRE2, zlib, SQLite) and the package contains the LLVM C++ runtime (`libc++_shared.so`). Their licence notices
   are collected into `LICENSES/THIRD_PARTY_NOTICES.txt` and shown in the About screen. The list is generated from
   the SPDX / SBOM files that Qt installs for the used modules (`C:\Qt\6.12.0\android_arm64_v8a\sbom\qtbase-6.12.0.spdx.json`,
   `qtdeclarative-…`, `qtsvg-…`) and from Qt's documentation page *Android GNU C++ Run-time Licensing*
   (`C:\Qt\Docs\Qt-6.12.0\qtdoc\android-runtime-licensing-notes.html`).
8. **Trademarks:** "Qt" is named only factually ("Built with Qt"). The Qt logo is not used unless Qt's brand
   guidelines are followed, and nothing suggests that The Qt Company endorses the application.
9. **The Qt version is pinned** (6.12.0). Changing it re-opens this checklist: licences of modules can differ
   between versions.

#### 2.5.2 Verification (automated where possible)

- **Module allow-list test:** a unit test (`tst_licensing`) reads the `find_package(Qt6 … COMPONENTS …)` lists of
  all `CMakeLists.txt` files and fails when a component is not on the allow-list of rule 1.
- **Package audit:** `build.ps1 -CheckLicenses` (and the release milestone) opens the built `.apk` / `.aab` and
  fails when it contains a `libQt6*.so` that is not on the allow-list, or any `Quick3D` / `qmldbg` file.
  The audit is run on Release packages; it is also run once on a Debug package to show that it detects the
  problem (negative test).
- **Texts:** a unit test checks that the licence texts and notices bundled into the application are not empty and
  that the LGPLv3 text starts with the expected title.

#### 2.5.3 Other things the Phase 2 document did not mention (found while checking)

These were found while turning the free licence into rules; they are included in the milestones.

1. **A GPL-only library was in the package** (`libQt6Quick3DUtils`, via the QML tooling plugins; see rule 3).
   This was the one real violation risk. Fixed by milestone 9.
2. **Debug builds must not be shipped** (they contain the tooling plugins and a QML debug server).
3. **The package asks for permissions the application does not need:** `INTERNET`, `ACCESS_NETWORK_STATE` and
   `WRITE_EXTERNAL_STORAGE` (added by Qt's Android deployment because Qt Network is linked). Remove them
   (`tools:node="remove"` in the manifest) and verify; this is also needed for an honest privacy statement.
4. **Personal data.** Phase 2 stores guest name, age, gender and weight. They stay on the phone (no network), but
   the privacy statement / Google Play *Data safety* form must say so, and the About screen should mention it.
5. **Licence texts** must be bundled in full (LGPL-3.0 and GPL-3.0), and the repository gets a `LICENSES/`
   folder (own freeware terms, LGPL-3.0, GPL-3.0, third-party notices). The own files keep the "created by
   Prokop Bocek" header (2.2); `COPYRIGHT` points to `LICENSES/`.
6. **The freeware terms** are the text of 3.6, confirmed by the author (question Q18, 2026-11-15); no contact
   address.
7. **If the author later wants a closed-source or statically linked build, or a GPL-only Qt module**, a commercial
   Qt licence is required; the rules above are what the free licence permits.
8. **`libc++_shared.so`** (LLVM) is bundled: its notice is part of the third-party notices (rule 7).
9. **The AndroidManifest template** in `android/` is derived from Qt's template; the comment at
   its top says so. Whether Qt's template files carry a licence of their own is to be checked in the Qt sources.

## 3. Functional specification

Sections 3.1–3.6 describe the application as it is after milestones 9–13 (Phase 1 behaviour plus the changes of the
Phase 2 document); sections 3.7–3.9 describe the guest / session / beer check functionality of milestones 14–19.
Changes to the behaviour implemented in milestones 0–8 are marked **[changed]**, new functionality **[new]**.

### 3.1 Categories and items

A **category** is a pre-configured configuration entity: `beer`, `drink` or `food`. An **item** belongs to exactly
one category:

| Field       | Beer / Drinks                          | Food            |
|-------------|----------------------------------------|-----------------|
| Category    | `beer` / `drink` / `food` (required)   | `food`          |
| Name        | text, required, non-empty              | text, required  |
| Price       | decimal ≥ 0, **may be empty**          | decimal ≥ 0, may be empty |
| Volume (ml) | integer > 0, **required**             | *not used*      |
| Alcohol (%) | decimal 0–100, **required** (enter 0 for a soft drink) | *not used* |

**Default item** offered by the item configuration dialog when a new item is created: category **Beer**, name
**"Pilsner Urquell"**, alcohol **4,7 %**, volume **500 ml**, price **empty**. Selecting the *Food* category hides
the volume and alcohol fields (and their values are not stored).

**Pre-configured menu [new].** On the first start the menu is filled with these items (price empty). They are
ordinary items: they can be edited and deleted, and they are created **only once** (deleting them does not bring them
back).

| Category | Name (as specified, Czech) | Volume | Alcohol | English name (decided, question Q3) |
|----------|-----------------------------|--------|---------|---------------------------------------|
| beer  | Pilsner Urquell Velký | 500 ml | 4,7 % | Pilsner Urquell Large |
| beer  | Pilsner Urquell Malý  | 300 ml | 4,7 % | Pilsner Urquell Small |
| drink | Zelená Velká          | 40 ml  | 19 %  | Zelená Large |
| drink | Zelená Malá           | 20 ml  | 19 %  | Zelená Small |
| drink | Rum Velký             | 40 ml  | 37,5 % | Rum Large |
| drink | Rum Malý              | 20 ml  | 37,5 % | Rum Small |
| food  | Guláš                 | –      | –     | Goulash |
| food  | Smažák                | –      | –     | Fried cheese (Smažák) |
| food  | Steak                 | –      | –     | Steak |
| food  | Salát                 | –      | –     | Salad |
| food  | Pizza                 | –      | –     | Pizza |
| food  | Hamburger             | –      | –     | Hamburger |

*(The document spells the beer "Plisner"; the brand is spelled "Pilsner", which is used here: question Q2.)*

### 3.2 Menu configuration screen and item configuration dialog

- The **menu configuration screen** lists all items of the menu (sorted by category, then by name, with the
  category icon). Its title and its entry in the main menu are simply **"Menu"** – the same word in Czech and in
  English – with the standard edit (pencil) icon **[changed: was "Menu Configuration" / "Nastavení nabídky"]**.
- **Add** an item (the "+" button at the end of the list), **edit** an item (tap on it), **delete** an item (button
  in the item configuration dialog, with a confirmation). Validation messages are localized.
- A **"Go to check"** button (Czech: "Přejít na účet") at the bottom of the screen navigates to the check screen
  **[new]**.
- **Back** (the arrow in the application bar and the Android back button) on the menu configuration screen returns
  to the check screen.
- **Back from the item configuration dialog goes to the check screen**, not to the menu configuration screen
  **[changed]**. (Saving or deleting an item returns to the menu configuration screen; question Q6.)
- If the user opens the item picker (3.3) while the menu contains no item, the menu configuration screen opens with
  the item configuration dialog for a new item on top of it (unchanged).

### 3.3 Check screen and the standard check

The check screen shows the current check. For a **standard check** (the only type until milestone 15):

- A vertical list of **entries**. Each entry, left to right: a **"−" button**, the **category icon**, the **item
  name** (and, as secondary text, volume and alcohol where applicable), the **counter**, a **"+" button**.
- Below the last entry there is always **one empty row with a big "+" button**. It opens a **dialog to choose from
  the items of the menu**; the chosen item is appended to the check as a **new entry with counter 0 [changed: was 1]**.
  The same item can be on the check several times (each choice adds another, independent entry).
- **"−" decrements the counter; pressing "−" on an entry with counter 0 removes the entry from the check
  [changed: was "stops at 0, button disabled"]**; question Q7 (confirmation?).
- **Long-press** on an entry asks "Do you want to remove "<item>" from the check?" (Cancel / Remove) and removes it
  when confirmed (unchanged).
- **Swiping up or down no longer moves the screen** – it does nothing **[changed]**: no scrolling bounce / overscroll
  when everything fits on the screen. (When there are more entries than fit, they must still be reachable;
  question Q4.)
- The bottom button is **"Clear Check"** (with confirmation) until milestone 15, where it is replaced by
  **"New session"** (3.7).
- The application bar shows the application name until milestone 15, then the **name of the session** (3.7).

### 3.4 Main menu

A dropdown menu opened by the hamburger icon in the top right corner of the application bar. Entries (an entry
appears when its milestone is implemented):

| Entry (English / Czech) | Icon | Opens | Milestone |
|-------------------------|------|-------|-----------|
| **Menu** / Menu         | edit (pencil) | menu configuration screen (3.2) | 10 |
| **Settings** / Nastavení | gear | settings screen (3.5) | 12 |
| **About** / O aplikaci  | info | About screen (3.6) | 13 |
| **Guest** / Host        | person | guest dialog (3.9) | 16 |
| **Sessions** / Posezení | list / history | list of closed sessions (3.9) | 17 |

*(The Czech word for "session" was confirmed by the author; question Q9.)* The accessible name of the hamburger button is
"Main menu" / "Hlavní nabídka".

### 3.5 Settings screen [new]

Opened from the main menu. Both settings are applied at once and remembered.

- **Theme:** *System default* (default: light or dark as the system) / *Light* / *Dark*.
- **Language:** *System default* / *Čeština* / *English*. The system default is **Czech when the system language is
  Czech and English otherwise**.

Whatever is not set explicitly follows the system (also when the system changes while the application runs).
Question Q8 (the exact choices).

### 3.6 About screen [new]

Opened from the main menu. A scrollable screen with, in this order:

1. the application icon, **name, version** and **copyright** "© 2026 Prokop Bocek";
2. the **freeware terms** of the application (draft below);
3. a note about the data: everything is stored only on the phone, nothing is sent anywhere;
4. **"Built with Qt"**: Qt 6.12.0, used under the GNU LGPL version 3, with the addresses where Qt can be downloaded
   (2.5.1 rule 5);
5. the **full text of the GNU LGPL v3 and of the GNU GPL v3**, each in an expandable section;
6. the **third-party notices** (code inside Qt, the C++ runtime), in an expandable section.

The legal texts (items 2, 5, 6) are bundled in the application (resource files built from `LICENSES/`) and are
shown in their official English wording; the freeware terms are available in Czech and English. The headings and
buttons are localized as usual.

*The freeware terms (confirmed by the author, question Q18).*
English: "Pivníček 2.0 is freeware. You may use it free of charge and copy it unchanged. It is provided "as is",
without warranty of any kind, and the author is not liable for any damage arising from its use. © 2026 Prokop
Bocek; all rights to the application's own code and artwork remain with the author. This application uses Qt under
the GNU LGPL version 3: nothing in these terms restricts your rights under that licence, including replacing the Qt
libraries with a modified version and reverse engineering needed to debug such a modification. The data you enter
is stored only on your device."
Czech: „Pivníček 2.0 je freeware. Můžete ji zdarma používat a v nezměněné podobě kopírovat. Je poskytována ‚tak, jak
je‘, bez jakékoli záruky a autor neodpovídá za škody vzniklé jejím používáním. © 2026 Prokop Bocek; všechna práva
k vlastnímu kódu a grafice aplikace náleží autorovi. Aplikace používá Qt podle licence GNU LGPL verze 3: tyto
podmínky nijak neomezují vaše práva z této licence, včetně nahrazení knihoven Qt upravenou verzí a zpětné analýzy
nutné k ladění takové úpravy. Data, která zadáte, jsou uložena pouze ve vašem zařízení.“

### 3.7 Guests, sessions and checks [new, Phase 2]

**Scope of Phase 2: one guest, one active session, one check at a time.** The data model (3.10) already allows
several guests / checks per session, but the user interface offers only one.

- There is always **one guest** (a configuration entity, implicit, edited in the guest dialog, 3.9) and always
  **one active session** (an implicit runtime entity).
- The session has a **state** (see 2.4): *new session* → *active* → *closed*.
- **In the new session state** the check screen shows the title "New session" and, in the middle, **two big icons**
  representing the two modes of operation: **Beer check** (a beer mug) and **Standard check** (a list / receipt).
  Nothing else can be done on the check screen until one of them is chosen. Choosing one **starts the session**:
  it gets the current date, the name (the current date as `yyyy-mm-dd` by default) and the check type. For a beer
  check, the beer selection (3.8) follows at once.
- **While the session is active** the **name of the session is displayed on top** (in the application bar) and the
  check screen shows the check of the chosen type: the standard check (3.3) or the beer check (3.8).
- The **"New session" button at the bottom of the screen replaces "Clear Check"**: it **closes the current session
  and creates a new session in the new session state**. (It asks for a confirmation, question Q10; it is not shown
  in the new session state, where there is nothing to close.) Nothing is deleted: the closed session, its check and
  its entries are kept (3.9).
- **Closed sessions** are listed in the Sessions screen (3.9), where they can be edited or deleted.
- **Upgrade from Phase 1:** the entries of the existing check are kept: they become the standard check of an active
  session (named by the date of the upgrade). If the old check is empty, the application starts in the new session
  state (question Q17).

### 3.8 Beer check [new, Phase 2]

A beer check is a check of **one beer only**, with a counter that is shown as numbers **and** as hand-drawn tally
marks.

1. **Choosing the beer.** When a beer check is started, the user selects a beer (a dialog with the items of the
   category *beer*). **Default selection:** the last beer used in a beer check by this guest; if that is not
   available (never used, or the item was deleted), the **first beer** of the menu (menu order: by name). If the menu
   has no beer, the menu configuration screen opens with a new beer item. The beer is stored in the check as a
   snapshot (like entries).
2. **Counter and tally.** The screen shows the beer (name, volume, alcohol), a big **counter**, and a **tally area**
   with one **mark** ("pen-drawn bar") for every counted beer.
3. **The marks.** There are **5 pre-drawn shapes** (vector drawings, resources `resources/marks/mark1..5.svg`). They
   are **not perfectly straight**, to look hand-drawn (slightly curved, tilted, with varying thickness). Each new
   mark takes one of the five shapes **picked at random**. A mark is **about 2 cm long on the screen** (its length in
   pixels is computed from the physical pixel density of the display, not hard-coded).
   *Implementation rule:* the "random" choice is a deterministic pseudo-random function of the check and the mark's
   index, so that the picture is identical after a restart and can be tested.
4. **The gesture** (minimal and strict). The beer check screen accepts **only one clear gesture: a swipe of one finger
   from top to bottom**, which imitates drawing a bar with a pen on a paper check. Nothing is drawn while the finger
   moves. The gesture is accepted when the finger is lifted and all of these hold (decided, question Q12): the finger
   moved downwards by at least about 1.5 cm; the direction is within ±30° of vertical; it took at most 2 s; the touch
   started in the tally / counter area (not on a button); **and exactly one finger was on the screen during the whole
   touch**. When the gesture is accepted:
   - a **short line (the "čárka") appears on the screen for a moment**, where the finger was swiped (from the start to the
     end of the swipe), and fades out in about 0.25 s;
   - **then** the beer counter increases by one and the **mark appears in the tally area** (the receipt). If the user
     touches the screen again before the line has faded, the beer is counted at once.
   **Everything else does nothing** (no line, no beer): the mouse wheel (scrolling up or down; only a finger on the touch screen is a gesture), a swipe in another direction (up, sideways, diagonal beyond 30°),
   too short or too slow, a touch that starts on the "+" button, a touch taken away by the system, and any touch in which a
   **second finger** appears (a pinch, a two-finger swipe, a resting palm): once more than one finger has been down, the
   touch is dead until **all** fingers are lifted. The screen does not scroll in this mode.
5. **Undo, overflow, accessibility** are decided in question Q12: a long press on the counter
   removes the last mark (with a confirmation); marks are laid out in rows and, when the area is full, **all marks become smaller together** (the whole
   sheet is rescaled, marks never overlap); a visible "+" button next to the counter is the alternative to the gesture (needed for
   TalkBack and for people who cannot swipe).
6. **Advanced beer functionality** is announced in the Phase 2 document but not defined (the guest's age, gender and
   weight suggest an estimate of the alcohol in the blood). It is **out of scope** for now (question Q15); the data
   is stored so that it can be added later.

### 3.9 Guest dialog and closed sessions [new, Phase 2]

**Guest dialog** (main menu → *Guest*): edits the name, age, gender and weight of the guest.

| Field | Rule (decided, question Q14) |
|-------|-------------------------------|
| Name   | text, default "Guest" / "Host" |
| Age    | whole number of years, 1–120, **may be empty** |
| Gender | *not specified* (default) / *male* / *female* / *other* |
| Weight | kg, decimal 1–500, **may be empty**; a decimal comma and a decimal point are both accepted |

**Sessions screen** (main menu → *Sessions*): the list of **closed sessions**, newest first. A row shows the name,
the date, the address (if any) and a short summary (beer check: "12 × Pilsner Urquell Velký"; standard check: the
number of entries). Tapping a row opens the **session dialog**, where the user can **edit** the name, the date and
the address, or **delete** the session (with a confirmation; the check and its entries are deleted with it). The
contents of a closed session are not editable (question Q13).

### 3.10 Persistence

- SQLite database file in `QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)`, created on first run
  (directory created if it does not exist). Every change is written immediately, so nothing is lost if the app is
  killed by Android. On start everything is loaded from the database.
- Schema is versioned (`PRAGMA user_version`) with migrations: an existing migration is never edited, a new one is
  added. The application must always be able to upgrade the data of the previous release.
- **Schema of Phase 1** (version 1, implemented in milestone 2):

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
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    menu_item_id INTEGER REFERENCES menu_item(id) ON DELETE SET NULL,
    category     INTEGER NOT NULL,       -- snapshot of the item at the time of adding
    name         TEXT    NOT NULL,
    price        REAL,
    volume_ml    INTEGER,
    alcohol      REAL,
    count        INTEGER NOT NULL DEFAULT 1,
    position     INTEGER NOT NULL        -- order of the entries on the check
);
```

- **Planned for Phase 2** (sketch, to be refined in the milestones; note that `check` is a reserved word in SQL, so the
  table is called `guest_check`):

```sql
-- version 2 (milestones 11-12): settings and the "menu was pre-configured" flag
CREATE TABLE setting (key TEXT PRIMARY KEY, value TEXT NOT NULL);   -- 'theme', 'language', 'menu_seeded'

-- version 3 (milestone 14)
CREATE TABLE guest (
    id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL,
    age INTEGER, gender INTEGER NOT NULL DEFAULT 0, weight_kg REAL);
CREATE TABLE session (
    id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT, date TEXT,            -- date: yyyy-mm-dd
    address TEXT, state INTEGER NOT NULL,                                  -- 0 new, 1 active, 2 closed
    guest_id INTEGER NOT NULL REFERENCES guest(id), started_at TEXT, closed_at TEXT);
CREATE TABLE guest_check (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    session_id INTEGER NOT NULL REFERENCES session(id) ON DELETE CASCADE,
    guest_id   INTEGER NOT NULL REFERENCES guest(id),
    type INTEGER NOT NULL,                                                 -- 0 unknown, 1 standard, 2 beer
    menu_item_id INTEGER, category INTEGER, name TEXT, price REAL,         -- beer check: the chosen beer (snapshot)
    volume_ml INTEGER, alcohol REAL, beer_count INTEGER NOT NULL DEFAULT 0);
-- check_entry gets: check_id INTEGER REFERENCES guest_check(id) ON DELETE CASCADE
```

## 4. Architecture

Files that exist today are listed plainly; planned files carry the number of the milestone that creates them.
Screens are renamed to the terminology of 2.4 in milestone 10.

```
Pivnicek_2/
├─ CMakeLists.txt
├─ build.ps1 / build-x86_64.ps1 / build-arm64.ps1        # build scripts (see 1.4)
├─ install-x86_64.ps1 / run-x86_64.ps1                   # emulator scripts (see 1.4)
├─ SPEC.MD, COPYRIGHT
├─ Pivnicek_phase_2.txt      # the author's Phase 2 requirements (merged into this document; kept as the source)
├─ LICENSES/                 # [9, done; bundled into the application by 13] FREEWARE.txt, LGPL-3.0.txt, GPL-3.0.txt, THIRD_PARTY_NOTICES.txt
├─ tools/                    # [9, done] check-apk-libraries.ps1, generate-notices.ps1, qt-module-allowlist.txt
├─ tmp/ , bin/               # build trees / results, not in git
├─ android/                  # AndroidManifest.xml (splash theme, [9] permissions removed), res/ (icon, splash)
├─ src/
│  ├─ main.cpp
│  ├─ localization.{h,cpp}   # language: from the system or from the setting [12]; switches it at run time
│  ├─ numberformat.{h,cpp}   # locale-aware numbers and "500 ml · 4,7 %" (QML singleton NumberFormat)
│  ├─ haptics.{h,cpp}        # haptic feedback (QML singleton Haptics, Android only)
│  ├─ database.{h,cpp}       # connection, schema, migrations (v3), guests, sessions, checks, entries
│  ├─ item.{h,cpp}           # ItemCategory, item / entry data, validation
│  ├─ menuitemmodel.{h,cpp}  # items of the menu (QAbstractListModel)
│  ├─ checkmodel.{h,cpp}     # entries of the current check (QAbstractListModel)
│  ├─ menuseeder.{h,cpp}     # [11, done] the pre-configured menu, created once
│  ├─ appsettings.{h,cpp}    # [12, done] theme and language settings, persisted
│  ├─ aboutinfo.{h,cpp}      # [13, done] versions, Qt addresses and bundled legal texts of the About screen (QML singleton AboutInfo)
│  ├─ guest.{h,cpp}          # [14, done] guest (configuration entity)
│  ├─ guesteditor.{h,cpp}    # [16, done] reads, validates and saves the guest for the guest dialog
│  ├─ session.{h,cpp}        # [14, done] session, its state machine, the current session
│  ├─ guestcheck.{h,cpp}     # [14, done] check of a guest: type, entries, beer data
│  ├─ sessionmodel.{h,cpp}   # [17, done] closed sessions
│  ├─ swiperecogniser.{h,cpp}# [18, done] recogniser of the swipe down (pure logic, unit-tested)
│  ├─ beermodel.{h,cpp}      # [18, done] the beers of the menu (filter of MenuItemModel), the default beer
│  └─ beermarks.{h,cpp}      # [18, done] which of the 5 shapes a mark has (deterministic), size of a mark
├─ qml/
│  ├─ Main.qml               # window, application bar, main menu, navigation
│  ├─ CheckScreen.qml        # (was CheckPage) new session view / standard check / beer check
│  ├─ EntryRow.qml           # (was CheckRow)
│  ├─ MenuConfigurationScreen.qml   # (was MenuConfigPage)
│  ├─ ItemConfigurationDialog.qml   # (was ItemEditForm)
│  ├─ ItemPickerDialog.qml, ItemSummary.qml, ConfirmDialog.qml, DialogButton.qml, AddButton.qml
│  ├─ Icons.qml, Style.qml
│  ├─ SettingsScreen.qml     # [12]
│  ├─ AboutScreen.qml        # [13, done]
│  ├─ NewSessionView.qml     # [15] two big icons: beer check / standard check
│  ├─ GuestDialog.qml        # [16, done]
│  ├─ SessionsScreen.qml, SessionDialog.qml    # [17]
│  ├─ BeerSelectionDialog.qml, BeerCheckView.qml, TallyMarks.qml   # [18, done]
├─ resources/icons/          # SVG icons (+ settings, info, guest, sessions, standard check [12-17])
├─ resources/marks/          # [18, done] mark1.svg … mark5.svg: the five hand-drawn tally marks
├─ translations/             # pivnicek_cs.ts, pivnicek_en.ts
└─ tests/                    # Qt Test (desktop toolset only): tst_item, tst_numberformat, tst_database,
                             # tst_menuitemmodel, tst_checkmodel, tst_translations, tst_licensing; planned:
                             # tst_menuseeder [11, done], tst_settings [12, done], tst_aboutinfo [13, done], tst_session [14, done], tst_guest [16, done], tst_swiperecogniser [18, done], tst_beermarks [18, done]
```

## 5. Milestones

Each milestone ends in a working, committed state. Every milestone's acceptance criteria also include:
*new files carry the copyright notice (2.2)* and *new UI text exists in Czech and English (2.1)*.

> **Milestones 0–8 (Phase 1) are finished and are kept below as the history of the implementation.** Their text
> uses the names and the behaviour of that time ("Menu Configuration", "Clear Check", "−" stops at 0, Czech as the
> default language…). Where Phase 2 changes something, section 3 describes the **current** behaviour and the
> milestone that changes it (9–20) is listed in *Implementation plan for Phase 2* after them.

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

---

**Implementation plan for Phase 2 (milestones 9–20)**

**Milestones 0–19 are done.** Milestone 20 is planned. Every milestone follows the rules of the
previous ones: copyright header in new files (2.2); all new texts in Czech and English (2.1, guarded by
`tst_translations`); unit tests for the logic and a check on the emulator; both ABIs build; **all tests of earlier
milestones keep passing** (a test that encodes a changed behaviour is changed in the milestone that changes it).

### Overview and order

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
| 20 | Release for real phones (the former milestone 9) | M | Q16 | 9, 13, 19 |

Milestones 9, 10 and 11 are independent and can be done in any order. After milestone 13 the application has
all the "Phase 1.1" changes (licence, terminology, pre-configured menu, settings, About) and could be released
(question Q16); milestones 14–19 add the guest / session / beer check functionality.
Size: S ≈ one session of work, M ≈ two, L ≈ three or more.

### Milestone 9 – Licence compliance groundwork *(done)*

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
  allow-list or on `Quick3D` / `qmldbg`, and on any permission); `build.ps1 -CheckLicenses` runs it on the package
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
  **`build.ps1 -CheckLicenses`** (Android toolsets) runs it on the packages that were just built:
  `.\build.ps1 -Configuration Release -Toolset android_arm64_v8a -Aab -CheckLicenses`.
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
- Note for running `build.ps1` from a shell that has no `PATHEXT` / `ComSpec` (e.g. some automation tools): Windows
  PowerShell then cannot start native programs and reports an empty exit code; set both variables.
### Milestone 10 – Terminology and the changed behaviour of the check screen *(done)*

Goal: the changes listed under *Changes to current behavior* in the Phase 2 document (3.2, 3.3).

- **Renames** (2.4): QML files `CheckPage` → `CheckScreen`, `CheckRow` → `EntryRow`, `MenuConfigPage` →
  `MenuConfigurationScreen`, `ItemEditForm` → `ItemConfigurationDialog`; the UI texts and the accessible names use
  the terms; the translations are updated (`tst_translations` keeps them consistent).
- **Main menu entry "Menu"** (the same text in Czech and English, edit icon); the menu configuration screen is titled
  "Menu".
- **"Go to check"** button on the menu configuration screen (pops the navigation to the check screen).
- **New entries start with counter 0.** `CheckModel::addMenuItem` creates an entry with `count 0`; the database
  accepts 0 already.
- **"−" on an entry with counter 0 removes the entry** (no confirmation, question Q7): `CheckModel::decrement`
  removes the row at 0; the unit tests `counterStopsAtZeroAndRowStays` etc. are rewritten for the new rule.
- **Back from the item configuration dialog goes to the check screen** (toolbar arrow and Android back); Save /
  Delete return to the menu configuration screen (question Q6). The navigation of `Main.qml` is reorganised for it.
- **No scrolling bounce:** `boundsBehavior: Flickable.StopAtBounds` and `interactive` only when the content is
  higher than the view, on the check screen (question Q4).
- The text of milestones 0–8 stays as history; section 3 is the current behaviour.

**Tests:** `tst_checkmodel` (entry starts at 0; "−" at 0 removes; "−" above 0 decrements; persistence); on the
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
- **Check model:** `CheckModel::addMenuItem` creates an entry with counter 0; `decrement` removes the entry at 0
  (no confirmation, Q7); the "−" button is always enabled. `tst_checkmodel` rewritten for the new rules
  (`newEntryStartsWithCounterZero`, `decrementAtZeroRemovesTheEntry`, persistence); all 7 desktop tests pass.
- **Navigation (`Main.qml`):** `goBack()` is used by the toolbar arrow and the Android back button; a page with
  `backGoesToCheck` (the item configuration dialog) pops to the check screen, other pages one level; Save / Delete
  pop one level; "Go to check" (a footer of the menu configuration screen) pops to the check screen.
  `CheckScreen`: `boundsBehavior: StopAtBounds`, `interactive` only when the content is higher than the view.
  Verified on the emulator (English): menu → dialog → back → check; Save → menu screen; "Go to check"; new entry
  at 0; "−" at 0 removes it; no bounce with few entries; 12 entries scroll. Czech texts are guarded by
  `tst_translations` (not looked at on the emulator).

### Milestone 11 – Pre-configured menu *(done)*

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

### Milestone 12 – Main menu and settings screen *(done)*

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

### Milestone 13 – About screen *(done)*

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

*Checkpoint: after milestone 13 a release (milestone 20) of "Phase 1.1" is possible.*

### Milestone 14 – Data model: guests, sessions, checks *(done)*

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

### Milestone 15 – Session life cycle on the check screen *(done)*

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

### Milestone 16 – Guest dialog *(done)*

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

### Milestone 17 – Sessions screen (closed sessions) *(done)*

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

### Milestone 18 – Beer check *(done)*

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

**Acceptance:** 3.8 verified on the emulator (and, in milestone 20, on a phone: whether 2 cm and the gesture
"feel" right has to be judged on a real device).

*Implementation notes (done):*
- **Files:** new `src/swiperecogniser.{h,cpp}`, `src/beermarks.{h,cpp}`, `src/beermodel.{h,cpp}` (the beers of the menu + the default beer), `qml/BeerSelectionDialog.qml`, `qml/BeerCheckView.qml`, `qml/TallyMarks.qml`, `resources/marks/mark1..5.svg`, `tests/tst_swiperecogniser.cpp`, `tests/tst_beermarks.cpp`; changed `sessioncontroller.{h,cpp}` (`startBeerCheck()`, `addBeer()`, `removeLastBeer()`, beer properties), `database.{h,cpp}` (`setBeerCount()`), `haptics.{h,cpp}` (`tick()`), `Main.qml`, `NewSessionView.qml` (the beer icon is enabled), `main.cpp`, both `.ts` files, `tst_session.cpp` (7 new cases).
- **`CMakeLists.txt` / `tests/CMakeLists.txt`:** the three C++ pairs in `PIVNICEK_CORE_SOURCES`, the three QML files in `QML_FILES`, the marks as resources (`qrc:/qt/qml/Pivnicek/marks/mark<n>.svg`); `tst_swiperecogniser` and `tst_beermarks` registered. New `QML_ELEMENT` types: `SwipeRecogniser` (creatable), `BeerMarks` (singleton), `BeerModel` (uncreatable, created in `main.cpp` and handed to `Main.qml` as `beerModel`).
- **Decisions:** the beer selection is a radio list with *Cancel* / *Start* (the default is preselected); the swipe must also end within 2 s (`SwipeRecogniser::maxDurationMs`); the finger stroke is drawn as a straight line from the start to the current point and fades out after a counted swipe; the tally sheet is "paper" (the same in both themes) with every other row shifted by half a mark, and, when the sheet is full, all marks are scaled down together (see the second fix below; originally the rows came closer and the marks overlapped). **Deviation from the formula of 3.8:** `Screen.pixelDensity` of Qt 6.12 is already per device-independent pixel (emulator: 420 dpi, ratio 2.625, value 6.29), so the 2 cm are `20 mm × Screen.pixelDensity` without dividing by the device pixel ratio (`BeerMarks::markLength`); the recogniser's centimetre is `pixelDensity × 10`.
- **Verified:** all 15 desktop tests pass; Debug APKs build for `x86_64` and `arm64-v8a`; `qmllint` reports nothing for the new files (`Main.qml` has only its earlier warnings). On the emulator (Czech): the beer icon opens the selection with the first beer preselected, `adb shell input swipe` down gestures count (up, sideways and short swipes do not), the picture and the counter are identical after a process kill, the long press on the counter asks and takes the last beer back, 106 marks are drawn without delay (but they merge into streaks, the counter stays the readable value), and the closed beer session shows "105 × Pilsner Urquell Small" in the Sessions list. *Not tried:* English, dark theme, landscape, TalkBack, the haptic tick and the feel of 2 cm / the gesture on a real phone (milestone 20), a swipe interrupted by a process kill.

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

### Milestone 19 – Phase 2 polish and verification *(done)*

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
- **Verified:** all 15 desktop tests pass; Debug APKs build for `x86_64` and `arm64_v8a`; `qmllint` reports nothing new (29 warnings, all in files of Phase 1). Emulator: landscape, dark theme, English and Czech, language change at run time, kills in every session state and in the middle of a swipe, 500 marks, 200 closed sessions, and **the upgrade test** (the milestone 8 package built from its commit, data created, this build installed over it: items and check entries survived, the session was named by the date). *Not tried* (needs a real phone, milestone 20): the feel of 2 cm and of the gesture, the haptic tick, a multi-touch swipe and the mouse wheel (`adb shell input` cannot make them), TalkBack itself (only the accessibility tree was read).

### Milestone 20 – Release for real phones (arm64-v8a) *(the former milestone 9)*

- `Android arm64-v8a` Release build signed with a release keystore stored **outside** the repository; APK for
  side-loading and AAB for Google Play (optionally multi-ABI).
- **Licence gate:** `build.ps1 -CheckLicenses` on the final package (2.5.2) – no GPL-only library, no unneeded
  permission; the About screen shows the right version; `LICENSES/` is complete; the Qt source link works; the
  Qt 6.12.0 source archive is stored with the release artifacts.
- **Privacy statement** / Google Play *Data safety* text (guest data stays on the device) and the store listing
  texts in Czech and English.
- Test on a real arm64 device: clean install, upgrade install from the previous release (the database must
  survive), data persistence, the feel of the beer check gesture, haptic feedback.
- Final check of the copyright notices and of the translations.

**Acceptance:** the signed `arm64-v8a` package installs and runs on a physical phone and the whole functional
specification (section 3) is verified on it.

## 6. Decisions and open questions

### 6.1 Decisions of Phase 1 (confirmed by the author) and their status

1. **Entries store a snapshot of the item** (name, price, volume, alcohol), so later editing or deleting an item does
   not alter an existing check. *(still valid)*
2. **The same item can appear on a check several times.** *(still valid)*
3. ~~"−" stops at 0; an entry is removed only by long-press.~~ **Superseded** by the Phase 2 document: "−" on an
   entry with counter 0 removes it (milestone 10); long-press removal stays.
4. ~~"Clear Check" asks for confirmation.~~ **Superseded:** replaced by "New session" (milestone 15).
5. ~~Language follows the system: English or Czech, otherwise Czech; no in-app switch.~~ **Superseded:** Czech on a
   Czech system, English otherwise, with a language setting (milestone 12; question Q1).
6. **Android package name** `cz.prokopbocek.pivnicek2`. *(still valid)*
7. **No totals** (sum of price, total alcohol) are shown; the price is stored so that this can be added later.
   *(still valid)*

### 6.2 Resolved questions

**The author has accepted the proposals for all of Q1–Q18 (2026-11-15); they are now decisions.** Each question
lists the decision and the milestone that needs it. They came from places where the Phase 2 document is ambiguous
or silent.

| # | Question | Decision (confirmed by the author) | Needed by |
|---|----------|--------------------|-----------|
| Q1 | The new language rule ("Czech on a Czech system, English otherwise") **reverses** the original requirement "Czech is the default for every language". Is that intended? | Yes: Czech only on a Czech system, English for everything else. | 12 |
| Q2 | The document spells the beer "Plisner". The brand is "Pilsner". | Use "Pilsner". | 11 |
| Q3 | Are the names of the pre-configured items translated in the English interface ("Pilsner Urquell Large", "Goulash"…), or kept Czech? Are they re-translated when the language changes? | Created once, in the language of the first start; the names are ordinary data and are not changed afterwards. English proposals are in 3.1. | 11 |
| Q4 | "Swiping up or down no longer moves the screen": is this only about the overscroll bounce when everything fits, or must the check screen never scroll (then long checks would be unreachable)? | Only the bounce / needless movement: the list scrolls only when the entries do not fit. | 10 |
| Q5 | "New item will start with counter 0": does this mean a **newly added entry** on the check (which is how it is specified now), or a newly configured item? | A newly added entry starts at 0. | 10 |
| Q6 | "Back from the item configuration dialog brings you to the check screen": does it apply to the toolbar arrow too, and what do **Save** and **Delete** do? | Both back controls go to the check screen; Save / Delete return to the menu configuration screen. | 10 |
| Q7 | Does "−" at counter 0 remove the entry **without** confirmation? | Yes, at once (long-press removal keeps its confirmation). | 10 |
| Q8 | Exact choices of the settings screen. | Theme: System / Light / Dark. Language: System / Čeština / English. | 12 |
| Q9 | Czech words for "session" and the related texts. | "Posezení" ("Nové posezení", "Posezení" in the main menu); "Host" for guest. | 15 |
| Q10 | Does "New session" ask for a confirmation? | Yes (a closed session cannot be re-opened). | 15 |
| Q11 | When does the *new session* state end, and can the name of an active session be changed? | When a check type is chosen. The name can be changed by tapping the title (the session dialog of milestone 17). | 15 |
| Q12 | Beer check details: undo of a mark, tally layout when the area is full, exact swipe recognition, an alternative to the gesture for accessibility, changing the beer after the start. | Long-press on the counter removes the last mark; when the area is full all marks shrink together (rescaling), no overlap; thresholds of 3.8; a visible "+" button next to the counter; the beer is chosen once. | 18 |
| Q13 | What can be edited in a closed session? Can its content be viewed? | Name, date, address; the content is shown read-only in the session dialog; delete with confirmation. | 17 |
| Q14 | Guest fields: gender values, units, ranges, defaults, which are mandatory. | As in the table of 3.9; only the name is mandatory. | 16 |
| Q15 | What is the "advanced beer functionality" (alcohol-in-blood estimate from age / gender / weight?). | Out of scope now; the data is stored. | 18 |
| Q16 | Is "Phase 1.1" (milestones 9–13) released first, or only after Phase 2? | Release after milestone 13 as a checkpoint, then the final release after 19. | 20 |
| Q17 | What happens to the check of an existing installation when Phase 2 arrives? | It becomes the standard check of an active session named by the date of the upgrade; an empty check → new session state. | 14 |
| Q18 | The freeware terms: wording, whether copying / redistribution is allowed, a contact address, a privacy statement. | The draft of 3.6, no contact address. | 9, 13 |

## 7. Out of scope (for now)

- iOS and a desktop version of the app (a desktop toolset is used only for unit tests), cloud sync, statistics,
  export, **several guests / several checks at a time** (the data model allows it, the user interface does not),
  the "advanced beer functionality" (estimates of the alcohol in the blood), totals of prices.
- *(Moved into scope by the Phase 2 document: history of sessions, an in-app language switch.)*

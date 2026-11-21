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
- **Phase 2** (milestones 9–19, see section 5; **done**; the release that was milestone 20 is now the last milestone, 36): licence compliance for the free Qt licence and an
  *About* screen; a simplified Menu and a settings screen; a pre-configured menu; and the concepts of *guest*,
  *session* and a second type of check, the *beer check* with hand-drawn tally marks.
  Its requirements come from the author's document `Pivnicek_phase_2.txt`, which is merged into this specification.
- **Phase 3** (milestones 21–30, see section 5; **done**): management of closed sessions (selection mode, *Clear all*),
  **locations** of the pub, a reworked guest dialog, and the "advanced beer functionality" of the beer check: beer
  history, average beer consumption time, an animated glass, the alcohol concentration and sober time estimate, and
  reminders of a missed beer. Its requirements come from the author's document `Docs/3.0_Pivnicek_phase_3.txt`, which is
  merged into this specification (sections 3.11–3.16).
- **Phase 3 follow-up** (milestones 31–35, see section 5; planned; the release is the last milestone, **36**): the
  author's remarks after testing Phase 3: the *alcohol metering* setting and the corrected consumed volume, a
  notifications switch and reminders that work only while the application runs, the Back button that no longer folds
  the application, changes of the sun animation, of the sober time estimate and of the beer history, a new entry of the
  standard check that starts at 1, and the total price of a beer check in a handwriting font. Its requirements come from
  `Docs/3.2_pivnicek_phase_3_followup.txt`, which is merged into this specification (section 3.17 and notes in
  3.3, 3.5, 3.14–3.16).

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
- **`Build_scripts/build.ps1`** (PowerShell) configures, builds and packages the project with CMake + Ninja
  and copies the results to `bin/`. All tool locations are parameters whose defaults match the development
  machine: `-QtRoot`, `-QtVersion`, `-QtHostToolset`, `-CMakeExe`, `-NinjaExe`, `-MinGwRoot`, `-AndroidSdk`,
  `-AndroidNdk`, `-JavaHome`. Other switches: `-Configuration`, `-Toolset`, `-Aab`, `-Test`, `-Clean`, `-DryRun`.
  `-Test` (desktop toolsets only) runs the unit tests with ctest after the build:
  `.\Build_scripts\build.ps1 -Toolset mingw_64 -Test`.
  The script validates that the tools exist and reports which parameter to change if not.
- **Wrapper scripts** `build-x86_64.ps1` (emulator) and `build-arm64.ps1` (real phones) call `build.ps1` with the
  matching `-Toolset` and pass all other arguments through unchanged.
- **Emulator scripts:** `install-x86_64.ps1` reinstalls `bin/<Configuration>-android_x86_64/*.apk` on the running
  emulator with `adb install -r` (the data of the app is kept; `-Clean` uninstalls first, which deletes the data).
  `run-x86_64.ps1` starts the app (`-Restart` stops it first, `-Logcat` shows its log). Both find the emulator
  automatically (`-Serial` to choose one), take `-AndroidSdk` / `-AdbExe`, and support `-DryRun`.
  Typical cycle: `.\Build_scripts\build-x86_64.ps1; .\Build_scripts\install-x86_64.ps1; .\Build_scripts\run-x86_64.ps1 -Restart`.

```powershell
.\Build_scripts\build.ps1                                                       # Debug, android_x86_64 (emulator)
.\Build_scripts\build.ps1 -Configuration Release -Toolset android_arm64_v8a -Aab # Release APK + AAB for real phones
.\Build_scripts\build-x86_64.ps1                                                # wrapper: Debug, emulator
.\Build_scripts\build-arm64.ps1 -Configuration Release -Aab                     # wrapper: Release APK + AAB for phones
.\Build_scripts\build.ps1 -QtRoot D:\Qt -AndroidSdk D:\Android\Sdk               # non-default tool locations
```

> Windows blocks unsigned scripts by default; run it as
> `powershell -ExecutionPolicy Bypass -File .\Build_scripts\build.ps1 ...` if the execution policy complains.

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
- **Dates** *(milestone 29a)* are written `DD-MM-YYYY` in Czech and `YYYY-MM-DD` in English (date and time: `DD-MM-YYYY HH:mm`; **no seconds anywhere**, also not in the beer history, 3.17). This holds for what the application generates (the default name of a session, the beer history, the sober time estimate); what
  the user typed or what was stored earlier is not changed.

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
| **Session** | A runtime entity representing a whole event in the pub, like one evening; it can consist of one or more guests. It has a **date**, an optional **location** and a **name**. At least one active session exists implicitly in the system (see below). |
| **Location** *(Phase 3; Czech: **Podnik**)* | A configuration entity: the name of a pub (or another place). It replaces the term *address* of Phase 2 everywhere in the user interface (3.12). The location of a session is stored as text, so editing or deleting a location never changes an existing session. |
| **Beer record** *(Phase 3)* | A runtime entity: the date and time at which one beer was added to a beer check (3.14). |
| **Alcohol concentration** *(Phase 3; Czech: hladina alkoholu)* | The estimated amount of alcohol in the blood of the guest, in **per mille (‰)** (3.15). |
| **Sober time estimate** *(Phase 3; Czech: odhad vystřízlivění)* | The time needed to get sober if the guest stops drinking right now (3.15). |
| **Average beer consumption time** *(Phase 3; Czech: průměrná doba vypití piva)* | The average time between two beer additions for a particular guest, in minutes (3.14). |
| **Beer grace period** *(Phase 3; Czech: tolerance pro přidání piva)* | If *last beer record time + average beer consumption time + beer grace period* elapses, the guest is notified that a beer has probably been forgotten (3.16). |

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
   (`C:\Qt\Docs\Qt-6.12.0\qtdoc\android-runtime-licensing-notes.html`). **[Phase 3 follow-up: the handwriting font of the beer check total
   (3.17) is third-party code as well: only a font under the SIL Open Font License 1.1 (or another licence that allows bundling it in an
   application) may be used; its licence text goes to `LICENSES/` and its notice to `THIRD_PARTY_NOTICES.txt` and the About screen.]**
8. **Trademarks:** "Qt" is named only factually ("Built with Qt"). The Qt logo is not used unless Qt's brand
   guidelines are followed, and nothing suggests that The Qt Company endorses the application.
9. **The Qt version is pinned** (6.12.0). Changing it re-opens this checklist: licences of modules can differ
   between versions.

#### 2.5.2 Verification (automated where possible)

- **Module allow-list test:** a unit test (`tst_licensing`) reads the `find_package(Qt6 … COMPONENTS …)` lists of
  all `CMakeLists.txt` files and fails when a component is not on the allow-list of rule 1.
- **Package audit:** `.\Build_scripts\build.ps1 -CheckLicenses` (and the release milestone) opens the built `.apk` / `.aab` and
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
Sections 3.11–3.16 describe the changes of **Phase 3** (milestones 21–30, done); section 3.17 the **Phase 3 follow-up**
(milestones 31–35, planned), which also amends 3.3, 3.5, 3.14, 3.15 and 3.16 (notes **[Phase 3 follow-up]**); section 3.18 the
**Phase 3 UI tweaks** (milestone 35a) and section 3.19 the **sobriety threshold and the category toolbar** (milestone 35b), which
amend 3.1–3.3, 3.10, 3.13 and 3.15; where they change something in
3.1–3.10, the older text carries a note **[Phase 3: …]**.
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

**Default item** offered by the item configuration dialog when a new item is created: category **Beer**, **empty name**,
volume **500 ml**, alcohol **5 %**, price **empty**. **[Phase 3 UI tweaks, 3.18]** The name is never pre-filled (it was "Pilsner Urquell"
and 4,7 %). The volume and alcohol follow the chosen category: **Beer 500 ml and 5 %**, **Drinks 40 ml and 40 %**; nothing else is
pre-filled. When the user switches the category of a new item, the two values that still hold the defaults of the previous category
become the defaults of the new one (a value the user has changed is kept). Selecting the *Food* category hides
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

**[Phase 3: order of the sizes.]** In every list of items (the menu configuration screen, the item picker, the beer
selection) the **large variant precedes the small variant** of the same name (3.11, question Q20).

### 3.2 Menu configuration screen and item configuration dialog

- The **menu configuration screen** lists all items of the menu (sorted by category, then by name, with the
  category icon). Its title and its entry in the main menu are simply **"Menu"** – the same word in Czech and in
  English – with the standard edit (pencil) icon **[changed: was "Menu Configuration" / "Nastavení nabídky"]**.
  **[Phase 3 sobriety threshold, 3.19: the screen has the same horizontal category toolbar as the item configuration
  dialog, and the list shows only the items of the selected category.]**
- **Add** an item (the "+" button **below the list, always visible, not part of the scrolling area** [Phase 3 UI tweaks, 3.18]), **edit** an item (tap on it), **delete** an item (button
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
  **[Phase 3 follow-up, 3.17 / milestone 34: the new entry starts with counter 1 again; "−" on 1 gives 0, "−" on 0 removes the entry.
  This reverses question Q5.]**
  **[Phase 3 sobriety threshold, 3.19: the dialog has the category toolbar of the menu configuration screen and shows
  only the items of the selected category.]**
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
| **Locations** / Podniky *(Phase 3)* | pin | list of locations (3.12); **below Sessions** | 23 |

*(The Czech word for "session" was confirmed by the author; question Q9.)* The accessible name of the hamburger button is
"Main menu" / "Hlavní nabídka".

### 3.5 Settings screen [new]

Opened from the main menu. Both settings are applied at once and remembered. **[Phase 3 follow-up: two more, below.]**

- **Theme:** *System default* (default: light or dark as the system) / *Light* / *Dark*.
- **Language:** *System default* / *Čeština* / *English*. The system default is **Czech when the system language is
  Czech and English otherwise**.
- **Alcohol metering** / *Měření alkoholu* *(Phase 3 follow-up)*: two radio buttons, **Continuous** / *Průběžné* (default) and
  **Immediate** / *Okamžité*: how the alcohol concentration counts the beers (3.15, 3.17).
- **Notifications** / *Oznámení* *(Phase 3 follow-up)*: a switch (default **on**); when it is off, the reminders of a missed beer
  (3.16) are not scheduled at all and the notification permission is not asked for (3.17).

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
  **[Phase 3: a session without any entry is not kept; see 3.11.]**
- **Closed sessions** are listed in the Sessions screen (3.9), where they can be edited or deleted.
- **Upgrade from Phase 1:** the entries of the existing check are kept: they become the standard check of an active
  session (named by the date of the upgrade). If the old check is empty, the application starts in the new session
  state (question Q17).

### 3.8 Beer check [new, Phase 2]

A beer check is a check of **one beer only**, with a counter that is shown as numbers **and** as hand-drawn tally
marks.

1. **Choosing the beer.** When a beer check is started, the user selects a beer (a dialog with the items of the
   category *beer*). **Default selection:** the last beer used in a beer check by this guest; *(Phase 3: remembered in the setting `last_beer` when a beer check starts, because a session without a beer is deleted with its check, 3.11.1)*; if that is not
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
   **[Phase 3: it is now in scope, see 3.14–3.16. The top of the beer check screen is reworked into an entry area (3.14).]**
7. **[Phase 3 follow-up] Total price.** When the beer of the check has a price, the **total of the whole check** is shown at the bottom right of the
   tally area, in a handwriting font, double underlined (3.17, milestone 34).

### 3.9 Guest dialog and closed sessions [new, Phase 2]

**Guest dialog** (main menu → *Guest*): edits the name, age, gender and weight of the guest.

| Field | Rule (decided, question Q14) |
|-------|-------------------------------|
| Name   | text, default "Guest" / "Host" |
| Age    | whole number of years, 1–120, **may be empty** |
| Gender | *not specified* (default) / *male* / *female* / *other* |
| Weight | kg, decimal 1–500, **may be empty**; a decimal comma and a decimal point are both accepted |

**[Phase 3: the guest dialog is reworked, see 3.13: new fields, defaults, new ranges.]**

**Sessions screen** (main menu → *Sessions*): the list of **closed sessions**, newest first. A row shows the name,
the date, the address (if any) and a short summary (beer check: "12 × Pilsner Urquell Velký"; standard check: the
number of entries). Tapping a row opens the **session dialog**, where the user can **edit** the name, the date and
the address, or **delete** the session (with a confirmation; the check and its entries are deleted with it). The
contents of a closed session are not editable (question Q13).
**[Phase 3: *address* is called *location*; the list gets a selection mode and a *Clear all* button, see 3.11.]**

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

- **Planned for Phase 3** (sketch; each migration is added by the milestone named in the comment, 3.11–3.16):

```sql
-- version 4 (milestone 23): locations. session.address stays as it is and holds the location text (the UI calls it Location)
CREATE TABLE location (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL);
-- setting 'last_location' = id of the location chosen last (milestone 24)

-- version 5 (milestone 25): the new guest fields; the old rows are brought into the new ranges (3.13)
ALTER TABLE guest ADD COLUMN height_cm INTEGER;
ALTER TABLE guest ADD COLUMN avg_beer_minutes REAL;     -- average beer consumption time: the configured starting value (3.14)
ALTER TABLE guest ADD COLUMN avg_edited_at INTEGER;     -- when the value was last edited in the guest dialog (ms since the epoch, UTC); NULL = never
ALTER TABLE guest ADD COLUMN beer_grace_minutes INTEGER;
-- UPDATE: gender not in (1, 2) -> 1; age / weight / height / the two times: NULL or outside the range -> the default

-- version 6 (milestone 26): the beer history
CREATE TABLE beer_record (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    check_id INTEGER NOT NULL REFERENCES guest_check(id) ON DELETE CASCADE,
    added_at INTEGER NOT NULL);                 -- milliseconds since the epoch, UTC (time zone and DST safe)
-- the current average consumption time is not stored: it is computed from the records (3.14)
-- the reminders (3.16) need no table: their times are computed from the last record, the average and the grace period
```

Existing beer checks (Phase 2) have a `beer_count` but no records; they get none (3.14 describes what is shown).

**Phase 3 follow-up:** no migration (the schema stays at version 6). Two more keys of the `setting` table: `alcoholMetering`
(`continuous` default / `immediate`; already read and written by `AppSettings`) and `notifications` (`on` default / `off`, milestone 32).
A missing or unknown value is the default.

**Phase 3 sobriety threshold** *(milestone 35b)*:

```sql
-- version 7 (milestone 35b): the sobriety threshold of the guest (3.13, 3.15, 3.19). The literal is the default of
-- Guest::defaultSobrietyThreshold at the time of this migration.
ALTER TABLE guest ADD COLUMN sobriety_threshold REAL;
UPDATE guest SET sobriety_threshold = 0.3;    -- every existing guest gets the default
```

### 3.11 Sessions: empty sessions, selection mode, item order [new, Phase 3]

Requirements from `Docs/3.0_Pivnicek_phase_3.txt`, "Changes to current behavior". The numbers of the questions that
interpret them are given in brackets.

1. **A session without any entry is not saved** when *New session* is pressed. "Without any entry" means: a standard
   check with no entry (row), or a beer check with no beer (Q19). Such a session is **deleted** (with its check) instead
   of being closed, and a fresh session in the *new session* state is created as usual. The confirmation of *New
   session* (Q10) is still asked. It does not count as the "last used location" (3.12) either. **[changes 3.7: "Nothing
   is deleted".]**
2. **Clear all** button at the bottom of the Sessions screen: after a confirmation it deletes **all closed sessions**
   (with their checks and entries). It is hidden while the list is empty and while the selection mode is on.
3. **Selection mode** (Sessions screen; the Locations screen of 3.12 works the same way, so the mechanism is one shared
   component):
   - a **long press** on a row starts the selection mode; the pressed row is **selected by default**;
   - **checkboxes** appear on the **right side** of every row; in the selection mode a tap on a row toggles its checkbox
     (it does not open the session dialog);
   - three icons appear at the **top right of the application bar**: **cancel** (leaves the selection mode, nothing is
     deleted), **select all** and **trash bin**; the Android back button also leaves the selection mode (Q21);
   - **select all** *selects* all rows, and when all rows are already selected it *deselects* all of them
     (the author's text says "deselect" twice; this is the obvious intention). Leaving the mode is only by *cancel*, back,
     or after a deletion;
   - **trash bin** deletes the selected rows after a confirmation that names their number ("Delete 3 sessions?", with
     Czech plural forms); it is disabled while nothing is selected. After the deletion the selection mode ends;
   - the title of the bar shows the number of selected rows while the mode is on.
4. **Big before small.** In all lists of items the large variant of the same name precedes the small variant (3.1).
   Rule (Q20): items are sorted by category, then by the **name without a trailing size word**, then **large before
   small**, then by the rest of the name; the size words are *Velký / Velká / Large* (large) and *Malý / Malá / Small*
   (small), compared case-insensitively. Items that carry no size word are sorted as before (by name). The default beer
   of 3.8 ("the first beer of the menu") follows this order.
5. **Haptic feedback when a beer is added by drawing a bar.** `Haptics.tick()` is called by `BeerCheckView.countBeer()`
   since milestone 18 but was never tried on a phone. The feedback must come **at the moment the beer is accepted**
   (when the finger is lifted and the line appears, not after the 0.25 s fade) and must be perceptible: a short click of
   the standard constant `CONFIRM` / `VIRTUAL_KEY` (Android 11+, else `KEYBOARD_TAP`) instead of a weak tick. It is also
   given by the "+" button. Not testable with `adb`; judged on a real phone (milestone 30 / 20).

### 3.12 Locations [new, Phase 3]

- **Terminology:** *address* of a session becomes **Location** (Czech: **Podnik**) in all texts: the session dialog, the
  Sessions list, accessibility texts. The database column `session.address` is kept (3.10).
- **Main menu entry "Locations" / "Podniky"** (pin icon), **below "Sessions"**.
- **Locations screen:** a list of the locations (sorted by name) with a **"+" button** below it, like the menu
  configuration screen **[Phase 3 UI tweaks, 3.18: the button is always visible and is not part of the scrolling list]**. The "+" opens a **dialog with a text field for the name** and the buttons **OK** and **Cancel**.
  A tap on a location opens the same dialog to rename it (Q21). The name is required (trimmed, not empty) and must be
  unique (case-insensitive); the message is localized.
- At the bottom: a **Clear all** button (confirmation; hidden while the list is empty or the selection mode is on) and
  the **selection mode** of 3.11 (long press, checkboxes, cancel / select all / trash bin) for deleting selected
  locations. Deleting a location never changes the sessions that used it.
- **Choosing the location when a session starts.** After the user chooses the check type (standard or beer) **and there
  is at least one location**, a dialog with the locations appears (a radio list) with the buttons **OK** and **Skip**:
  - the **last used location** is selected by default (the one chosen by the previous session start; the setting
    `last_location`); if there is none or it was deleted, the **first location** of the list;
  - **OK** → the session gets that location (stored in `session.address`) and its **name becomes
    `<Location> - <Date>`**, the date being `yyyy-mm-dd` as in 3.7 (example: `U Fleků - 2026-11-17`);
  - **Skip** → no location; the name is the date only, as before;
  - with **no location** configured the dialog is not shown;
  - the **Back** button / tapping outside cancels the start: the check screen stays in the *new session* state (Q21);
  - for a beer check the order is **type → location → beer selection** (3.8 rule 1).
- A location chosen at the start can be changed later in the session dialog of the closed session (a text field, as
  before).

### 3.13 Guest dialog [changed, Phase 3]

The guest dialog (3.9) is **pre-filled** and gets new fields. The fields, defaults and ranges:

| Field | Default | Range | Notes |
|-------|---------|-------|-------|
| Name | "Guest" / "Host" | not empty | as before |
| Gender | male | male / female | **two radio buttons** (the values *not specified* and *other* disappear; existing guests with those values become *male*) |
| Age | 35 | 18 – 100 years | whole number |
| Weight | 75 kg | 40 – 400 kg | decimal comma and point |
| **Height** *(new)* | 180 cm | 140 – 220 cm | whole number |
| **Beer grace period** *(new)* | 10 minutes | 0 – 1000 minutes | whole number (3.16); 0 = one reminder only |
| **Average beer consumption time** *(new)* | 30 minutes | 1 – 1000 minutes | whole number; it shows the **current** value, which is calculated from the beer records (3.14); typing a different value **overrides** it and starts the calculation from the beginning |
| **Sobriety threshold** *(new, milestone 35b)* | 0.3 ‰ | 0 – 1 ‰ | decimal (comma and point); the sober time estimate counts toward it (3.15, 3.19) |

- **A value that does not pass the check when the dialog is confirmed is replaced by its default** (an empty or
  non-numeric field counts as not passing; there is no error text and no blocking). The dialog then stays open and shows the
  replaced values with the info line "Values out of range were reset to the defaults." so that the user sees what happened;
  pressing *Save* again leaves it (Q22).
- **Upgrade:** a guest saved by Phase 2 keeps every value that is inside the new range; every other value (empty, out of
  range) becomes the default (migration 5, 3.10).
- The age and the weight now matter: together with the gender and the height they are the inputs of the alcohol
  concentration (3.15).

### 3.14 Beer check: entry area, beer history, average consumption time, glass [new, Phase 3]

**Entry area (the top of the beer check screen).** It is reworked so that it looks like an **entry of the standard
check** (3.3) and has the **same size**, with these differences:

- **Row 1:** the **"−" button** (which was missing), the name of the beer with its volume and alcohol as secondary text,
  the **counter** and the "+" button, exactly like `EntryRow`; **without the category icon**. The "−" removes the last
  beer (and its beer record) after the same confirmation as the long press on the counter (Q12); at counter 0 it is
  disabled (the beer is chosen once; it is not removed like an entry). The former big counter is replaced by the counter
  of the row. The tally area below stays as in 3.8 and takes the rest of the screen.
- **Row 2:** three parts, from left to right:
  - on the **left the big beer glass**, bigger than the icon of a normal entry, which is **animated** (below);
  - in the **middle the alcohol concentration** in ‰ with its sign, e.g. `0,45 ‰` (3.15);
  - on the **right the sober time estimate** (3.15).
- In landscape the area is on the left as before (3.8 / milestone 19).

**The glass.** A beer glass whose content has **20 states**, `0` (empty) … `19` (full):

- when a beer is added the glass is **full** (19); it **empties as time passes** according to the average beer
  consumption time *A* and the time *t* since the last beer record: `state = round(19 × (1 − min(t / A, 1)))`, so it is
  empty after *A*; with no beer record yet (or a Phase 2 check without records) it is **empty**;
- the state is a pure function (`fillState(elapsed, average)`, unit-tested) of the stored times, so it is right after a
  restart; the display is refreshed at the moment of the next change of the state (a timer of `A × 60 / 19` seconds at
  most), not every frame;
- **[29a]** the glass is drawn like the beer icon of the item configuration (a mug with a handle, ribs and a foam cap), and a **sun** in its top right
  corner shows the state as the weather: smiling when full, a straight mouth at the half, a frown when nearly empty; the 8 rays stay in all directions
  and only get shorter; under 50 % a first cloud appears far from the sun, then a second one, and both come closer as the beer goes until they cover
  the sun (under 15 %), when the lightning appears; rain under 30 %. **[Phase 3 follow-up, 3.17 / milestone 33: the clouds do not rise from
  below any more; they appear to the left and to the right of the sun and come closer to it from both sides; everything else of the sun stays.]**
  **[29b]** The mug is a bellied "puclak" and its curved shading (a gradient and
  ribs that follow the bulge) is drawn at any fill, also when the mug is (half) empty; **[Phase 3 UI tweaks, 3.18: the foam cap melts away
  gradually as the beer goes: full with a full mug, shrinking (the cap and its bubbles) with the level, and gone at the half of the mug]**;
- the glass is a new vector drawing (own copyright) with a liquid area whose height is the state (an SVG with a clip, or a
  QML `Shape`); the contrast in both themes follows the rules of milestone 8; its accessible name tells the fill in
  percent.

**Beer history** (a section at the **bottom** of the beer check screen):

- a list of the **date and time records** (`yyyy-mm-dd HH:mm`, newest first; **no seconds** and the date format of 2.1), one per added beer (also from the "+"
  button); **only the last record is shown** while the section is folded; **[Phase 3 follow-up, 3.17: the date is aligned to the left, the time to the
  right and in bold; the date is bold too on a row whose date differs from that of the previous (older) record]**;
- **touch or a swipe up** unfolds it **up to the middle of the screen**, showing all records (with a scroll bar when
  they do not fit); **touch or a swipe down** folds it back. A swipe down inside the unfolded list scrolls the list when
  it is not at its top, and folds the section when it is (Q25); the section is **not** part of the area of the
  counting gesture (3.8 rule 4), so these swipes never count a beer;
- taking a beer back (the "−" button, the long press) deletes the last record;
- a Phase 2 check that has beers but no records shows an empty history, and the glass and 3.15 treat it as having no
  time information.

**Average beer consumption time** (per guest, in minutes; Q23). It is **calculated, not stored**: a pure function of the
configured value and the beer records of the current check, so it is right after a restart and after taking a beer back.

- the **configured value** *A₀* of the guest dialog (3.13, default 30, `guest.avg_beer_minutes`) is the starting value;
- the average is calculated from the **last 3 beer records, i.e. the last 2 intervals** between them (*d₁* older, *d₂* newer,
  in minutes):
  - **no or one beer record** (no interval yet): `A = A₀`;
  - **two records** (one interval): `A = (A₀ + d₁) / 2`;
  - **three or more records** (two intervals): `A = (d₁ + d₂) / 2`;
  - the result is kept between 1 and 1000 minutes;
- **override:** when the user changes the value in the guest dialog, it becomes the new *A₀* and **the calculation starts from
  the beginning**: only the beer records added **after** the edit count (the time of the edit is stored as
  `guest.avg_edited_at`, so older records are ignored: this is the "precedence"). If the user only opens the dialog and
  saves without changing the shown value, nothing is overridden (the shown value is rounded to whole minutes and must not
  replace *A₀*);
- the calculation is per beer check: the first beer of a new check starts from *A₀* again.

### 3.15 Alcohol concentration and sober time estimate [new, Phase 3]

Both are shown in the second row of the entry area (3.14) and computed from the **formula of the author** (`Docs/3.0_Pivnicek_phase_3.txt`,
"Formula to calculate Alcohol concentration and Sober time estimate"; the code of the document is a C++ function with
Czech names, which is translated into a C++ class `AlcoholCalculator` with English names, same arithmetic, same constants):

```
alcoholGrams  = volumeMl × (alcoholPercent / 100) × 0.8                   // density of ethanol, g/ml
r, beta       = male: 0.70, 0.15   female: 0.60, 0.12                     // beta in per mille per hour
if height > 0 and weight > 0:                                             // Watson: total body water in litres
    tbw = male:   2.447 − 0.09156·age + 0.1074·height + 0.3362·weight
          female: −2.097 + 0.1069·height + 0.2466·weight
    r   = tbw / weight
concentration = max(0, alcoholGrams / (weight · r) − beta · hoursSinceStart)   // per mille
hoursToSober  = concentration > 0 ? concentration / beta : 0
```

**The average beer consumption time is taken into account** (the document: "if the average is 30 minutes and 5 minutes
have elapsed since the beer was added, only 1/6 of the beer has been consumed"). The newest beer is not counted as drunk at
the moment it is added; it is consumed evenly over the average beer consumption time *A* (3.14). **[Phase 3 follow-up,
corrected by the author in `AlcoholCalculator::consumedVolumeMl`: only the *newest* beer is counted by its consumed
fraction. Every older beer counts in full: adding another beer means the guest has finished the previous one (or at least
has taken it into account), so its consumption is not stretched over *A* any more. Before the correction every beer was
counted by its own fraction, so the second beer in a row lowered the concentration again.]**

```
consumedFraction(beer)   = min(1, (now − addedAt) / A)
consumedVolumeMl         = (n − 1) × volumeMl  +  volumeMl × consumedFraction(newest beer)      // n records, oldest first
```

*(the record times are passed **sorted, oldest first**; with one record the sum is only the second term, with no record it
is 0)*

- **Inputs:** gender, age, weight and height of the guest (3.13); `volumeMl` = **`consumedVolumeMl`** (the formula above, each
  beer of the volume of the beer of the check); `alcoholPercent` = alcohol of the beer (both from the snapshot
  of the beer check); `hoursSinceStart` = the time since the **first** beer record, in hours; *A* is the current average of
  3.14. Without any beer record (or for a Phase 2 check without records) the concentration is 0 and the estimate shows "–".
  The sober time estimate answers "if I stop drinking right now", so the part of the newest beer that is not yet consumed is not
  counted; the estimate therefore moves later while the newest beer is being consumed and stays constant once it is
  consumed.
- **[Phase 3 follow-up] Alcohol metering** (setting, 3.5 / 3.17): *Continuous* (default) is the calculation above. **Immediate**
  counts every beer in full **the moment it is added**: `consumedVolumeMl = n × volumeMl` (the elimination from the first
  beer, the formula and everything else stay). The glass (3.14) and the average consumption time are not affected. A change of
  the setting recalculates the displayed values at once.
- **Alcohol concentration:** shown in per mille with two decimals in the locale format and the sign **‰**: `0,45 ‰`
  (`NumberFormat`); recalculated at every beer, every time the check screen appears, and **once a minute** (**every
  second while the last beer is still being consumed**, so the value rises together with the glass of 3.14, even for an
  average of one minute; the state of the glass changes with it).
- **Sober time estimate:** *by default the date and time at which the guest gets sober* (`now + hoursToSober`, shown as
  `yyyy-mm-dd HH:mm`, with no date part when it is today: `23:40`); **a touch changes it to the remaining time
  `HH:MM`** (**no seconds**, rounded up to the whole minute, refreshed once a minute); **another touch returns it** to the date
  and time. When the concentration is 0 it shows "Sober" / "Střízlivý" in both states. The choice of the view is not stored.
  **[Phase 3 follow-up: the label above the value says which view it is: "Sober at" / "Střízlivý v" for the date and time,
  "Sober in" / "Střízlivý za" for the remaining time, 3.17.]**
  **[Phase 3 sobriety threshold, 3.19: the estimate counts toward the sobriety threshold of the guest (3.13):
  `hoursToSober = max(0, (concentration − threshold) / β)`, so "Sober" / "Střízlivý" is shown as soon as the concentration
  is at or below the threshold. The displayed concentration is not affected.]**
- **Limits of the model** (Q24): the newest beer is consumed evenly over the average time (the older ones count in full), and the elimination is counted from
  the first beer, so a long break followed by new beers is still underestimated. The estimate is a rough calculation,
  **not a measurement and not a statement that driving is safe**; the About screen (3.6) gets a sentence saying so
  (milestone 28).

### 3.16 Reminders of a missed beer [new, Phase 3]

If **`last beer record time + average beer consumption time + beer grace period`** elapses (the values of 3.14 and 3.13), the
application **notifies the guest that a beer has probably been forgotten** ("Did you forget to add a beer?" /
"Nezapomněl(a) jsi přidat pivo?"):

- the **second** notification comes after **another beer grace period**, the **third** after one more; **after the third
  the reminders are paused until another beer is added** (a new beer starts the series again). With a grace period of
  **0** (allowed, 3.13) only one notification is produced, because there is no further grace period to wait for;
- the reminders exist only in an **active beer check with at least one beer record**; closing the session or removing the
  last beer cancels them; the average (3.14) and the grace period are those of the guest at the time;
- **The notification is delivered even when the application is minimized or not active, and tapping it brings the user
  to the application (decided, Q26).** **[Phase 3 follow-up, Q28: only while the application is running, i.e. it is in the
  foreground or minimized (in the list of recent apps). When the user dismisses it from the recent apps, the pending alarms
  and notifications are cancelled and none are scheduled until the application is started again; the whole feature can be
  switched off in the settings (3.5 / 3.17).]** Therefore the notifications are **scheduled in Android, not kept by a timer of
  the process**:
  - the whole series (up to 3 notifications) is scheduled with the Android `AlarmManager` (inexact alarms that are allowed
    while idle: `setAndAllowWhileIdle`; no exact-alarm permission is needed, a delay of a few minutes in Doze is accepted);
    every alarm is received by a small Java `BroadcastReceiver` (`android/src/…`, built by Gradle with the package) that
    posts the notification **without Qt running**; the text is passed with the alarm and is therefore scheduled again
    when the language changes;
  - **tapping the notification** starts the application's activity (a `PendingIntent` of the launcher intent; the running
    instance is brought to the front);
  - the series is **rescheduled** whenever a beer is added or taken back, the average or the grace period is edited, the
    session starts or ends, and when the application starts (alarms do not survive a reboot of the phone; a notification
    that is already overdue is **not** replayed, only those still due are scheduled); pending notifications and alarms are
    **cancelled** when a beer is added or the session is closed;
  - **permission:** `POST_NOTIFICATIONS` (Android 13+) is requested with `QCoreApplication::requestPermission` the first
    time a beer check gets its first beer; without it no reminders are scheduled and the application does not ask again until the
    next first beer. The permission is added to the manifest, to the allow-list of the audit (2.5.2) and to the data note of
    the About screen; the notification channel is "Reminders" (default importance);
  - the notification text does not name the guest.
- **Pure logic:** `ReminderSchedule` (due time of the *k*-th notification, how many are due, pausing, grace 0) is C++ without
  Qt Android types and is unit-tested; the JNI / Java part is thin.

### 3.17 Phase 3 follow-up [new, Phase 3 follow-up]

Requirements from `Docs/3.2_pivnicek_phase_3_followup.txt` (the author's remarks after testing Phase 3). The decisions that interpret
them are the questions Q28–Q32 (6.4), **confirmed by the author (2026-11-18), now decisions**. The numbers in brackets are the milestones.

1. **Alcohol metering** *(31)*. `AppSettings::alcoholMetering` (`"continuous"` / `"immediate"`, the setting key `alcoholMetering`,
   default `continuous`) is already stored in the database by `AppSettings`; it is now passed to `AlcoholCalculator::estimate()`
   (the `TODO` there) and shown in the **settings screen** (3.5) as a section **"Alcohol metering" / "Měření alkoholu"** with two
   radio buttons **"Continuous" / "Průběžné"** (default) and **"Immediate" / "Okamžité"**. *Continuous* is the calculation of 3.15; in
   *Immediate* every beer counts in full at the moment it is added: `volume = n × beerVolumeMl` (Q30). The change takes effect at once
   (the displayed concentration and sober time are recalculated).
   The corrected `consumedVolumeMl` (only the newest beer by its consumed fraction) is described in 3.15.
2. **Back button** *(32)*. The Android Back button **no longer folds the application**: on the check screen (the bottom of the
   navigation stack) it does nothing; on every other screen and dialog it goes back / closes as before (Q29). *(Replaces the
   text of 3.2, the comment in `Main.qml` says "left to the system (leaves the app)".)* The application is left only by the Home button
   or the system gesture.
3. **Notifications switch** *(32)*. The settings screen (3.5) gets a switch **"Notifications" / "Oznámení"** (default on, key
   `notifications`). Off = the feature of 3.16 is off: nothing is scheduled, pending alarms and notifications are cancelled, the
   permission is not asked for. Turning it on schedules the series of an active beer check again.
4. **Reminders only while the application is running** *(32, Q28)*. The reminders of 3.16 work while the application is running
   (in the foreground or minimized, i.e. in the list of recent apps). When the user **dismisses the application** (swipes it away
   from the recent apps), the alarms and the notifications that are still on the screen are **cancelled** and nothing is scheduled
   again until the application is started again. This replaces the part of 3.16 / Q26 that delivered the notification
   "even when the application is not active"; the Android `AlarmManager` is still used so that the notification arrives with the screen off.
5. **Sun animation** *(33)*. The clouds do not come from the bottom to the sun any more: when they appear (under 50 %), they are
   **on the left and on the right of the sun** (one on each side, at the height of the sun, far away) and **come closer to it from both
   sides** as the beer runs out, until they cover it (under 15 %). The rest (the smile, the rays, the lightning, the rain, the
   thresholds) is unchanged.
6. **Sober time estimate** *(33)*. No seconds: the remaining time is `HH:MM` (rounded up to whole minutes, refreshed once a minute, so the one-second
   timer is not needed any more). The label above the value says which view is shown: **"Sober at" / "Střízlivý v"** for the date
   and time, **"Sober in" / "Střízlivý za"** for the remaining time (Q31). When the guest is sober the value shows "Sober" /
   "Střízlivý" and the label is not shown.
7. **Beer history** *(33)*. No seconds (`HH:mm`). A row is laid out as the **date on the left** (normal weight) and the **time on the right in bold**.
   **The date is bold too on a row whose date differs from the date of the previous (older) row** (the first record of a new day, when the
   session goes past midnight; the first record of the session is not bold in its date) (Q31). The dates follow the language (2.1).
8. **Standard check** *(34)*. A newly added entry starts with **counter 1** instead of 0 (3.3). `CheckModel::addEntry` and its
   tests change; "−" at 1 gives 0, "−" at 0 still removes the entry.
9. **Total price of the beer check** *(34, Q32)*. If the beer of the check has a **price** (non-empty and greater than 0), the **total of the check**
   (`price × beer count`) is shown **at the bottom right of the tally area**:
   - in a **handwriting font** (a font under the SIL Open Font License bundled as a resource, loaded by a QML `FontLoader`; licence
     notice in `LICENSES/`, `THIRD_PARTY_NOTICES.txt` and the About screen, 2.5.1 rule 7), in the same pen colour as the marks;
   - **double underlined**: two lines drawn by hand like the marks (slightly curved and tilted, not perfectly straight; a QML `Shape`);
   - the number is formatted with the locale (`NumberFormat`, a decimal comma in Czech); there is no currency symbol (the price of an item has none);
   - it is **recalculated at every beer and every beer taken back** and hidden at 0 beers; it never overlaps the marks: the marks are
     laid out above it (the sheet is rescaled as in 3.8 rule 5);
   - the accessible name is "Total: N" / "Celkem: N". The standard check has no total (6.1 rule 7 stays valid for it).

### 3.18 Phase 3 UI tweaks [new, Phase 3 UI tweaks]

Requirements from `Docs/3.3_pivnicek_phase_3_UI_tweaks.txt` (milestone 35a):

1. **Foam of the glass** *(35a)*. The foam did not disappear as the beer went. It now **melts gradually** with the level: `foam = clamp((level − 0.5) × 2, 0, 1)`
   (1 with a full mug, 0 at the half of it and below). The cap of the foam is `6 × foam` units high and its bubbles are scaled by `foam`, so at the
   half of the beer there is no foam any more (3.14).
2. **The "+" button is always visible** *(35a)*. On the **menu configuration screen** (3.2) and on the **locations screen** (3.12) the round "+" button is
   **no longer the footer of the list** (it scrolled away with many records): it is in a **fixed strip under the list**, above the *Go to check* /
   *Clear all* button. The list takes the rest of the screen. On the locations screen the strip is hidden in the selection mode (as the button was);
   without the *Clear all* bar under it (an empty list) the strip keeps the bottom safe area. The hint of an empty list stays as the footer of the list.
3. **New item without a pre-filled name** *(35a)*. The item configuration dialog (3.1, 3.2) opens a new item with an **empty name** and no price.
   **Volume and alcohol are pre-filled by the category**: Beer **500 ml / 5 %**, Drinks **40 ml / 40 %**, Food none (the fields are hidden). Nothing
   else is pre-filled. Switching the category of a new item changes the two values only when they still hold the defaults of the previous category
   (`MenuItemModel::itemDefaults(category)`, `MenuItemData::forNewItem()`). The values of an edited item are never touched.

### 3.19 Sobriety threshold and the category toolbar [new, Phase 3 sobriety threshold]

Requirements from `Docs/3.4_pivnicek_phase_3_sobirety_threshold.txt` (milestone 35b). The decisions that interpret them are
the questions Q33–Q35 (6.5, **proposed and implemented, awaiting the author's confirmation**).

1. **Sobriety threshold** *(Czech: práh střízlivosti)*. A new field of the guest dialog (3.13): the alcohol concentration
   in **per mille** that counts as sober, default **0.3**, minimum **0**, maximum **1**, a decimal (comma and point are
   accepted; the replace-by-default rule of 3.13 applies). It is stored per guest (`guest.sobriety_threshold`, migration 7,
   3.10). The **sober time estimate** (3.15) is calculated **toward this value**: the time until the concentration falls to
   the threshold, `hoursToSober = max(0, (concentration − threshold) / β)`; at or below the threshold the guest counts as
   sober ("Sober" / "Střízlivý"). The **alcohol concentration display stays as it is** (the real value, not reduced by the
   threshold; Q33).
2. **Category toolbar of the menu configuration screen.** The menu configuration screen (3.2) gets the **same horizontal
   toolbar with the 3 categories as the item configuration dialog** (one shared component, `CategoryBar`); the list shows
   **only the items of the selected category** (keeping the order of 3.11 point 4). The screen opens with *Beer* selected;
   the "+" button adds a new item **of the selected category** (the item configuration dialog opens with it pre-selected,
   so the volume and alcohol defaults of 3.1 follow it; Q34). The empty-list hint names the category.
3. **The same mechanism in the "add item" dialog of the standard check** (the item picker, 3.3): the toolbar above the
   list filters the choice. The selected category is kept while the application runs and is not stored (Q35).
4. **The beer check stays as it is**: the beer selection (3.8) offers only beers and gets no toolbar.

## 4. Architecture

Files that exist today are listed plainly; planned files carry the number of the milestone that creates them.
Screens are renamed to the terminology of 2.4 in milestone 10.

```
Pivnicek_2/
├─ CMakeLists.txt
├─ Build_scripts/           # build and emulator scripts (see 1.4)
│  ├─ build.ps1 / build-x86_64.ps1 / build-arm64.ps1
│  ├─ install-x86_64.ps1 / run-x86_64.ps1
│  └─ build-and-sign-arm64.ps1
├─ SPEC.MD, COPYRIGHT
├─ Pivnicek_phase_2.txt      # the author's Phase 2 requirements (merged into this document; kept as the source)
├─ LICENSES/                 # [9, done; bundled into the application by 13] FREEWARE.txt, LGPL-3.0.txt, GPL-3.0.txt, THIRD_PARTY_NOTICES.txt
├─ tools/                    # [9, done] check-apk-libraries.ps1, generate-notices.ps1, qt-module-allowlist.txt
├─ tmp/ , bin/               # build trees / results, not in git
├─ android/                  # AndroidManifest.xml (splash theme, [9] permissions removed), res/ (icon, splash)
│                              # src/ ([29]: the Java BroadcastReceiver of the reminders; [32]: a service that cancels them when the task is dismissed)
├─ src/
│  ├─ main.cpp
│  ├─ localization.{h,cpp}   # language: from the system or from the setting [12]; switches it at run time
│  ├─ numberformat.{h,cpp}   # locale-aware numbers and "500 ml · 4,7 %" (QML singleton NumberFormat)
│  ├─ haptics.{h,cpp}        # haptic feedback (QML singleton Haptics, Android only)
│  ├─ database.{h,cpp}       # connection, schema, migrations (v3), guests, sessions, checks, entries
│  ├─ item.{h,cpp}           # ItemCategory, item / entry data, validation
│  ├─ menuitemmodel.{h,cpp}  # items of the menu (QAbstractListModel)
│  ├─ menucategorymodel.{h,cpp}  # [35b] the items of one category: the filter of the category toolbar (3.19)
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
│  ├─ beermarks.{h,cpp}      # [18, done] which of the 5 shapes a mark has (deterministic), size of a mark
│  ├─ locationmodel.{h,cpp}  # [23] locations (QAbstractListModel), last used location
│  ├─ beerrecord.{h,cpp}     # [26] beer record, the calculation of the average beer consumption time (pure logic)
│  ├─ beerfill.{h,cpp}       # [27] the state 0..19 of the glass from the elapsed time (pure logic)
│  ├─ alcoholcalculator.{h,cpp}  # [28] the formula of 3.15 (pure logic)
│  ├─ reminderschedule.{h,cpp}   # [29] due times of the missed-beer reminders (pure logic)
│  └─ notifier.{h,cpp}       # [29] scheduling of the alarms through JNI and the notification permission (QML singleton Notifier)
├─ qml/
│  ├─ Main.qml               # window, application bar, main menu, navigation
│  ├─ CheckScreen.qml        # (was CheckPage) new session view / standard check / beer check
│  ├─ EntryRow.qml           # (was CheckRow)
│  ├─ MenuConfigurationScreen.qml   # (was MenuConfigPage)
│  ├─ ItemConfigurationDialog.qml   # (was ItemEditForm)
│  ├─ ItemPickerDialog.qml, ItemSummary.qml, ConfirmDialog.qml, DialogButton.qml, AddButton.qml
│  ├─ CategoryBar.qml        # [35b] the shared toolbar with the 3 categories (3.19)
│  ├─ Icons.qml, Style.qml
│  ├─ SettingsScreen.qml     # [12]
│  ├─ AboutScreen.qml        # [13, done]
│  ├─ NewSessionView.qml     # [15] two big icons: beer check / standard check
│  ├─ GuestDialog.qml        # [16, done]
│  ├─ SessionsScreen.qml, SessionDialog.qml    # [17]
│  ├─ BeerSelectionDialog.qml, BeerCheckView.qml, TallyMarks.qml   # [18, done]
│  ├─ SelectionBar.qml, SelectableRow.qml    # [22] shared selection mode (checkboxes, cancel / select all / trash bin)
│  ├─ LocationsScreen.qml, LocationDialog.qml, LocationChoiceDialog.qml   # [23, 24]
│  ├─ BeerEntryArea.qml, BeerGlass.qml       # [27] the entry area of the beer check and its animated glass
│  ├─ LoadingScreen.qml                      # [29a] the loading animation at start (beer level 20 % → 70 % → 100 %)
│  ├─ BeerHistory.qml                        # [26] the folding list of the beer records
│  ├─ BeerTotal.qml                          # [34] the total price of the beer check: handwriting font, double underline
├─ resources/icons/          # SVG icons (+ settings, info, guest, sessions, standard check [12-17]; cancel, select all, trash bin, pin [22-23]; beer glass [27])
├─ resources/marks/          # [18, done] mark1.svg … mark5.svg: the five hand-drawn tally marks
├─ resources/fonts/          # [34] the handwriting font of the beer check total (SIL OFL; its licence goes to LICENSES/)
├─ translations/             # pivnicek_cs.ts, pivnicek_en.ts
└─ tests/                    # Qt Test (desktop toolset only): tst_item, tst_numberformat, tst_database,
                             # tst_menuitemmodel, tst_checkmodel, tst_translations, tst_licensing; planned:
                             # tst_menuseeder [11, done], tst_settings [12, done], tst_aboutinfo [13, done], tst_session [14, done], tst_guest [16, done], tst_swiperecogniser [18, done], tst_beermarks [18, done];
                             # Phase 3: tst_location [23], tst_beerrecord [26], tst_beerfill [27], tst_alcohol [28], tst_reminders [29]; Phase 3 follow-up: tst_alcohol / tst_settings / tst_checkmodel / tst_session / tst_beerrecord extended [31–34];
                             # Phase 3 sobriety threshold: tst_guest / tst_alcohol / tst_menuitemmodel extended [35b]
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
- Make `Build_scripts/build.ps1` (section 1.4) work with the real project for both Android toolsets.

**Acceptance:** the empty app starts on `Medium_Phone_API_37.0` (x86_64), and an `arm64-v8a` debug APK builds
successfully (it cannot run on the emulator, but must build and package). Both are produced by
`Build_scripts/build.ps1` into `bin/Debug-android_x86_64` and `bin/Debug-android_arm64_v8a`.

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
  `.\Build_scripts\build.ps1 -Toolset mingw_64 -Test`; the details of each test are also written to `tmp/Debug-mingw_64/tst_*.log`.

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

**Implementation plan for Phase 2 (milestones 9–19; the release, formerly 20, is milestone 36)**

**Milestones 0–19 are done.** The release (the former milestone 20) is the **last milestone, 36**. Phase 3 (milestones 21–30) follows the Phase 2 plan below; its overview is
in *Implementation plan for Phase 3* after milestone 19. Every milestone follows the rules of the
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
| 20 → 36 | Release for real phones (the former milestone 9); **moved to the end, after the Phase 3 follow-up** (Q27): see milestone 36 | M | Q16, Q27 | 9, 13, 19, 35 |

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
### Milestone 10 – Terminology and the changed behaviour of the check screen *(done)*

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

*Checkpoint: after milestone 13 a release (milestone 36) of "Phase 1.1" is possible.*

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
- **Verified:** all 15 desktop tests pass; Debug APKs build for `x86_64` and `arm64_v8a`; `qmllint` reports nothing new (29 warnings, all in files of Phase 1). Emulator: landscape, dark theme, English and Czech, language change at run time, kills in every session state and in the middle of a swipe, 500 marks, 200 closed sessions, and **the upgrade test** (the milestone 8 package built from its commit, data created, this build installed over it: items and check entries survived, the session was named by the date). *Not tried* (needs a real phone, milestone 36): the feel of 2 cm and of the gesture, the haptic tick, a multi-touch swipe and the mouse wheel (`adb shell input` cannot make them), TalkBack itself (only the accessibility tree was read).

### Milestone 20 – Release for real phones *(moved: it is now the last milestone, 36, after the Phase 3 follow-up)*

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

### Milestone 21 – Empty sessions, item order, haptic feedback of the drawn beer *(done)*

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

### Milestone 22 – Selection mode and *Clear all* in the Sessions screen *(done)*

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

### Milestone 23 – Locations *(done)*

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

### Milestone 24 – Choosing the location when a session starts *(done)*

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

### Milestone 25 – Guest dialog: pre-filled, new fields, new ranges *(done)*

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

### Milestone 26 – Beer records, beer history, average beer consumption time *(done)*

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

### Milestone 27 – Beer check entry area and the animated glass *(done)*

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

### Milestone 28 – Alcohol concentration and sober time estimate *(done)*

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

### Milestone 29 – Reminders of a missed beer *(done)*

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

### Milestone 29a – Polish from the author's test (`Docs/3.1_pivnicek_phase_3_polish.txt`) *(done)*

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

### Milestone 30 – Phase 3 polish and verification *(done)*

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

### Milestone 31 – Alcohol metering *(done)*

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

### Milestone 32 – Back does not fold the application; notifications switch; reminders only while the application runs *(done)*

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

### Milestone 33 – Beer check display: clouds of the sun, sober time estimate, beer history *(done)*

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

### Milestone 34 – Standard check entry starts at 1; total price of the beer check *(done)*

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

### Milestone 35 – Phase 3 follow-up polish and verification *(done)*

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

### Milestone 35a – Phase 3 UI tweaks (`Docs/3.3_pivnicek_phase_3_UI_tweaks.txt`) *(done)*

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

### Milestone 35b – Sobriety threshold and category toolbar (`Docs/3.4_pivnicek_phase_3_sobirety_threshold.txt`) *(done)*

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

### Milestone 36 – Release for real phones (arm64-v8a) *(the former milestone 20; the last milestone: the publication of the application)*

The release contains the whole of Phase 3 and of its follow-up (section 3, including 3.11–3.17); it is made after milestone 35.

- `Android arm64-v8a` Release build signed with a release keystore stored **outside** the repository; APK for
  side-loading and AAB for Google Play (optionally multi-ABI).
- **Licence gate:** `.\Build_scripts\build.ps1 -CheckLicenses` on the final package (2.5.2) – no GPL-only library, no unneeded
  permission (the only one added by the application is `POST_NOTIFICATIONS`, milestone 29); the About screen shows the right
  version; `LICENSES/` is complete (including the licence of the handwriting font, milestone 34); the Qt source link works; the Qt 6.12.0 source
  archive is stored with the release artifacts.
- **Privacy statement** / Google Play *Data safety* text (guest data, including age, weight and height, stays on the device; the
  notification permission is used only for the reminders of a missed beer, which can be switched off in the settings and work only while the
  application runs) and the store listing texts in Czech and English; the listing says that the alcohol estimate is not a measurement.
- Test on a real arm64 device: clean install, upgrade install from the previous release (the database must
  survive), data persistence, the feel of the beer check gesture, haptic feedback, the animated glass and sun, the total in the handwriting font,
  **Back does not fold the application**, and the reminders of a missed beer: with the application minimized and the phone asleep for a longer time, **not
  after the application was swiped away from the recent apps**, and not with the switch off.
- Final check of the copyright notices and of the translations.

**Acceptance:** the signed `arm64-v8a` package installs and runs on a physical phone and the whole functional
specification (section 3) is verified on it.

*Status: prepared, **not finished** – the signed package and the real-phone test need the author (no release keystore exists and no arm64 phone was available; the
only attached device is the x86_64 emulator). The milestone stays open until the checklist of `RELEASE.MD` section 5 is filled in on a phone.*

*Implementation Notes:*
- **Files:** `Build_scripts/build.ps1` (`-KeystorePath` / `-KeyAlias`: signs the APK and AAB through Qt's `QT_ANDROID_SIGN_APK/AAB`, the passwords from `QT_ANDROID_KEYSTORE_*_PASS` or asked for, a keystore inside the repository is refused, the unsigned APK is not copied to `bin/` next to a signed one), `tools/check-apk-libraries.ps1` (the audit fails when `aapt2` prints no manifest data; it used to report "(none)" permissions and pass), `android/AndroidManifest.xml` (`android:allowBackup="false"`: without it Android copied the database, with the guest's age, weight and height, to the user's Google account, against "stored only on this phone"), new `RELEASE.MD` (signing procedure, privacy statement and *Data safety* answers, Czech and English store listing, real-phone checklist, final checklist).
- **`CMakeLists.txt`:** unchanged (version 2.0.0, version code 1); no new `QML_ELEMENT` types.
- **Verified:** a Release `arm64-v8a` APK and AAB built (`bin/Release-android_arm64_v8a`, unsigned): the library audit passed (64 libraries, no Quick3D / `qmldbg`), the permissions are `POST_NOTIFICATIONS` and the library's own `DYNAMIC_RECEIVER_NOT_EXPORTED_PERMISSION`, `allowBackup=false`, version `2.0.0` / code 1; the signing path worked with a throwaway keystore (deleted; the result carried a v3 signature); desktop tests 20/20; the three Qt source addresses of the About screen answered HTTP 200 (the archive is 423 MiB).
- **Left for the author:** make the release keystore and sign (`RELEASE.MD` 1), store the Qt 6.12.0 source archive with the release, publish the privacy statement with a contact address, make the store graphics, run `RELEASE.MD` section 5 on a real arm64 phone (including the upgrade install, which needs an earlier release with a lower version code).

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
   *(still valid for the standard check; **[Phase 3 follow-up]** the beer check shows the total price, Q32, milestone 34)*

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
| Q5 | "New item will start with counter 0": does this mean a **newly added entry** on the check (which is how it is specified now), or a newly configured item? | A newly added entry starts at 0. **Reversed by the Phase 3 follow-up (3.17, milestone 34): it starts at 1.** | 10 |
| Q6 | "Back from the item configuration dialog brings you to the check screen": does it apply to the toolbar arrow too, and what do **Save** and **Delete** do? | Both back controls go to the check screen; Save / Delete return to the menu configuration screen. | 10 |
| Q7 | Does "−" at counter 0 remove the entry **without** confirmation? | Yes, at once (long-press removal keeps its confirmation). | 10 |
| Q8 | Exact choices of the settings screen. | Theme: System / Light / Dark. Language: System / Čeština / English. | 12 |
| Q9 | Czech words for "session" and the related texts. | "Posezení" ("Nové posezení", "Posezení" in the main menu); "Host" for guest. | 15 |
| Q10 | Does "New session" ask for a confirmation? | Yes (a closed session cannot be re-opened). | 15 |
| Q11 | When does the *new session* state end, and can the name of an active session be changed? | When a check type is chosen. The name can be changed by tapping the title (the session dialog of milestone 17). | 15 |
| Q12 | Beer check details: undo of a mark, tally layout when the area is full, exact swipe recognition, an alternative to the gesture for accessibility, changing the beer after the start. | Long-press on the counter removes the last mark; when the area is full all marks shrink together (rescaling), no overlap; thresholds of 3.8; a visible "+" button next to the counter; the beer is chosen once. | 18 |
| Q13 | What can be edited in a closed session? Can its content be viewed? | Name, date, address; the content is shown read-only in the session dialog; delete with confirmation. | 17 |
| Q14 | Guest fields: gender values, units, ranges, defaults, which are mandatory. | As in the table of 3.9; only the name is mandatory. | 16 |
| Q15 | What is the "advanced beer functionality" (alcohol-in-blood estimate from age / gender / weight?). | Out of scope now; the data is stored. **Superseded by Phase 3:** it is specified in 3.14–3.16 (milestones 26–29). | 18 |
| Q16 | Is "Phase 1.1" (milestones 9–13) released first, or only after Phase 2? | Release after milestone 13 as a checkpoint, then the final release after 19. | 36 |
| Q17 | What happens to the check of an existing installation when Phase 2 arrives? | It becomes the standard check of an active session named by the date of the upgrade; an empty check → new session state. | 14 |
| Q18 | The freeware terms: wording, whether copying / redistribution is allowed, a contact address, a privacy statement. | The draft of 3.6, no contact address. | 9, 13 |

### 6.3 Resolved questions of Phase 3 (confirmed by the author, 2026-11-17)

The Phase 3 document (`Docs/3.0_Pivnicek_phase_3.txt`) was ambiguous or silent in the places below. **The author accepted the
proposals (2026-11-17), with the changes marked "Decided by the author" / "Reworded by the author" (Q23, Q24, Q26, Q27, and the
minimum grace period of 0, which also changed the document); they are now decisions** used by 3.11–3.16 and the milestones.

| # | Question | Decision (confirmed by the author) | Needed by |
|---|----------|----------------------------------------|-----------|
| Q19 | "A session with zero items": what is an item? | Zero **entries** (rows) of a standard check, or zero beers of a beer check; an entry with counter 0 still counts as an entry. Such a session is deleted, not closed. | 21 |
| Q20 | "Big variants precede small variants of the same name": how are they recognised, when the names are "Pilsner Urquell Velký" / "… Malý" (alphabetically small first) and user items are free text? | By the size word at the end of the name (*Velký/Velká/Large*, *Malý/Malá/Small*); sort by category, base name, large before small. No size word → as before. (The alternative, sorting by volume descending within the same base name, would also order 500 ml before 300 ml, but would not help a user item "Rum 0,04 l".) | 21 |
| Q21 | Details of the location flow and the selection mode that the document does not give: Back from the location dialog; renaming a location; duplicate names; Back in the selection mode; the title of the bar; what *Clear all* does in the selection mode. | Back cancels the start of the session (stays in *new session*); a tap renames a location; names are unique (case-insensitive); Back leaves the selection mode; the bar shows "Selected: N"; *Clear all* is hidden in the selection mode. | 22, 23, 24 |
| Q22 | "If any value does not pass the check upon confirmation it will be reset to its default": is the dialog closed, and is there a message? | The values are replaced and saved; the dialog stays open and shows an info line, *Save* again leaves it. | 25 |
| Q23 | "Recalculated according to the last 2 beer records … the second beer: the configuration value and the value between the 2 beers": the exact formula; what does an override do? | **Reworded by the author:** the average is calculated from the last 3 beer records (2 intervals). No interval yet (first beer): the configured value *A₀*; one interval (second beer): `(A₀ + d₁)/2`; two intervals: `(d₁ + d₂)/2`. It is calculated per beer check, not stored. An override in the guest dialog becomes the new *A₀* and starts the calculation from the beginning: a time stamp of the edit (`avg_edited_at`) says which records count (only those after it). Clamped to 1–1000. | 26 |
| Q24 | The formula assumes one even drink since the first beer. Is that enough? Does the application need a disclaimer? | **Decided by the author:** the calculation takes the average beer consumption time into account: a beer is consumed evenly over the average (30 min average, 5 min elapsed → 1/6 consumed); only the consumed volume enters the formula, elimination counts from the first beer. The About screen says it is a rough estimate, not a measurement and not a statement that driving is safe. A stepwise model (elimination per beer) is possible later. | 28 |
| Q25 | The beer history "unfolds by swipe up and folds by swipe down", but a swipe down is also the beer drawing gesture and the unfolded list scrolls. | The history is outside the gesture area; an unfolded list scrolls first, and a swipe down folds it only at the top; a touch folds it. | 26 |
| Q26 | How is "you will get notified" delivered, and how does the minimum grace period fit "if it is not 0"? | **Decided by the author:** the notification is delivered even when the application is minimized / not active, and tapping it opens the application: scheduled with `AlarmManager` and posted by a Java receiver (3.16, milestone 29), permission `POST_NOTIFICATIONS`. The grace period range is **0 – 1000** minutes (default 10); 0 means one notification only. **Partly reversed by the Phase 3 follow-up (Q28): only while the application runs, not after it is dismissed; and switchable.** | 29 |
| Q27 | Is the release (milestone 36) done before or after Phase 3? | **Decided by the author:** the release is postponed until **after Phase 3** (after milestone 30). | 36 |

### 6.4 Resolved questions of the Phase 3 follow-up (confirmed by the author, 2026-11-18)

`Docs/3.2_pivnicek_phase_3_followup.txt` is ambiguous or silent in the places below. **The author accepted all the proposals (2026-11-18) without changes; they are now decisions** used by 3.17 and milestones 31–36.

| # | Question | Decision (confirmed by the author) | Needed by |
|---|----------|----------------------------------------|-----------|
| Q28 | "Notifications only when the application is running; if it is dismissed by the user and only running in the background, it should not work": what is "dismissed", and does this reverse Q26 ("delivered even when the application is minimized")? | *Dismissed* = swiped away from the recent apps. Running in the foreground or minimized (still in the recent apps) keeps the reminders working, so Q26 stays valid for the minimized application and is reversed only for the dismissed one. Pending alarms and posted notifications are cancelled on dismissal; the application reschedules from the beer records when it is started again. | 32 |
| Q29 | "Back must not fold the application": what does Back do on the check screen? | Nothing (it is consumed). On every other screen, dialog and in the selection mode it works as before. Home and the system gesture still leave the application. | 32 |
| Q30 | What does *Immediate* alcohol metering change exactly? | Only the consumed volume: every beer counts in full at once (`n × volume`); the elimination from the first beer, the glass and the average consumption time stay. Applied at once when the setting changes; stored under `alcoholMetering` (`continuous` / `immediate`); default *Continuous*. | 31 |
| Q31 | The history: "if the date changes during the session, the date also becomes bold", and which texts for the sober estimate? | The date is bold on every row whose date differs from the previous (older) row, never on the oldest row. The sober estimate: "Sober at" / "Střízlivý v" (date and time) and "Sober in" / "Střízlivý za" (remaining time); the remaining time as `HH:MM`, rounded up. | 33 |
| Q32 | The total of the beer check: when is it shown, what does it contain, which font? | Shown when the price is greater than 0 and at least one beer is counted: `price × count`, locale number, up to 2 decimals, **no currency** (the item price has none). A bundled handwriting font under the SIL OFL (the licence and the notice are added to `LICENSES/`, the notices and the About screen). The double underline is drawn by hand-like lines. It reverses the "no totals" decision of 6.1 rule 7 **for the beer check only**. | 34 |

### 6.5 Questions of the sobriety threshold and the category toolbar (proposed with milestone 35b)

`Docs/3.4_pivnicek_phase_3_sobirety_threshold.txt` is silent in the places below. **The proposals were implemented by
milestone 35b and await the author's confirmation.**

| # | Question | Decision (proposed, implemented) | Needed by |
|---|----------|----------------------------------------|-----------|
| Q33 | "The sobriety estimate is calculated towards this value": does the threshold also change the displayed concentration or when "Sober" is shown? | Only the sober time estimate: `hoursToSober = max(0, (concentration − threshold) / β)`. The concentration shows the real value (the document: "the alcohol volume in blood will stay as it is now"). "Sober" / "Střízlivý" is shown as soon as the concentration is at or below the threshold. The field is a decimal like the weight (comma and point); a value outside 0–1 is replaced by the default 0.3 (the rule of 3.13). | 35b |
| Q34 | Which category does the menu configuration screen start with, and what does "+" add while a category is selected? | *Beer* (the first category, as in a new item). "+" opens the new-item dialog with the selected category pre-selected; the volume and alcohol defaults follow it (3.1). An item whose category is changed leaves the filtered list when it is saved. | 35b |
| Q35 | Does the item picker of the standard check remember the selected category? | While the application runs, yes (it is one dialog); it is not stored. The menu configuration screen starts at *Beer* every time it is opened. | 35b |

## 7. Out of scope (for now)

- iOS and a desktop version of the app (a desktop toolset is used only for unit tests), cloud sync, statistics,
  export, **several guests / several checks at a time** (the data model allows it, the user interface does not),
  totals of prices (except the total price of a beer check, 3.17). *(The "advanced beer functionality" of Phase 2 is in scope since Phase 3: 3.14–3.16.)*
- *(Moved into scope by the Phase 2 document: history of sessions, an in-app language switch.)*

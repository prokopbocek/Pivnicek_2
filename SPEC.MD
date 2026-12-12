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

The application offers:

- the **check screen** with a **standard check** (entries with counters), the **menu configuration screen**, persistence, Czech / English;
- licence compliance for the free Qt licence and an *About* screen; a simplified main menu and a settings screen; a pre-configured menu;
  the concepts of *guest*, *session* and a second type of check, the *beer check* with hand-drawn tally marks;
- management of closed sessions (selection mode, *Clear all*), **locations** of the pub, a guest dialog with the body data of the guest, and the
  "advanced beer functionality" of the beer check: beer history, average beer consumption time, an animated glass, the alcohol concentration,
  the sober time estimate and reminders of a missed beer;
- the *alcohol metering* and *notifications* settings, the total price of a beer check in a handwriting font, the sobriety threshold of the guest
  and the category toolbar of the menu.

The terminology of section 2.4 is used throughout this document.

### 1.1 Documentation files

The documentation is split so that everyday work reads only what it needs:

| File | Content | Read |
|------|---------|------|
| `SPEC.MD` (this file) | The **current, valid** specification: overview, cross-cutting requirements, functional specification, architecture, out of scope. Only the final behaviour; no history. | always |
| `MD files/MILESTONES.md` | The overview table of all milestones (`done` / `open`) and the description of the milestones that are still open (the optional release 36) and of future tasks. | when working on a milestone |
| `MD files/DECISIONS_RESOLVED.md` | The key decisions and all **resolved (author-confirmed) questions** Q1–Q61 that still hold (the Q-numbers used in this file). | when a decision is in question |
| `MD files/DECISIONS.md` | The open questions (none at the moment; the next free number is Q62). | when a requirement is unclear |
| `MD files/LICENSING.md` | The licensing rules for the free Qt licence (the former section 2.5). | when touching modules, packages, licences, release |
| `MD files/DATABASE.md` | Persistence and the database model: the SQL of every schema version, the keys of the settings (the former section 3.10). | when touching the data layer |
| `MD files/MENU_PRESETS.md` | The pre-configured menu items and their English names (from section 3.1). | when touching the menu seeder |
| `MD files/MILESTONES_ARCHIVE.md` | The detailed description and *Implementation Notes* of the finished milestones 0–35v2: the technical diary of the project. | rarely (history only) |
| `Docs/*.txt` | The author's original requirement documents (the sources merged into this specification). | rarely |
| `Docs/ACCEPTANCE.MD`, `Docs/RELEASE.MD` | The acceptance checklists and the release procedure. | when verifying / releasing |

Rules: this file describes **what the application does now**; what was decided is in `DECISIONS_RESOLVED.md`; what was done when is in the milestone files.
A finished milestone moves from `MILESTONES.md` to `MILESTONES_ARCHIVE.md` (only its table row stays). When a behaviour changes, the text here is
**replaced**, not annotated.

### 1.2 Technology

| Area            | Decision                                                                                  |
|-----------------|-------------------------------------------------------------------------------------------|
| Language        | C++17 (or newer) for logic and data, QML for UI                                           |
| Framework       | Qt 6.12.0 (installed in `C:\Qt\6.12.0`), Qt Quick + Qt Quick Controls 2, Qt SQL, Qt LinguistTools |
| Build system    | CMake (Qt-bundled CMake/Ninja from `C:\Qt\Tools`), `qt_add_executable` + `qt_add_qml_module` |
| Target OS       | Android only (for now)                                                                    |
| Persistence     | SQLite via Qt SQL (`QSQLITE` driver), file stored in `QStandardPaths::AppDataLocation`    |
| Languages       | Czech and English; the default follows the system language (see 2.1)                       |
| Licence of Qt   | Free **LGPLv3** licence only: no GPL-only / commercial-only Qt modules (see 2.5)          |

### 1.3 Development environment (already available)

- Qt 6.12.0 Android kits present: `android_x86_64`, `android_arm64_v8a` (also `android_x86`, `android_armv7`).
- Android SDK in `%LOCALAPPDATA%\Android\Sdk` (`C:\Users\proko\AppData\Local\Android\Sdk`): platform `android-37.0`,
  build-tools `36.0.0`/`37.0.0`, NDK `27.2.12479018` and `30.0.16248370`, emulator, platform-tools.
- JDK: `C:\Program Files\Android\Android Studio\jbr` (the JDK bundled with Android Studio, as configured in Qt Creator).
- Emulator image **`Medium_Phone_API_37.0`**, which runs **x86_64**.
- CMake 3.30 and Ninja from `C:\Qt\Tools`; MinGW 13.1 (`C:\Qt\Tools\mingw1310_64`) for desktop unit tests.

> **NDK:** the installed Qt 6.12.0 Android kits were built with NDK **r27c = `27.2.12479018`**, so that NDK is used.
> The other installed NDK (`30.0.16248370`) must not be selected by accident.

### 1.4 Target ABIs

| Purpose                              | ABI           | Qt kit                |
|--------------------------------------|---------------|-----------------------|
| Development / testing on the emulator | `x86_64`      | Android x86_64        |
| Real phones (release)                | `arm64-v8a`   | Android arm64-v8a     |

The CMake project must build correctly for **both** ABIs without any ABI-specific code. A release package (AAB/APK)
must contain `arm64-v8a`; the debug build for the emulator must contain `x86_64`. Optionally a single package can
contain both (Qt for Android supports multi-ABI via `QT_ANDROID_BUILD_ALL_ABIS` / `QT_ANDROID_ABIS`).

### 1.5 Build layout and build script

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
  the category names (Beer / Drinks / Wine / Food → Pivo / Nápoje / Víno / Jídlo).
- All user-visible strings in QML use `qsTr()`; in C++ use `tr()` / `QT_TR_NOOP`. No hard-coded UI text.
- Translations are kept in Qt `.ts` files (`src/translations/pivnicek_cs.ts`, `src/translations/pivnicek_en.ts`) managed
  with `qt_add_translations` and compiled into the application resources. The source strings in the code are
  English; the English `.ts` file therefore repeats the source text (so that no entry stays "unfinished").
  Run the `update_translations` CMake target after adding or changing UI text, then fill in both files.
- **The language follows the system by default**:
  **Czech if the system language is Czech, English otherwise.** The user can override it in the settings screen
  (3.5), and the choice is remembered. The default `QLocale` follows the chosen language, so numbers are formatted
  accordingly (Q1).
- A milestone is not "done" if it adds UI text that is missing from either `.ts` file.
- The application name is **"Pivníček 2.0"** in both languages. The `.ts` files must contain correct Czech
  diacritics (UTF-8 everywhere).
- Numbers are formatted according to the active locale (e.g. Czech decimal comma: `4,7 %`), and decimal input
  must accept both `,` and `.`.
- **Dates** are written `DD-MM-YYYY` in Czech and `YYYY-MM-DD` in English (date and time: `DD-MM-YYYY HH:mm`; **no seconds anywhere**, also not in the beer history, 3.17). This holds for what the application generates (the default name of a session, the beer history, the sober time estimate); what
  the user typed or what was stored earlier is not changed.

### 2.2 Copyright notice in every file

**Each file in the project must begin with a copyright notice stating that it was created by Prokop Bocek**
(C++ headers/sources, QML, CMake, Markdown, JSON/XML where comments are allowed, scripts, etc.).
Files that cannot contain comments are covered by the `COPYRIGHT` note at the repository root: binary files
(icons, images) and the `src/translations/*.ts` files (Qt's `lupdate` regenerates them and removes any comment).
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

These terms are used in the specification, in the user interface and (where practical) in the code.

| Term | Meaning |
|------|---------|
| **Menu configuration screen** | The screen where the items are configured. Opened from the main menu entry **Menu**. |
| **Main menu** | The dropdown menu in the top right corner of the application bar (hamburger icon). |
| **Check screen** | The main screen, where entries are added to / removed from the check. |
| **Configuration entity** | An entity that has exactly one instance in the system, generated by configuration or pre-configured: category, item, menu, guest. |
| **Item configuration dialog** | The dialog where an item is edited (a full-screen page, `ItemConfigurationDialog`). |
| **Category** | A pre-configured configuration entity; at this time one of `{beer, drink, wine, food}`. |
| **Item** | A configuration entity that belongs to one of the categories (name, price, volume, alcohol). |
| **Menu** | The list of all items: the content of the item repository (`ItemRepository`); it has no class of its own. |
| **Check** | A runtime entity representing a real check in a pub. There are two types: **standard check** (multiple entries, each with a counter) and **beer check** (a list of entries of the categories beer, wine and drink, one of them primary; advanced beer functionality, see 3.8). |
| **Entry** | A runtime entity: an instance of an item on a check (with a counter and a history of additions, 3.14). An entry refers to its item by id; whether it shows the current item or its stored values depends on whether the check is open or closed (below). |
| **Open check / closed check** | The check of a session that is not closed (*new session* or *active*) is **open**: its entries show the **current** name, price, category, volume and alcohol of their items, so editing an item in the menu changes the open check at once (3.1). The check of a **closed** session is **closed**: its entries show only the values they stored when the session was closed, so a later change or deletion of an item never changes it (3.9). |
| **Options** | The one entity with the settings and the few remembered values (theme, language, alcohol metering, notifications, the last location, the last beer item and the two seeding flags); stored in the `setting` table (3.5, `MD files/DATABASE.md`). |
| **Primary item / primary entry / primary counter / primary category** | The one entry of a beer check that is shown on the check screen with its "+" and "−" buttons; the glass animation, the beer history and the average consumption time are calculated toward it. There is exactly one primary entry per beer check; its item is the primary item, its counter the primary counter and the category of its item the primary category (3.8). |
| **Standard entries** | All the other entries of a beer check (they are not the primary entry). |
| **Guest** | A configuration entity representing the owner of a check; it belongs to a session. At least one guest exists implicitly in the system. A guest can have one or more checks of one or both types. |
| **Session** | A runtime entity representing a whole event in the pub, like one evening; it can consist of one or more guests. It has a **date**, an optional **location** and a **name**. At least one active session exists implicitly in the system (see below). |
| **Location** *(Czech: **Podnik**)* | A configuration entity: the name of a pub (or another place) (3.12). The location of a session is stored as text, so editing or deleting a location never changes an existing session. |
| **Addition record** *(beer record)* | A runtime entity: the date and time at which one unit was added to an entry (the creation of the entry with counter 1 and every "+"; 3.14). The beer history of a beer check is the list of the addition records of its primary entry. |
| **Alcohol concentration** *(Czech: hladina alkoholu)* | The estimated amount of alcohol in the blood of the guest, in **per mille (‰)** (3.15). |
| **Sober time estimate** *(Czech: odhad vystřízlivění)* | The time needed to get sober if the guest stops drinking right now (3.15). |
| **Average beer consumption time** *(Czech: průměrná doba vypití piva)* | The average time between two beer additions of a beer check, in minutes (3.14); its starting value is copied from the guest. |
| **Beer grace period** *(Czech: tolerance pro přidání piva)* | If *last beer record time + average beer consumption time + beer grace period* elapses, the guest is notified that a beer has probably been forgotten (3.16). |

**Session states.**

- **New session** – the initial state. It contains implicitly one guest with one empty check; the type of that
  check is *unknown*. The session stays in this state until the user starts it (by choosing the type of the check).
- **Active** – the session was started: it got the current date, a name (by default the current date in the
  format of 2.1, or `<Location> - <date>`, 3.12) and the proper check type (standard or beer).
- **Closed** – the session was closed (by pressing *New session*, which also creates a fresh session in the
  *new session* state). Closed sessions are kept and can be edited or deleted (3.9). Closing stores the current values of the item of every entry (the entry then shows only them) in the same transaction.

### 2.5 Licensing: the free (open-source) licence of Qt

The application is **freeware** and uses Qt under the free **GNU LGPL version 3**. The full rules (allowed and forbidden Qt modules,
dynamic linking, no QML tooling plugins in a release package, the contents of the About screen, third-party notices, trademarks, the
automated checks and the further requirements) are in **`MD files/LICENSING.md`** (numbering 2.5.1–2.5.3 kept). In short: only LGPL Qt
modules, Qt linked dynamically and unmodified, no Debug package is ever distributed, the only Android permission added is `POST_NOTIFICATIONS`.

> **Before every release (milestone 36) the licensing and the copyright must be re-checked:** `MD files/LICENSING.md`, the copyright header of
> every file (2.2), `COPYRIGHT`, `LICENSES/` and `THIRD_PARTY_NOTICES.txt`, the licence audit
> (`.\Build_scripts\build.ps1 -CheckLicenses`) and the Qt source addresses of the About screen.

## 3. Functional specification

Sections 3.1–3.6 describe the categories, items, menu, check screen, main menu, settings and About screen; 3.7–3.9 the guests,
sessions and the two types of check; 3.10 the persistence; 3.11–3.16 the session management, locations, the guest dialog and
the advanced beer functionality; 3.17–3.20 the settings, display and calculation details added later (they refine
3.3, 3.5 and 3.13–3.16; 3.20 the confirmation dialogs). The text always describes the **current** behaviour.

### 3.1 Categories and items

A **category** is a pre-configured configuration entity: `beer`, `drink`, `wine` or `food`; they are shown in this order in every toolbar and list
(the stored value of a category is separate from its display rank, so adding *wine* renumbered nothing). An **item** belongs to exactly one category:

| Field       | Beer / Drinks / Wine                          | Food            |
|-------------|-----------------------------------------------|-----------------|
| Category    | `beer` / `drink` / `wine` / `food` (required) | `food`          |
| Name        | text, required, non-empty              | text, required  |
| Price       | decimal ≥ 0, **may be empty**          | decimal ≥ 0, may be empty |
| Volume (ml) | integer > 0, **required**             | *not used*      |
| Alcohol (%) | decimal 0–100, **required** (enter 0 for a soft drink) | *not used* |

**Default item** offered by the item configuration dialog when a new item is created: **empty name**, **empty price**; the
volume and alcohol follow the chosen category: **Beer 500 ml and 5 %**, **Drinks 40 ml and 40 %**, **Wine 100 ml and 12 %**; nothing else is
pre-filled (3.18). When the user switches the category of a new item, the two values that still hold the defaults of the previous category
become the defaults of the new one (a value the user has changed is kept). Selecting the *Food* category hides
the volume and alcohol fields (and their values are not stored).

**Open checks follow the menu.** An entry on the check of a session that is not closed shows the current values of its item: editing the name, the price, the volume or the alcohol of an item in the menu configuration screen changes the entry on the check screen, the beer
check (the primary entry, the alcohol concentration and the sober time estimate, the total) and the check editing dialog at once; an edit of the volume or the alcohol changes the alcohol calculation of the open check retroactively (all its counted beers), an edit of the price its total.
The category of an existing item cannot change (3.2), so the glass and the marks never change under an open check; the average beer consumption time is copied from the guest when the beer check starts and stays per check (3.14). When the session is closed every entry stores the current values of its item and shows only them from then on (3.9).
**Deleting an item** that an open check uses is allowed: the entries made from it store its current values and lose the reference to the item, so the check keeps showing them; closed checks and entries whose item was deleted earlier keep their stored values.

**Pre-configured menu.** On the first start the menu is filled with 14 ordinary items (6 beers and drinks, 2 wines, 6 foods; price empty). They can be edited
and deleted, and they are created **only once**; the two wine items (*Red wine*, *White wine*) are also created once in a menu that an earlier version
pre-configured (the setting `wine_seeded`), and they do not come back when they are deleted (Q36). The list and the English names (Q3) are in `MD files/MENU_PRESETS.md`.

In every list of items (the menu configuration screen, the item picker, the beer
selection) the **large variant precedes the small variant** of the same name (3.11, Q20).

### 3.2 Menu configuration screen and item configuration dialog

- The **menu configuration screen** lists all items of the menu (sorted by category, then by name, with the
  category icon). Its title and its entry in the main menu are simply **"Menu"** – the same word in Czech and in
  English – with the standard edit (pencil) icon. The screen has the same horizontal category toolbar as the item configuration
  dialog, and the list shows only the items of the selected category (3.19).
- **Add** an item (the "+" button **below the list, always visible, not part of the scrolling area**, 3.18), **edit** an item (tap on it), **delete** an item (button
  in the item configuration dialog, with a confirmation). Validation messages are localized. **The category of an existing item cannot be changed**: the item
  configuration dialog offers the category toolbar only for a new item and shows the category of an existing one as a read-only icon with its name (Q46).
- A **"Go to check"** button (Czech: "Přejít na účet") at the bottom of the screen navigates to the check screen.
- **Back** (the arrow in the application bar and the Android back button) on the menu configuration screen returns
  to the check screen.
- **Back from the item configuration dialog goes to the screen it was opened from** (like every other screen, 3.17 point 2).
  (Saving or deleting an item returns to the menu configuration screen; Q6.)
- If the user opens the item picker (3.3) while the menu contains no item, the menu configuration screen opens with
  the item configuration dialog for a new item on top of it.

### 3.3 Check screen and the standard check

The check screen shows the current check. For a **standard check**:

- A vertical list of **entries**. Each entry, left to right: a **"−" button**, the **category icon**, the **item
  name** (and, as secondary text, volume and alcohol where applicable), the **counter**, a **"+" button**.
- Below the last entry there is always **one empty row with a big "+" button**. It opens a **dialog to choose from
  the items of the menu**; the chosen item is appended to the check as a **new entry with counter 1**. The dialog has the category toolbar of the
  menu configuration screen and shows only the items of the selected category (3.19).
  The same item can be on the check several times (each choice adds another, independent entry).
- **"−" decrements the counter** (1 → 0); **pressing "−" on an entry with counter 0 removes the entry** from the check at once (Q7).
- **Long-press** on an entry asks "Do you want to remove "<item>" from the check?" (OK / Cancel, 3.20) and removes it
  when confirmed.
- **Swiping up or down does not move the screen** – it does nothing: no scrolling bounce / overscroll
  when everything fits on the screen. (When there are more entries than fit, they are still reachable; Q4.)
- The bottom button is **"New session"** (3.7).
- The application bar shows the **name of the session** (3.7); **touching it opens a dialog to edit the name** (3.7).

### 3.4 Main menu

A dropdown menu opened by the hamburger icon in the top right corner of the application bar. Entries:

| Entry (English / Czech) | Icon | Opens |
|-------------------------|------|-------|
| **Menu** / Menu         | edit (pencil) | menu configuration screen (3.2) |
| **Settings** / Nastavení | gear | settings screen (3.5) |
| **About** / O aplikaci  | info | About screen (3.6) |
| **Guest** / Host        | person | guest dialog (3.13) |
| **Sessions** / Posezení | list / history | list of closed sessions (3.9) |
| **Locations** / Podniky | pin | list of locations (3.12); **below Sessions** |

*(The Czech word for "session": Q9.)* The accessible name of the hamburger button is
"Main menu" / "Hlavní nabídka".

### 3.5 Settings screen

Opened from the main menu. The settings are applied at once and remembered.

- **Theme:** *System default* (default: light or dark as the system) / *Light* / *Dark*.
- **Language:** *System default* / *Čeština* / *English*. The system default is **Czech when the system language is
  Czech and English otherwise**.
- **Alcohol metering** / *Měření alkoholu*: two radio buttons, **Continuous** / *Průběžné* (default) and
  **Immediate** / *Okamžité*: how the alcohol concentration counts the beers (3.15, 3.17).
- **Notifications** / *Oznámení*: a switch (default **on**); when it is off, the reminders of a missed beer
  (3.16) are not scheduled at all and the notification permission is not asked for (3.17).

Whatever is not set explicitly follows the system (also when the system changes while the application runs). (Q8)

### 3.6 About screen

Opened from the main menu. A scrollable screen with, in this order:

1. the application icon, **name, version** and **copyright** "© 2026 Prokop Bocek";
2. the **freeware terms** of the application (below);
3. a note about the data: everything is stored only on the phone, nothing is sent anywhere;
4. **"Built with Qt"**: Qt 6.12.0, used under the GNU LGPL version 3, with the addresses where Qt can be downloaded
   (2.5.1 rule 5);
5. the **full text of the GNU LGPL v3 and of the GNU GPL v3**, each in an expandable section;
6. the **third-party notices** (code inside Qt, the C++ runtime), in an expandable section.

The legal texts (items 2, 5, 6) are bundled in the application (resource files built from `LICENSES/`) and are
shown in their official English wording; the freeware terms are available in Czech and English. The headings and
buttons are localized as usual.

*The freeware terms (Q18).*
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

### 3.7 Guests, sessions and checks

**Scope: one guest, one active session, one check at a time.** The data model (3.10) allows
several guests / checks per session, but the user interface offers only one.

- There is always **one guest** (a configuration entity, implicit, edited in the guest dialog, 3.9) and always
  **one active session** (an implicit runtime entity).
- The session has a **state** (see 2.4): *new session* → *active* → *closed*.
- **In the new session state** the check screen shows the title "New session" and, in the middle, **two big icons**
  representing the two modes of operation: **Beer check** (a beer mug) and **Standard check** (a list / receipt).
  Nothing else can be done on the check screen until one of them is chosen. Choosing one **starts the session**:
  it gets the current date, the name (by default the current date in the format of 2.1) and the check type. For a beer
  check, the beer selection (3.8) follows at once.
- **While the session is active** the **name of the session is displayed on top** (in the application bar) and the
  check screen shows the check of the chosen type: the standard check (3.3) or the beer check (3.8). **Touching the name
  opens the *Session name* dialog** (`SessionNameDialog`, a text field with OK / Cancel; both check types): OK is available while the
  name is not empty after trimming, the name is trimmed and stored at once (`SessionController::renameSession`); the date and the
  location of the session are not touched. The *New session* state (title "New session") is not editable (Q11).
- The **"New session" button at the bottom of the screen replaces "Clear Check"**: it **closes the current session
  and creates a new session in the new session state**. (It asks for a confirmation, Q10; it is not shown
  in the new session state, where there is nothing to close.) The closed session, its check and
  its entries are kept (3.9); only a session without any entry is deleted instead (3.11).
- **Closed sessions** are listed in the Sessions screen (3.9), where they can be edited or deleted.

### 3.8 Beer check

A beer check is a **list of entries** (like the standard check) of which exactly one is the **primary entry** (2.4). The check screen shows the primary
entry with a counter that is shown as numbers; the tally area shows the hand-drawn tally marks of **all** entries (rule 3); the other entries are created, chosen as the primary entry and removed in the check editing dialog (3.14).

**Rules of the beer check** (enforced by `Database`, `CheckModel` and `SessionController`): only the categories **beer, wine and drink** are allowed (no food);
**one entry per item**, no duplicates (the standard check allows duplicates); the first entry is the primary entry; **removing the primary entry makes the first
entry of the check the new primary entry**; the last entry of a beer check cannot be removed.

1. **Choosing the primary item.** When a beer check is started, the user selects the primary item (a dialog with the **category toolbar Beer / Drinks / Wine**
   that shows the items of the selected category; `PrimaryItemModel`). **Default selection:** the primary item of the last beer check used by this guest (remembered in the setting `last_beer` when a beer check starts, because a session without a beer is deleted with its check, 3.11); if that is not
   available (never used, or the item was deleted), the **first item of the first non-empty** of the categories beer, drink, wine (menu order: by name); the dialog opens in its category.
   If the menu has none of them, the menu configuration screen opens with a new beer item. It becomes the primary entry
   of the check with counter 0 (an entry that refers to the item, 3.1).
2. **Counter and tally.** The screen shows the primary item (name, volume, alcohol), a big **counter**, and a **tally area**
   with one **mark** for every counted unit of **every entry** of the check (the primary entry and the standard entries), **ordered by the time of their addition over the whole
   check** (the n-th mark of an entry belongs to its n-th addition record, 3.14; a mark without a record, from data of an older version, comes first, and marks of the same
   time keep the order of the entries; Q47); an entry with counter 0 has no mark. The gesture, the "+" button and the long press on the counter (rules 4 and 5) work on the primary entry only.
3. **The marks.** There are **three sets of marks by the category of the entry**: a **bar** for beer (`resources/marks/mark1..5.svg`), a letter **V** for wine (`wine1..5.svg`) and a **little man**
   (*panáček*, Czech tally slang) for drinks (`drink1..5.svg`). Each set has **5 pre-drawn shapes** (vector drawings). They
   are **not perfectly straight**, to look hand-drawn (slightly curved, tilted, with varying thickness). Each new
   mark takes one of the five shapes of the set of its entry **picked at random**. A mark is **about 2 cm long on the screen** (its length in
   pixels is computed from the physical pixel density of the display, not hard-coded).
   *Implementation rule:* the "random" choice is a deterministic pseudo-random function of the entry and the mark's
   index within the entry (`BeerMarks::shape`), so that the picture is identical after a restart, a mark never changes when other entries change, and it can be tested.
   Two neighbouring marks of one entry never have the same shape. A bar is drawn on a 1:5 sheet, a V and a man on a 2:5 one; every mark has a cell of the same width.
4. **The gesture** (minimal and strict). The beer check screen accepts **only one clear gesture: a swipe of one finger
   from top to bottom**, which imitates drawing a bar with a pen on a paper check. Nothing is drawn while the finger
   moves. The gesture is accepted when the finger is lifted and all of these hold (Q12): the finger
   moved downwards by at least about 1.5 cm; the direction is within ±30° of vertical; it took at most 2 s; the touch
   started in the tally / counter area (not on a button, not on the row of the primary entry and not in the list of the standard entries, 3.14); **and exactly one finger was on the screen during the whole
   touch**. When the gesture is accepted:
   - a **short line (the "čárka") appears on the screen for a moment**, where the finger was swiped (from the start to the
     end of the swipe), and fades out in about 0.25 s;
   - **then** the beer counter increases by one and the **mark appears in the tally area** (the receipt). If the user
     touches the screen again before the line has faded, the beer is counted at once.
   **Everything else does nothing** (no line, no beer): the mouse wheel (scrolling up or down; only a finger on the touch screen is a gesture), a swipe in another direction (up, sideways, diagonal beyond 30°),
   too short or too slow, a touch that starts on the "+" button, a touch taken away by the system, and any touch in which a
   **second finger** appears (a pinch, a two-finger swipe, a resting palm): once more than one finger has been down, the
   touch is dead until **all** fingers are lifted. The screen does not scroll in this mode.
5. **Undo, overflow, accessibility** (Q12): a long press on the counter
   removes the last mark of the primary entry (with a confirmation); marks are laid out in rows and, when the area is full, **all marks become smaller together** (the whole
   sheet is rescaled, marks never overlap); a visible "+" button next to the counter is the alternative to the gesture (needed for
   TalkBack and for people who cannot swipe).
6. **Advanced beer functionality:** the top of the beer check screen is an entry area (3.14) that shows the beer history, the alcohol
   concentration and the sober time estimate (3.15); reminders of a missed beer are in 3.16.
7. **Total price.** When the beer of the check has a price, the **total of the whole check** is shown at the bottom right of the
   tally area, in a handwriting font, double underlined (3.17).

### 3.9 Guest dialog and closed sessions

**Guest dialog** (main menu → *Guest*): edits the guest (name, gender, age, weight, height and the values of the beer calculations). The fields,
defaults and ranges are in 3.13.

**Sessions screen** (main menu → *Sessions*): the list of **closed sessions**, newest first. A row shows the name,
the date, the location (if any) and a short summary (beer check: "12 × Pilsner Urquell Velký" for the primary entry, with "+ 2 more" when the check has standard entries; standard check: the
number of entries). Tapping a row opens the **session dialog**, where the user can **edit** the name, the date and
the location, or **delete** the session (with a confirmation; the check and its entries are deleted with it). The fields are *Name*, *Date* and *Location*; the date is a
read-only line edit with the date in the format of the language (2.1) and a touch on it opens the calendar. **Save and Delete are fixed at the bottom of the screen.** Below
the fields, visually set apart (a card), is the **summary of the check**, read-only (Q13), made of the values the entries stored when the session was closed (2.4; editing or deleting an item later never changes it): the list of its entries (`EntryDisplay`) with their counters (`× 3`; the entries with counter 0 are
not listed; both check types) and, when it is greater than 0, the **total** of the check (the sum of `price × count`; Q45). The list has a selection mode and a *Clear all* button (3.11).

### 3.10 Persistence

SQLite (`QSQLITE`) in `QStandardPaths::AppDataLocation`; every change is written immediately; the schema is versioned (`PRAGMA user_version`, currently
**9**): a new database gets the schema of version 7 (the first release, internal testing) and then the migrations to the current version; the databases of the
earlier versions (1–6) are not supported and are refused. Migrations are never edited, only added. The tables, the SQL of every version and the keys of the `setting` table are in
**`MD files/DATABASE.md`**.

### 3.11 Sessions: empty sessions, selection mode, item order

Source: `Docs/3.0_Pivnicek_phase_3.txt`, "Changes to current behavior". The numbers of the questions that
interpret it (`MD files/DECISIONS_RESOLVED.md`) are given in brackets.

1. **A session without any entry is not saved** when *New session* is pressed. "Without any entry" means: a standard
   check with no entry (row), or a beer check in which no beer was counted (the counters of all its entries are 0; Q19). Such a session is **deleted** (with its check) instead
   of being closed, and a fresh session in the *new session* state is created as usual. The confirmation of *New
   session* (Q10) is still asked. It does not count as the "last used location" (3.12) either.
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
   Rule (Q20): items are sorted by category (beer, drink, wine, food), then by the **name without a trailing size word**, then **large before
   small**, then by the rest of the name; the size words are *Velký / Velká / Large* (large) and *Malý / Malá / Small*
   (small), compared case-insensitively. Items that carry no size word are sorted by name. The default beer
   of 3.8 ("the first beer of the menu") follows this order.
5. **Haptic feedback when a beer is added by drawing a bar.** The feedback comes **at the moment the beer is accepted**
   (when the finger is lifted and the line appears, not after the 0.25 s fade) and is perceptible: a short click of
   the standard constant `CONFIRM` / `VIRTUAL_KEY` (Android 11+, else `KEYBOARD_TAP`). It is also
   given by the "+" button. Not testable with `adb`; judged on a real phone (milestone 36).

### 3.12 Locations

- **Terminology:** the place of a session is called **Location** (Czech: **Podnik**) in all texts: the session dialog, the
  Sessions list, accessibility texts. The database column `session.address` holds it (3.10).
- **Main menu entry "Locations" / "Podniky"** (pin icon), **below "Sessions"**.
- **Locations screen:** a list of the locations (sorted by name) with a **"+" button** below it, like the menu
  configuration screen (the button is always visible and is not part of the scrolling list, 3.18). The "+" opens a **dialog with a text field for the name** and the buttons **OK** and **Cancel**.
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
    `<Location> - <Date>`**, the date in the format of 2.1 (example in English: `U Fleků - 2026-11-17`);
  - **Skip** → no location; the name is the date only;
  - with **no location** configured the dialog is not shown;
  - the **Back** button / tapping outside cancels the start: the check screen stays in the *new session* state (Q21);
  - for a beer check the order is **type → location → beer selection** (3.8 rule 1).
- A location chosen at the start can be changed later in the session dialog of the closed session (a text field).

### 3.13 Guest dialog

The guest dialog (main menu → *Guest*) is **pre-filled**. The fields, defaults and ranges:

| Field | Default | Range | Notes |
|-------|---------|-------|-------|
| Name | "Guest" / "Host" | not empty | |
| Gender | male | male / female | **two radio buttons** |
| Age | 35 | 18 – 100 years | whole number |
| Weight | 75 kg | 40 – 400 kg | decimal comma and point |
| **Height** | 180 cm | 140 – 220 cm | whole number |
| **Beer grace period** | 10 minutes | 0 – 1000 minutes | whole number (3.16); 0 = one reminder only |
| **Average beer consumption time** | 30 minutes | 1 – 1000 minutes | whole number; the **default for new beer checks**: a beer check copies it when it is started and keeps its own value (3.14); a change here never changes an existing check |
| **Sobriety threshold** | 0.3 ‰ | 0 – 1 ‰ | decimal (comma and point); the sober time estimate counts toward it (3.15, 3.19) |

- **A value that does not pass the check when the dialog is confirmed is replaced by its default** (an empty or
  non-numeric field counts as not passing; there is no error text and no blocking). The dialog then stays open and shows the
  replaced values with the info line "Values out of range were reset to the defaults." so that the user sees what happened;
  pressing *Save* again leaves it (Q22).
- The age and the weight now matter: together with the gender and the height they are the inputs of the alcohol
  concentration (3.15).

### 3.14 Beer check: entry area, beer history, average consumption time, glass

**Entry area (the top of the beer check screen).** Two rows; the primary entry looks like an **entry of the standard check** (3.3) and has the **same size**, with these differences:

- **Row 1 (top):** three parts, from left to right:
  - on the **left the big glass** (a beer mug, a wine glass or a drink glass by the primary category), bigger than the icon of a normal entry, which is **animated** (below);
  - in the **middle the alcohol concentration** in ‰ with its sign, e.g. `0,45 ‰` (3.15);
  - on the **right the sober time estimate** (3.15).
- **Row 2 (the primary entry):** the **"−" button**, the name of the beer with its volume and alcohol as secondary text,
  the **counter** and the "+" button, exactly like the row of `EntryDisplay`; **without the category icon**. The "−" removes the last
  beer (and its beer record) after the same confirmation as the long press on the counter (Q12); at counter 0 it is
  disabled (the beer is chosen once; it is not removed like an entry). The tally area below is as in 3.8 and takes the rest of the screen.
- **Touching the row of the primary entry** (outside its buttons; it never counts a beer and never starts the gesture of 3.8) **unfolds the list of the standard entries directly under it**
  (`StandardEntryList`, below). There is no arrow button; the row does nothing while the check has no standard entry.
- In landscape the area is on the left (3.8).

**List of the standard entries** (`StandardEntryList`, `StandardEntryModel`). It lies **over the tally area, directly under the entry area**, has the width of the entry area and shows the **standard entries**
(all entries except the primary one, in the order of the check) as rows like the standard check (`EntryDisplay`) with their **"+" and "−" buttons**. A "+" records an addition for that entry (3.14 beer history of
the entry) and raises the total (3.17) and the alcohol concentration (a standard entry counts as fully consumed, 3.15); a "−" takes the last addition back and **stops at 0**: the list never removes an entry
(a long press does nothing and "−" is disabled at 0) and never changes the primary entry (both are done in the check editing dialog, below). The list is as high as its rows up to the bottom of the screen
above the folded beer history, and scrolls when the rows do not fit. **A touch anywhere outside the list folds it** (the beer history, the tally, the glass, the buttons of the primary
entry, the empty screen; the touch is still processed, so a button works); the row of the primary entry outside its buttons is the exception, it unfolds and folds the list itself (Q44). It is **not part of the area of the counting gesture** (3.8 rule 4): a swipe in it never counts a beer. **The list and the unfolded beer
history are not open together: the one opened last wins.** The list folds by itself when the check has no standard entry left or the session ends. The state (folded / unfolded) is not stored. The accessible
names are those of the rows of `EntryDisplay`; the row of the primary entry is "Show other entries" / "Hide other entries" while the check has standard entries.

**Check editing dialog** (`CheckEditDialog`, `CheckEditor`). **Touching the glass** opens a full-screen page (like the item configuration dialog; the touch counts no beer and never
starts the gesture of 3.8). It works on a **draft**: nothing changes until the user presses **OK**, which applies the draft at once (no question) and closes the page; OK without any change just closes the page.
*Cancel* and Back (the arrow, the Android button) discard the draft: when the draft has changes they first ask "Discard these changes?" with the list of the changes ("New average beer consumption time:
20 min", "Add: …", "Remove: …", "New primary entry: …"; the confirmation dialog of 3.20), and leave only when confirmed (Q43); without changes they leave at once. The dialog contains no explanatory texts, only:

- the **average consumption time** of the check (the field is labelled "Average consumption time"): the current calculated value in whole minutes (1 – 1000, comma and point accepted); an invalid value blocks OK with a message (the replace-by-default rule of 3.13 is not used here).
  A value that differs from the shown one is the **override** (below): it becomes the starting value *A₀* of the check and `guest_check.avg_edited_at` is the moment of the confirmation;
- the **list of entries** (rows like the standard check, without the "+" / "−" buttons, with the counters): the **primary entry is highlighted** (a highlighted row with an accent bar), a **touch on an entry makes it the primary entry**, a
  **long press removes it** after a confirmation; removing the primary entry selects the first entry of the draft, and **the last entry cannot be removed**;
- a big **"+" below the list** opens the item picker with the categories Beer, Drinks and Wine; an item that is in the draft already is not offered. The new entry has **counter 1** and its first addition record is made
  at the confirmation (an item removed in the draft can be added again as a new entry: counter 1, no history). The counters are counted on the check screen, not here.

After OK the old primary entry is a standard entry (fully consumed, 3.15; its records stay with it); the glass, the average, the beer history, the total, the alcohol concentration and the reminders (3.16) follow the new
primary entry. Everything is written in one transaction (`SessionController::applyCheckEdit`). The dialog also works for a beer check with counter 0.

**The glass.** The vessel is chosen by the **category of the primary entry**: a bellied beer mug (*beer*), a wine glass (*wine*) or a drink glass, a tapered shot glass (*drink*); a change of the primary entry switches the vessel at once
(`EntryGlass`; the vessels `BeerMug`, `WineGlass` and `ShotGlass` share the base `GlassVessel`). The content has **20 states**, `0` (empty) … `19` (full), the same for all three vessels:

- when an addition is made the glass is **full** (19); it **empties as time passes** according to the average beer
  consumption time *A* and the time *t* since the last addition record: `state = round(19 × (1 − min(t / A, 1)))`, so it is
  empty after *A*; with no addition record yet (or a check without records) it is **empty**;
- the state is a pure function (`fillState(elapsed, average)`, unit-tested) of the stored times, so it is right after a
  restart; the display is refreshed at the moment of the next change of the state (a timer of `A × 60 / 19` seconds at
  most), not every frame;
- the mug is drawn like the beer icon of the item configuration (a bellied "puclak" mug with a handle, ribs and a foam cap); the wine glass has a tulip bowl on a stem and a foot, with red wine in it; the drink
  glass is a tapered tumbler with a thick base and an amber drink; the wine and drink glasses have a neutral glass outline;
- the **sun** (`GlassSun`, shared by all three vessels) in the top right corner shows the state as the weather **while the counter of the primary entry is greater than 0** (at counter 0 the glass is drawn without the sun, the
  clouds, the rain and the lightning, `EntryGlass.weatherVisible`): smiling when full, a straight mouth at the half, a frown when nearly empty; the 8 rays stay in all directions
  and only get shorter; under 50 % one cloud appears on each side of the sun (at its height, far away) and both come closer from both sides as the content goes
  until they cover the sun (under 15 %), when the lightning appears; rain under 30 %. The curved shading of the vessel (a gradient and
  ribs that follow the bulge) is drawn at any fill, also when the glass is (half) empty; the foam cap of the mug melts away
  gradually as the beer goes: full with a full mug, shrinking (the cap and its bubbles) with the level, and gone at the half of the mug (3.18);
- the glasses are vector drawings (own copyright) in QML (`Shape`) with a liquid area whose height is the state; the contrast is sufficient in both themes; the accessible name tells the kind of the glass and the fill in
  percent ("Beer glass, 60 % full", "Wine glass, …", "Drink glass, …").

**Beer history** (a section at the **bottom** of the beer check screen):

- a list of the **addition records of the primary entry** (newest first, no seconds, the date format of 2.1), one per added beer (also from the "+"
  button); **only the last record is shown** while the section is folded; a row has the date aligned to the left and the time to the
  right and in bold; the date is bold too on a row whose date differs from that of the previous (older) record (3.17);
- **touch or a swipe up** unfolds it **up to the middle of the screen**, showing all records (with a scroll bar when
  they do not fit); **touch or a swipe down** folds it back. A swipe down inside the unfolded list scrolls the list when
  it is not at its top, and folds the section when it is (Q25); the section is **not** part of the area of the
  counting gesture (3.8 rule 4), so these swipes never count a beer;
- taking a beer back (the "−" button, the long press) deletes the last record of the primary entry;
- a check that has beers but no records (made before the beer history existed) shows an empty history, and the glass and 3.15 treat it as having no
  time information. Every entry of every check has such a history (standard entries too: a new entry and every "+" make a record, "−" deletes the last);
  entries that existed before have none.

**Average beer consumption time** (per beer check, in minutes; Q23, Q37). It is **calculated, not stored**: a pure function of the
starting value of the check and the addition records of the primary entry, so it is right after a restart and after taking a beer back.

- the **starting value** *A₀* is a property of the **beer check** (`guest_check.avg_beer_minutes`): it is **copied from the guest's configured value** (3.13, default 30,
  `guest.avg_beer_minutes`) when the beer check is started, and a later change of the guest dialog **never changes an existing check**, also not the running one;
- the average is calculated from the **last 3 beer records, i.e. the last 2 intervals** between them (*d₁* older, *d₂* newer,
  in minutes):
  - **no or one beer record** (no interval yet): `A = A₀`;
  - **two records** (one interval): `A = (A₀ + d₁) / 2`;
  - **three or more records** (two intervals): `A = (d₁ + d₂) / 2`;
  - the result is kept between 1 and 1000 minutes;
- **override:** the check keeps the time of its last override in `guest_check.avg_edited_at` (empty = never); when it is set, only the beer records added **after** it count
  (the "precedence"). A beer check starts without one. The guest dialog does not override (`guest.avg_edited_at` is no longer used); the override is made in the check editing dialog (above);
- the calculation is per beer check: the first beer of a new check starts from *A₀* again.

### 3.15 Alcohol concentration and sober time estimate

Both are shown in the first row of the entry area (3.14) and computed from the **formula of the author** (`Docs/3.0_Pivnicek_phase_3.txt`,
"Formula to calculate Alcohol concentration and Sober time estimate"), implemented as the C++ class `AlcoholCalculationService`:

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
the moment it is added; it is consumed evenly over the average beer consumption time *A* (3.14). Only the *newest* beer is counted by its
consumed fraction (`AlcoholCalculationService::consumedVolumeMl`). Every older beer counts in full: adding another beer means the guest has finished
the previous one (or at least has taken it into account), so its consumption is not stretched over *A* any more.

```
consumedFraction(beer)   = min(1, (now − addedAt) / A)
consumedVolumeMl         = (n − 1) × volumeMl  +  volumeMl × consumedFraction(newest beer)      // n records, oldest first
```

*(the record times are passed **sorted, oldest first**; with one record the sum is only the second term, with no record it
is 0)*

- **Inputs:** gender, age, weight and height of the guest (3.13); `volumeMl` = **`consumedVolumeMl`** (the formula above, each
  beer of the volume of the primary entry); `alcoholPercent` = alcohol of the primary entry (both of its item: the current one in an open check, 3.1);
  *A* is the current average of 3.14. The primary entry is only one of the entries of the check:
  - **standard entries** (2.4) are **fully consumed**: each adds `count × volumeMl` of its own item with its own alcohol percentage, at once
    (also under *Continuous* metering), and their addition records do **not** count toward the average consumption time;
  - the **grams of alcohol are summed over the entries** (`alcoholGrams` above is that sum) before the formula is applied once;
  - `hoursSinceStart` = the time since the **first addition record of any entry** of the check, in hours (an entry without records, as migrated
    data, adds its alcohol but sets no start).
  Without any addition record (or for a check without records) the concentration is 0 and the estimate shows "–".
  The sober time estimate answers "if I stop drinking right now", so the part of the newest beer that is not yet consumed is not
  counted; the estimate therefore moves later while the newest beer is being consumed and stays constant once it is
  consumed.
- **Alcohol metering** (setting, 3.5 / 3.17): *Continuous* (default) is the calculation above. **Immediate**
  counts every beer of the primary entry in full **the moment it is added**: `consumedVolumeMl = n × volumeMl` (the standard entries count in full anyway; the elimination
  from the first record, the formula and everything else stay). The glass (3.14) and the average consumption time are not affected. A change of
  the setting recalculates the displayed values at once.
- **Alcohol concentration:** shown in per mille with two decimals in the locale format and the sign **‰**: `0,45 ‰`
  (`NumberFormat`); recalculated at every beer, every time the check screen appears, and **once a minute** (**every
  second while the last beer is still being consumed**, so the value rises together with the glass of 3.14, even for an
  average of one minute; the state of the glass changes with it).
- **Sober time estimate:** *by default the date and time at which the guest gets sober* (`now + hoursToSober`, shown in
  the date format of 2.1 with the time, without the date part when it is today: `23:40`); **a touch changes it to the remaining time
  `HH:MM`** (**no seconds**, rounded up to the whole minute, refreshed once a minute); **another touch returns it** to the date
  and time. When the concentration is 0 it shows "Sober" / "Střízlivý" in both states. The choice of the view is not stored.
  The label above the value says which view it is: "Sober at" / "Střízlivý v" for the date and time,
  "Sober in" / "Střízlivý za" for the remaining time (3.17).
  The estimate counts toward the sobriety threshold of the guest (3.13, 3.19):
  `hoursToSober = max(0, (concentration − threshold) / β)`, so "Sober" / "Střízlivý" is shown as soon as the concentration
  is at or below the threshold. The displayed concentration is not affected.
- **Limits of the model** (Q24): the newest beer is consumed evenly over the average time (the older ones count in full), and the elimination is counted from
  the first beer, so a long break followed by new beers is still underestimated. The estimate is a rough calculation,
  **not a measurement and not a statement that driving is safe**; the About screen (3.6) says so.

### 3.16 Reminders of a missed beer

If **`last beer record time + average beer consumption time + beer grace period`** elapses (the values of 3.14 and 3.13), the
application **notifies the guest that a beer has probably been forgotten** ("Did you forget to add a beer?" /
"Nezapomněl(a) jsi přidat pivo?"):

- the **second** notification comes after **another beer grace period**, the **third** after one more; **after the third
  the reminders are paused until another beer is added** (a new beer starts the series again). With a grace period of
  **0** (allowed, 3.13) only one notification is produced, because there is no further grace period to wait for;
- the reminders exist only in an **active beer check with at least one beer record**; closing the session or removing the
  last beer cancels them; the average (3.14) is that of the check and the grace period that of the guest (3.13) at the time;
- **The notification is delivered even when the application is minimized or the screen is off, and tapping it brings the user
  to the application (Q26)**, but only while the application is running, i.e. it is in the
  foreground or minimized (in the list of recent apps). When the user dismisses it from the recent apps, the pending alarms
  and notifications are cancelled and none are scheduled until the application is started again (Q28); the whole feature can be
  switched off in the settings (3.5 / 3.17). The notifications are **scheduled in Android, not kept by a timer of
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

### 3.17 Alcohol metering, notifications, beer check display and total price

Source: `Docs/3.2_pivnicek_phase_3_followup.txt` (decisions Q28–Q32, `MD files/DECISIONS_RESOLVED.md`).

1. **Alcohol metering.** `AppSettings::alcoholMetering` (`"continuous"` / `"immediate"`, the setting key `alcoholMetering`,
   default `continuous`) is passed to `AlcoholCalculationService::estimate()` and shown in the **settings screen** (3.5) as a section
   **"Alcohol metering" / "Měření alkoholu"** with two radio buttons **"Continuous" / "Průběžné"** (default) and
   **"Immediate" / "Okamžité"**. *Continuous* is the calculation of 3.15; in *Immediate* every beer counts in full at the moment it is
   added: `volume = n × beerVolumeMl` (Q30). The change takes effect at once (the displayed concentration and sober time are recalculated).
2. **Back button.** The Android Back button **does not fold the application**: on the check screen (the bottom of the navigation stack)
   it does nothing; on every other screen and dialog it goes back / closes (Q29). The application is left only by the Home button or
   the system gesture.
3. **Notifications switch.** The settings screen (3.5) has a switch **"Notifications" / "Oznámení"** (default on, key `notifications`).
   Off = the feature of 3.16 is off: nothing is scheduled, pending alarms and notifications are cancelled, the permission is not asked for.
   Turning it on schedules the series of an active beer check again.
4. **Reminders only while the application is running** (Q28). The reminders of 3.16 work while the application is running
   (in the foreground or minimized, i.e. in the list of recent apps). When the user **dismisses the application** (swipes it away
   from the recent apps), the alarms and the notifications that are still on the screen are **cancelled** and nothing is scheduled
   again until the application is started again; the Android `AlarmManager` is used so that the notification arrives with the screen off.
5. **Sun animation.** The clouds appear under 50 %, **on the left and on the right of the sun** (one on each side, at the height of the sun, far away)
   and **come closer to it from both sides** as the beer runs out, until they cover it (under 15 %). The smile, the rays, the lightning,
   the rain and the thresholds are as in 3.14.
6. **Sober time estimate.** No seconds: the remaining time is `HH:MM` (rounded up to whole minutes, refreshed once a minute). The label above the
   value says which view is shown: **"Sober at" / "Střízlivý v"** for the date and time, **"Sober in" / "Střízlivý za"** for the remaining time (Q31).
   When the guest is sober the value shows "Sober" / "Střízlivý" and the label is not shown.
7. **Beer history.** No seconds (`HH:mm`). A row is laid out as the **date on the left** (normal weight) and the **time on the right in bold**.
   **The date is bold too on a row whose date differs from the date of the previous (older) row** (the first record of a new day, when the
   session goes past midnight; the first record of the session is not bold in its date) (Q31). The dates follow the language (2.1).
8. **Standard check.** A newly added entry starts with **counter 1** (3.3); "−" at 1 gives 0, "−" at 0 removes the entry.
9. **Total price of the beer check** (Q32). The **total of the check** is the **sum over all entries** (the primary entry and the standard entries) of
   `price × count`, an entry without a price (or with a price of 0 or less) counting 0. When the sum is greater than 0 it is shown **at the bottom right
   of the tally area**:
   - in a **handwriting font** (a font under the SIL Open Font License bundled as a resource, loaded by a QML `FontLoader`; licence
     notice in `LICENSES/`, `THIRD_PARTY_NOTICES.txt` and the About screen, 2.5.1 rule 7), in the same pen colour as the marks;
   - **double underlined**: two lines drawn by hand like the marks (slightly curved and tilted, not perfectly straight; a QML `Shape`);
   - the number is formatted with the locale (`NumberFormat`, a decimal comma in Czech); there is no currency symbol (the price of an item has none);
   - it is **recalculated at every beer, every beer taken back and every change of the entries** and hidden when the sum is not greater than 0; it never overlaps the marks: the marks are
     laid out above it (the sheet is rescaled as in 3.8 rule 5);
   - the accessible name is "Total: N" / "Celkem: N". The standard check has no total (`DECISIONS_RESOLVED.md`, key decision 4).

### 3.18 UI details of the glass, the "+" buttons and the new item

Source: `Docs/3.3_pivnicek_phase_3_UI_tweaks.txt`.

1. **Foam of the glass.** The foam melts gradually with the level: `foam = clamp((level − 0.5) × 2, 0, 1)`
   (1 with a full mug, 0 at the half of it and below). The cap of the foam is `6 × foam` units high and its bubbles are scaled by `foam`, so at the
   half of the beer there is no foam any more (3.14).
2. **The "+" button is always visible.** On the **menu configuration screen** (3.2) and on the **locations screen** (3.12) the round "+" button is in a
   **fixed strip under the list**, above the *Go to check* / *Clear all* button. The list takes the rest of the screen. On the locations screen the strip is
   hidden in the selection mode; without the *Clear all* bar under it (an empty list) the strip keeps the bottom safe area. The hint of an empty list is the
   footer of the list.
3. **New item without a pre-filled name.** The item configuration dialog (3.1, 3.2) opens a new item with an **empty name** and no price.
   **Volume and alcohol are pre-filled by the category**: Beer **500 ml / 5 %**, Drinks **40 ml / 40 %**, Wine **100 ml / 12 %**, Food none (the fields are hidden). Nothing
   else is pre-filled. Switching the category of a new item changes the two values only when they still hold the defaults of the previous category
   (`MenuItemModel::itemDefaults(category)`, `Item::forNewItem()`). The values of an edited item are never touched.

### 3.19 Sobriety threshold and the category toolbar

Source: `Docs/3.4_pivnicek_phase_3_sobirety_threshold.txt`. The decisions that interpret it are Q33–Q35 (`MD files/DECISIONS_RESOLVED.md`).

1. **Sobriety threshold** *(Czech: práh střízlivosti)*. A field of the guest dialog (3.13): the alcohol concentration
   in **per mille** that counts as sober, default **0.3**, minimum **0**, maximum **1**, a decimal (comma and point are
   accepted; the replace-by-default rule of 3.13 applies). It is stored per guest (`guest.sobriety_threshold`, 3.10). The **sober time estimate** (3.15) is calculated **toward this value**: the time until the concentration falls to
   the threshold, `hoursToSober = max(0, (concentration − threshold) / β)`; at or below the threshold the guest counts as
   sober ("Sober" / "Střízlivý"). The **alcohol concentration display** shows the real value, not reduced by the
   threshold (Q33).
2. **Category toolbar of the menu configuration screen.** The menu configuration screen (3.2) has the **same horizontal
   toolbar with the 4 categories as the item configuration dialog** (one shared component, `CategoryBar`); the list shows
   **only the items of the selected category** (in the order of 3.11 point 4). The screen opens with *Beer* selected;
   the "+" button adds a new item **of the selected category** (the item configuration dialog opens with it pre-selected,
   so the volume and alcohol defaults of 3.1 follow it; Q34). The empty-list hint names the category.
3. **The same mechanism in the "add item" dialog of the standard check** (the item picker, 3.3): the toolbar above the
   list filters the choice. The selected category is kept while the application runs and is not stored (Q35).
4. **The beer check** offers beer, drinks and wine in its selection of the primary item (3.8): the same toolbar with these three categories only (no food).

### 3.20 Confirmation dialogs

Source: `Docs/4.0_pivnicek_phase_4_drinks.txt` (Q42, `MD files/DECISIONS_RESOLVED.md`). Every question the application asks before something is removed or closed
(an entry or the last beer taken back, an item, a session, selected sessions or locations, *Clear all* of both lists, *New session*, the changes of the check editing dialog thrown away) is one shared component,
`ConfirmDialog`:

- the buttons are always **OK / Cancel** (Czech **OK / Zrušit**); the title and the message say what happens ("Delete all sessions", "Close session",
  "Delete 3 locations?"), so there are no action-specific button texts;
- the text (title, message and buttons) is **two steps larger** than the default font: a step is `Style.fontStep` (2 px) and the number of steps is
  `Style.confirmFontSteps` (2), applied to the base font size `Style.baseFontSize` (the application font, 14 px by default). The size is defined once, in `Style`
  and `ConfirmDialog`, not per dialog.
- The input dialogs (location name, location choice, beer selection, item picker, date picker) are not confirmations and keep their own buttons.

## 4. Architecture

```
Pivnicek_2/
├─ CMakeLists.txt
├─ SPEC.MD, CLAUDE.MD, COPYRIGHT
├─ MD files/                 # MILESTONES.md, MILESTONES_ARCHIVE.md, DECISIONS.md, DECISIONS_RESOLVED.md, LICENSING.md, DATABASE.md, MENU_PRESETS.md (see 1.1)
├─ Docs/                     # the author's requirement documents (*.txt), ACCEPTANCE.MD, RELEASE.MD
├─ Build_scripts/            # build and emulator scripts (see 1.5)
│  ├─ build.ps1 / build-x86_64.ps1 / build-arm64.ps1
│  ├─ install-x86_64.ps1 / run-x86_64.ps1
│  └─ build-and-sign-arm64.ps1
├─ LICENSES/                 # FREEWARE.txt, LGPL-3.0.txt, GPL-3.0.txt, OFL-1.1.txt, THIRD_PARTY_NOTICES.txt (bundled into the application)
├─ tools/                    # check-apk-libraries.ps1, generate-notices.ps1, qt-module-allowlist.txt
├─ tmp/ , bin/               # build trees / results, not in git
├─ android/                  # AndroidManifest.xml (splash theme, permissions), res/ (icon, splash)
│                            # src/ (Java: the BroadcastReceiver of the reminders and a service that cancels them when the task is dismissed)
├─ src/
│  ├─ main.cpp
│  ├─ localization.{h,cpp}   # language: from the system or from the setting; switches it at run time
│  ├─ numberformat.{h,cpp}   # locale-aware numbers and "500 ml · 4,7 %" (QML singleton NumberFormat)
│  ├─ haptics.{h,cpp}        # haptic feedback (QML singleton Haptics, Android only)
│  ├─ database.{h,cpp}       # the connection, the schema and the migrations (version 9), the transactions and the generic execution of prepared statements; no entity-specific method
│  ├─ databasemapping.{h,cpp}# the mapping entity <-> table: column lists, statements, readX / bindX (the only place with the column names)
│  ├─ menuseeder.{h,cpp}     # the pre-configured menu, created once (through the item repository)
│  ├─ appsettings.{h,cpp}    # QML facade of the Options entity: theme, language, alcohol metering and notifications settings
│  ├─ aboutinfo.{h,cpp}      # versions, Qt addresses and bundled legal texts of the About screen (QML singleton AboutInfo)
│  ├─ guesteditor.{h,cpp}    # reads, validates and saves the guest for the guest dialog
│  ├─ sessioncontroller.{h,cpp}  # the facade of QML for the current session and its check (life cycle, beer data, total, reminders); calls the repositories and the services
│  ├─ swiperecogniser.{h,cpp}# recogniser of the swipe down (pure logic, unit-tested)
│  ├─ beermarks.{h,cpp}      # the three sets of marks, which of the 5 shapes a mark has (deterministic, per entry), size of a mark
│  ├─ beerfill.{h,cpp}       # the state 0..19 of the glass from the elapsed time (pure logic)
│  ├─ notifier.{h,cpp}       # scheduling of the alarms through JNI and the notification permission (QML singleton Notifier)
│  ├─ Entities/              # the entity classes: plain, copyable value classes without SQL, QML or QVariant; they refer to each other by id only
│  │  ├─ options.h           # Options: the settings and the remembered ids (one instance, id 1)
│  │  ├─ category.{h,cpp}    # Category (id = the stored value, display rank), the plain enum ItemCategory::Value
│  │  ├─ item.{h,cpp}        # ItemValues (the five values of an item, validation), Item (id + values), the size-word sort helper
│  │  ├─ guest.{h,cpp}       # Guest
│  │  ├─ session.{h,cpp}     # Session and its state machine
│  │  ├─ check.{h,cpp}       # Check (type, primary entry id, average beer consumption time), CheckType
│  │  ├─ entry.{h,cpp}       # Entry: item id, counter, position, addition times, the item values it shows
│  │  └─ location.h          # Location
│  ├─ Repositories/          # the entities in memory and their storage (the only code that writes entities to the database)
│  │  ├─ irepository.h       # IRepository<T>: map id -> shared_ptr<const T>; get / add / update(copy) / remove write to the storage first
│  │  ├─ repositorynotifier.{h,cpp}  # RepositoryNotifier: the signals added / changed / removed / reset that the models connect to
│  │  ├─ repositories.{h,cpp}  # Repositories: the holder of all repositories, the global instance (instance / setInstance / ScopedInstance), eager loading, transaction() (RAII, no nesting)
│  │  ├─ databasewritescope.h  # DatabaseWriteScope: a transaction of one repository operation unless one is active
│  │  ├─ itemrepository, categoryrepository, optionsrepository, guestrepository, locationrepository   # the configuration entities (the category repository is filled in code)
│  │  └─ sessionrepository, checkrepository, entryrepository    # the runtime entities; the entry repository keeps the entries in step with their items (open checks, 3.1) and freezes them at closing
│  ├─ Models/                # every QAbstractListModel and its bases, the draft of the check editing dialog
│  │  ├─ itemcategoryqml.h      # ItemCategory for QML (Q_NAMESPACE, the values of Category)
│  │  ├─ variantconversion.{h,cpp}  # QVariant <-> optional numbers, item values as a QVariantMap (kept out of the entities)
│  │  ├─ menuitemmodel.{h,cpp}  # items of the menu
│  │  ├─ menucategorymodel.{h,cpp}  # the items of one category: the filter of the category toolbar (3.19)
│  │  ├─ checkmodel.{h,cpp}     # entries of the current check (the common roles of an entry: entryId, category, name, volumeMl, alcohol, count, primary)
│  │  ├─ checkeditor.{h,cpp}    # the draft of the check editing dialog (3.14): entries, primary entry, average; apply
│  │  ├─ standardentrymodel.{h,cpp}  # the entries of the check except the primary one, with "+" / "-" that never remove (3.14)
│  │  ├─ sessionmodel.{h,cpp}   # closed sessions
│  │  ├─ locationmodel.{h,cpp}  # locations, last used location
│  │  ├─ selectablelistmodel.{h,cpp}  # base of the list models that have the selection mode (3.11)
│  │  ├─ primaryitemmodel.{h,cpp}  # the items a beer check offers as its primary item (beer, drink, wine; filter of MenuItemModel), the default one
│  │  └─ beerhistorymodel.{h,cpp}   # the addition records of the primary entry of the current check (3.14)
│  ├─ Services/              # the stateless logic: everything is passed in, no members and no global access (unit-tested)
│  │  ├─ beerrecord.{h,cpp}     # BeerRecords: the calculation of the average beer consumption time (3.14)
│  │  ├─ alcoholcalculationservice.{h,cpp}  # the formula of 3.15
│  │  ├─ checkcalculationservice.{h,cpp}    # the total of a check (3.17 rule 9)
│  │  ├─ beercheckrulesservice.{h,cpp}      # the rules of the beer check (3.8) and the writes of the entries of a check that keep them
│  │  └─ reminderschedule.{h,cpp}   # due times of the missed-beer reminders
│  ├─ qml/
│  │  ├─ Main.qml               # window, application bar, main menu, navigation
│  │  ├─ CheckScreen.qml        # new session view / standard check / beer check
│  │  ├─ EntryDisplay.qml       # the one component that shows entries (row delegate inside): the standard check, the list under the primary entry, the check editing dialog, the session summary
│  │  ├─ MenuConfigurationScreen.qml
│  │  ├─ ItemConfigurationDialog.qml
│  │  ├─ ItemPickerDialog.qml, ItemSummary.qml, ConfirmDialog.qml, DialogButton.qml, AddButton.qml
│  │  ├─ CategoryBar.qml        # the shared toolbar with the 4 categories (3.19)
│  │  ├─ Icons.qml, Style.qml
│  │  ├─ SettingsScreen.qml, AboutScreen.qml
│  │  ├─ NewSessionView.qml     # two big icons: beer check / standard check
│  │  ├─ GuestDialog.qml
│  │  ├─ SessionsScreen.qml, SessionDialog.qml, SessionNameDialog.qml    # SessionNameDialog: the name of the active session (3.7)
│  │  ├─ BeerSelectionDialog.qml, BeerCheckView.qml, TallyMarks.qml    # BeerSelectionDialog: the primary item, with the category toolbar
│  │  ├─ SelectionBar.qml, SelectableRow.qml, SelectionPage.qml    # shared selection mode (checkboxes, cancel / select all / trash bin)
│  │  ├─ CheckTypeButton.qml, DatePickerDialog.qml
│  │  ├─ LocationsScreen.qml, LocationDialog.qml, LocationChoiceDialog.qml
│  │  ├─ BeerEntryArea.qml, EntryGlass.qml      # the entry area of the beer check and its animated glass (the vessel by the primary category)
│  │  ├─ GlassVessel.qml, BeerMug.qml, WineGlass.qml, ShotGlass.qml, GlassSun.qml    # the vessels of the glass and the shared sun / weather
│  │  ├─ BeerHistory.qml                        # the folding list of the beer records
│  │  ├─ StandardEntryList.qml                  # the list of the standard entries that unfolds under the primary entry (3.14)
│  │  ├─ CheckEditDialog.qml                    # the check editing dialog, opened by a touch on the glass (3.14)
│  │  ├─ BeerTotal.qml                          # the total price of the beer check: handwriting font, double underline
│  │  └─ LoadingScreen.qml                      # the loading animation at start (beer level 20 % → 70 % → 100 %)
│  └─ translations/          # pivnicek_cs.ts, pivnicek_en.ts
├─ resources/icons/          # SVG icons
├─ resources/marks/          # mark1..5.svg (bars), wine1..5.svg (V), drink1..5.svg (little men): the hand-drawn tally marks
├─ resources/fonts/          # the handwriting font of the beer check total (SIL OFL; its licence is in LICENSES/)
└─ tests/                    # Qt Test (desktop toolset only), one tst_<area> per area: item, entities, numberformat, database,
                             # menuitemmodel, checkmodel, standardentrymodel, menuseeder, settings, aboutinfo, session, guest,
                             # sessionmodel, location, swiperecogniser, beermarks, beerrecord, beerfill, alcohol, checkcalculation,
                             # beercheckrules, reminders, checkeditor, repositories, configrepositories, runtimerepositories,
                             # translations, licensing
```

**Data flow.** QML talks only to the models and the controllers (`SessionController`, `GuestEditor`, `AppSettings`). They read the entities through `Repositories::instance()` (loaded from the database at the start) and change one by taking a copy, changing
it and calling `update`; the repository writes to the database through `DatabaseMapping` first and changes its content (and notifies the models through its `RepositoryNotifier`) only when the write succeeded. An operation that writes several repositories uses
`Repositories::transaction()`. The business rules and calculations are in `Services/` (the rules of the beer check, the alcohol concentration, the total, the average consumption time, the reminders); no model, repository or QML contains a formula or a rule of the beer check.

**`EntryDisplay`** (`src/qml/EntryDisplay.qml`) is the one component that shows entries (Q60): the standard check, the folding list under the primary entry of the beer check, the list of the check editing dialog and the summary of the session dialog. The model is any model with the
common roles of an entry (`entryId`, `category`, `name`, `volumeMl`, `alcohol`, `count`, `primary`: `CheckModel`, `StandardEntryModel`, `CheckEditor`, the summary of `SessionModel`). It is a column of rows with the height of its content, **without a scrollbar and without scrolling**: the
parent `Flickable` scrolls it (no bounce, moves only when the entries do not fit, scrolls to a newly added entry; 3.3, Q61). It reports touches as signals (`entryClicked`, `entryLongPressed`, `incrementRequested`, `decrementRequested`, `addRequested`). Its behaviour is set by independent
`bool` options, not by a mode (Q59); the screens combine them:

| Option | Standard check | List under the primary entry | Check editing dialog | Closed check (session summary) |
|--------|----------------|------------------------------|----------------------|--------------------------------|
| `readOnly` (no "+" / "−") | no | no | yes | yes |
| `removable` ("−" at 0 and the long press remove the entry) | yes | no | yes | – |
| `noFood` / `uniqueItems` (what the item picker offers) | no / no | – | yes / yes | – |
| `highlightPrimary` / `selectablePrimary` | no / no | no / no | yes / yes | no / no |
| `showCategoryIcon` | yes | yes | yes | yes |
| `showAddButton` (the empty row with the big "+") | yes | no | yes | no |
| `hideEmptyEntries` (counter 0 not listed) | no | no | no | yes |
| `showTotal` | no (3.17) | no | no | yes (3.9) |

The rules behind `noFood` and `uniqueItems` are enforced by `BeerCheckRulesService`, not by the component. The primary entry row with the glass (`BeerEntryArea`) and the tally are not entry lists and stay as they are.

## 5. Out of scope (for now)

- iOS and a desktop version of the app (a desktop toolset is used only for unit tests), cloud sync, statistics,
  export, **several guests / several checks at a time** (the data model allows it, the user interface does not),
  totals of prices (except the total price of a beer check, 3.17).

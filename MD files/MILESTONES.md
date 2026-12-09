<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Milestones

The overview of all milestones and the description of what is still open. The finished milestones are described in
`MD files/MILESTONES_ARCHIVE.md` (history, not read in everyday work); the current behaviour of the application is in `SPEC.MD`.

Every milestone ends in a working, committed state and follows these rules:

- new files carry the copyright notice (SPEC 2.2); new UI text exists in Czech and English (SPEC 2.1, guarded by `tst_translations`);
- unit tests for the logic and a check on the emulator; both ABIs build; all tests of earlier milestones keep passing;
- the licence rules of SPEC 2.5 hold;
- schema changes are new migrations, never edits of old ones (SPEC 3.10), each tested with a fixture database of the previous version (the schema of version 7, the first release, is the baseline of a new database; older versions are not supported).

When a milestone is finished: mark it `[x] done` below, move its description with its *Implementation Notes* to
`MILESTONES_ARCHIVE.md` and keep only the table row here. (Exception: the sub-milestones 35q1–35v1 only mark their row; see the rules of 35o–35v.)

## Overview

| # | Milestone | Status |
|---|-----------|--------|
| 0 | Environment and "Hello Pivníček" | [x] done |
| 1 | Project skeleton, localization and conventions | [x] done |
| 2 | Data layer (SQLite) and models | [x] done |
| 3 | Main screen (check) UI | [x] done |
| 4 | Menu configuration screen | [x] done |
| 5 | Adding items to the check | [x] done |
| 6 | Removing items and clearing the check | [x] done |
| 7 | Localization completion and review | [x] done |
| 8 | Polish | [x] done |
| 9 | Licence compliance groundwork | [x] done |
| 10 | Terminology and the changed behaviour of the check screen | [x] done |
| 11 | Pre-configured menu | [x] done |
| 12 | Main menu and settings screen | [x] done |
| 13 | About screen | [x] done |
| 14 | Data model: guests, sessions, checks | [x] done |
| 15 | Session life cycle on the check screen | [x] done |
| 16 | Guest dialog | [x] done |
| 17 | Sessions screen (closed sessions) | [x] done |
| 18 | Beer check | [x] done |
| 19 | Phase 2 polish and verification | [x] done |
| 20 | *(moved: it is the optional release milestone, 36)* | – |
| 21 | Empty sessions, item order, haptic feedback of the drawn beer | [x] done |
| 22 | Selection mode and *Clear all* in the Sessions screen | [x] done |
| 23 | Locations | [x] done |
| 24 | Choosing the location when a session starts | [x] done |
| 25 | Guest dialog: pre-filled, new fields, new ranges | [x] done |
| 26 | Beer records, beer history, average beer consumption time | [x] done |
| 27 | Beer check entry area and the animated glass | [x] done |
| 28 | Alcohol concentration and sober time estimate | [x] done |
| 29 | Reminders of a missed beer | [x] done |
| 29a | Polish from the author's test | [x] done |
| 30 | Phase 3 polish and verification | [x] done |
| 31 | Alcohol metering | [x] done |
| 32 | Back button, notifications switch, reminders only while the application runs | [x] done |
| 33 | Beer check display: clouds of the sun, sober time estimate, beer history | [x] done |
| 34 | Standard check entry starts at 1; total price of the beer check | [x] done |
| 35 | Phase 3 follow-up polish and verification | [x] done |
| 35a | Phase 3 UI tweaks | [x] done |
| 35b | Sobriety threshold and category toolbar | [x] done |
| 35c | Confirmation dialogs: OK / Cancel, larger font | [x] done |
| 35d | Editable session name on the check screen; no sun at counter 0 | [x] done |
| 35e | Wine category | [x] done |
| 35f | Average beer consumption time as a property of the beer check | [x] done |
| 35g | Entries with a history of additions; the beer check as a list of entries; primary entry | [x] done |
| 35h | Alcohol calculation and total price from all entries | [x] done |
| 35i | Check editing dialog | [x] done |
| 35j | Glass animations by the primary category (drink glass, wine glass) | [x] done |
| 35k | Tally marks of wine and drinks; the tally of all entries | [x] done |
| 35l | Unfoldable list of entries under the primary entry | [x] done |
| 35m | Phase 4 UI reduction | [x] done |
| 35n | Phase 4 polish and verification | [x] done |
| 35o | Phase 4.2 refactoring: folder structure | [x] done |
| 35p | Phase 4.2 refactoring: entity classes | [x] done |
| 35q1 | Phase 4.2 refactoring: core `IRepository<T>` and `Repositories` | [x] done |
| 35q2 | Phase 4.2 refactoring: configuration repositories | [x] done |
| 35q3 | Phase 4.2 refactoring: wire configuration models, clean `Database` | [x] done |
| 35r1 | Phase 4.2 refactoring: runtime repositories | [x] done |
| 35r2 | Phase 4.2 refactoring: wire runtime models | [x] done |
| 35s1 | Phase 4.2 refactoring: pure calculation services | [x] done |
| 35s2 | Phase 4.2 refactoring: `BeerCheckRulesService` and cleanup | [x] done |
| 35t | Open checks reflect the configuration | [x] done |
| 35u1 | EntryDisplay: unified model roles and the component | [x] done |
| 35u2 | EntryDisplay: main screens | [x] done |
| 35u3 | EntryDisplay: dialogs and removal of the old QML | [x] done |
| 35v1 | Phase 4.2 polish: code, tests and emulator verification | [x] done |
| 35v2 | Phase 4.2 polish: final documentation sync | [ ] open |

The release (milestone 36) is **optional**: for now the application is only released for internal testing. It is described in the section
*Optional milestones* below.

## Open milestones

### Phase 4: drinks, wine and the multi-entry beer check (milestones 35c–35n, all done) and the refactoring (35o–35v2)

Sources: `Docs/4.0_pivnicek_phase_4_drinks.txt` (35c–35l), `Docs/4.1_pivnicek_phase_4_UI_reduction.txt` (35m) and `Docs/4.2_pivnicek_phase_4_refactoring.txt` (35o–35v, described in the
section *Phase 4.2: refactoring* below). The questions that interpret the first one, **Q36–Q42** in
`MD files/DECISIONS_RESOLVED.md`, were **confirmed by the author**; the milestones below implement them as written (a later change of a decision changes the milestone).
The interpretations made in 35m (**Q43–Q47**) and those of the refactoring document (**Q48–Q61**) were **confirmed by the author** and are in `MD files/DECISIONS_RESOLVED.md`. The milestones are numbered 35c–35v so that the (optional) release
stays milestone 36. Implement them **in this order** (each one builds on the previous; one milestone per session). Until a milestone is
done, `SPEC.MD` keeps describing the old behaviour; the milestone that finishes a behaviour replaces the text of `SPEC.MD` (and
`DATABASE.md`, `MENU_PRESETS.md`, the architecture tree of section 4). **Exception:** the sub-milestones 35q1–35u3 of Phase 4.2 do not touch the documentation; 35v2 does it for all of them.

### Phase 4.2: refactoring (milestones 35o–35v)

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

#### Milestone 35q1 – Core `IRepository<T>` and `Repositories`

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

#### Milestone 35q2 – Configuration repositories

The repositories of the configuration entities with their SQLite tests. **The existing models, controllers and the `Database` SQL stay untouched** (the repositories exist beside them and are not used by the application yet).

- Repositories of this milestone, each on `IRepository<T>` and the mapping of 35p: `ItemRepository` (the menu), `CategoryRepository` (read-only, filled in code, no table, Q52), `OptionsRepository` (the one `Options` entity stored in the `setting` table by the mapping; its fields: theme, language, alcohol
  metering, notifications, the id of the last used location, the id of the last beer item and the two seeding flags; Q51), `GuestRepository`, `LocationRepository`. They load everything when the application starts (Q56) — `Repositories` owns them and loads them eagerly.
- The production transaction hook of 35q1 is connected to `Database`.

**Acceptance:** unit tests of each repository on a temporary database file (add / get / update / remove, loading of an existing schema-9 database, notifications, a failing write leaves the content unchanged; `OptionsRepository` reads and writes the `setting` rows exactly as `Database` does today; `CategoryRepository` content);
`Repositories::transaction()` over the real database; the schema stays at version 9; both ABIs build; all earlier tests pass unchanged.

#### Milestone 35q3 – Wire configuration models and clean `Database`

- `MenuItemModel`, `MenuCategoryModel`, `PrimaryItemModel`, `LocationModel`, `AppSettings`, `GuestEditor`, `MenuSeeder` and the item / location / guest / options part of `SessionController` read through the repositories and write through `update` of a copy (the models refresh from the `RepositoryNotifier` signals).
- The SQL of these entities leaves `Database`, which keeps the connection, the migrations, the transactions and the generic statements (the SQL of the runtime entities stays until 35r2).

**Acceptance:** the existing tests of the models, the settings, the guest, the locations and the seeder pass on the new API; both ABIs build; on the emulator the menu, the guest dialog, the settings and the locations work and survive a restart; the start of the
application is not noticeably slower (the repositories are loaded eagerly).

#### Milestone 35r1 – Runtime repositories

The repositories only; **the models and `SessionController` stay untouched** (the repositories exist beside the old access, not used by the application yet).

- `SessionRepository`, `CheckRepository` and `EntryRepository` on `IRepository<T>` and the mapping of 35p. The addition times of an entry are part of the `Entry` and are written through the mapping: a new tail is inserted, a removed tail deleted (Q54).
- The rules that `Database` enforced for the entries of a beer check (only beer / wine / drink, one entry per item, the first entry is the primary entry, removing the primary entry makes the first entry primary, the last entry cannot be removed; SPEC 3.8) are called from
  the repository through the same code, unchanged, until 35s2 moves them to `BeerCheckRulesService`. The session life cycle stays in `Session` / `SessionController` (the facade of QML).
- Registered in `Repositories` and loaded with it (Q56).

**Acceptance:** unit tests of each repository on a temporary database file (add / get / update / remove, the addition times of an entry, the rules above, notifications, a failing write leaves the content unchanged, a transaction over several repositories); a database written by the previous build is read
unchanged and the schema version stays 9; both ABIs build; all earlier tests pass unchanged.

#### Milestone 35r2 – Wire runtime models

- `CheckModel`, `StandardEntryModel`, `CheckEditor`, `BeerHistoryModel`, `SessionModel` and `SessionController` read through the repositories (the check of the active session, its entries, its closed sessions) and write through `update` of a copy; every operation
  that wrote several tables in one transaction (`applyCheckEdit`, starting / closing a session, deleting a session with its checks and entries) uses `Repositories::transaction()`. The models refresh from the `RepositoryNotifier` signals.
- `Database` no longer contains any entity-specific method: only the connection, the migrations (never edited), the transactions and the generic execution used by the mapping.

**Acceptance:** all tests of the database, session, check, check editor, session model and standard entry model are moved to the repositories and pass; a database written by the previous build is read unchanged and the schema version stays 9; both ABIs build; on the emulator
a full session (start, beers, entries, the editing dialog, closing, the session dialog, deleting) works and survives killing the process in each state.

#### Milestone 35s1 – Pure calculation services

`src/Services/`: **stateless** classes (no members, no global access: everything they need is passed in), each with unit tests. No behaviour changes; callers are changed only as far as the move of an existing class requires.

- **`CheckCalculationService`**: the total of a check (the sum over its entries of `price × count`, an entry without a price counting 0; SPEC 3.17 rule 9). New; it replaces the places that each sum the entries today (the beer check total of `SessionController`,
  the total of `SessionModel::total`, Q45) — the replacement itself is done by 35s2.
- **`AlcoholCalculationService`**: the formula of SPEC 3.15 (the current `AlcoholCalculator`, same numbers, taking the `Entry` and `Guest` entities).
- the existing pure logic is moved under the same rule: the **average beer consumption time** (from `beerrecord`) and the **reminder schedule** (`reminderschedule`); they are renamed `…Service` only where that fits (Q58). `BeerFill`, `BeerMarks`, `SwipeRecogniser` are presentation helpers and stay in `src/`.

**Acceptance:** the unit tests of the alcohol calculation, the average and the reminders pass unchanged in their numbers (moved to the new classes); new tests of the total (an entry without a price, price 0, several entries, an empty check); both ABIs build; all earlier tests pass.

#### Milestone 35s2 – `BeerCheckRulesService` and cleanup

- **`BeerCheckRulesService`** (`src/Services/`): the rules of the beer check listed in 35r1 (only beer / wine / drink, one entry per item, the first entry is the primary entry, removing the primary entry makes the first entry primary, the last entry cannot be removed), moved out of the repository code (they work on
  the repositories passed to them, inside a transaction). The repositories keep only storage.
- `SessionController`, `CheckEditor` and the models call all the services (35s1 and this one); `CheckCalculationService` replaces every sum of entries; no formula or business rule is left in a model, a repository or QML.

**Acceptance:** the rules of the beer check have a test for each rule (including refusing a duplicate item, food, removing the last entry, removing the primary entry); all earlier tests pass in their numbers; both ABIs build; on the emulator the alcohol concentration, the sober time, the total, the reminders and the check editing dialog behave as before.

#### Milestone 35t – Open checks reflect the configuration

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

#### Milestone 35u1 – Unified model roles and `EntryDisplay.qml`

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

#### Milestone 35u2 – `EntryDisplay` on the main screens

- `CheckScreen` and `StandardEntryList` use `EntryDisplay` (the columns *Standard check* and *Beer check (the list under the primary entry)* of the table in 35u1); their own list code is removed. The parent `Flickable` scrolls, keeping the rules of SPEC 3.3 (no bounce, moves only when the entries do not fit, scrolls to the entry that was just added).

**Acceptance:** `qmllint` clean; on the emulator both screens behave exactly as in `Docs/ACCEPTANCE.MD` (the list of the standard check with "+", "−", long press, the big "+" and the picker; the folding list of the beer check with its fold rules); long lists scroll through the parent only, with no bounce;
the screens look the same in both themes, both languages, portrait and landscape; both ABIs build; all unit tests pass.

#### Milestone 35u3 – `EntryDisplay` in the dialogs and removal of the old QML

- `CheckEditDialog` and the summary in `SessionDialog` use `EntryDisplay` (the columns *Check editing dialog* and *Closed check* of the table in 35u1); their own list code and the duplicated row code of the summary are removed; `EntryRow` becomes an internal part of `EntryDisplay`.
- The obsolete QML row / list code is deleted (nothing outside `EntryDisplay` draws an entry row any more, except the primary entry row of the beer check area and the tally, Q60).

**Acceptance:** `qmllint` clean; on the emulator the dialogs behave exactly as in `Docs/ACCEPTANCE.MD` (the editing dialog with the highlight, the touch to
choose the primary entry, the long press to remove, the big "+"; the session summary with the counters and the total); long lists scroll through the parent only, with no bounce; the dialogs look the same in both themes, both languages, portrait and landscape; both ABIs build; all unit tests pass.

#### Milestone 35v1 – Code, tests and emulator verification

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

#### Milestone 35v2 – Final documentation sync

The only milestone of Phase 4.2 that changes the documentation; it describes the final code, including everything that 35q1–35u3 left undocumented. No code changes.

- `SPEC.MD`: section 2.4 terminology (*Menu* is the content of the item repository, *open / closed check*, *Options*); section 4 architecture and the test list; the "snapshot" text of 3.1 / 3.8 / 3.14 replaced by the behaviour of 35t (no leftover of the "snapshot" text).
- `MD files/DATABASE.md`: the notes about the access layer and the notes about the snapshot columns (35t).
- `MD files/DECISIONS_RESOLVED.md`: the *Section* column of Q36–Q42 and Q48–Q61 points to `SPEC.MD` sections instead of milestone numbers; key decision 1 is rewritten (the snapshot note added with the confirmation of Q48 is replaced by the final text).
- `Docs/ACCEPTANCE.MD`: updated for 35o–35u.
- The descriptions of 35q1–35v1 (with their *Implementation Notes*) are moved to `MILESTONES_ARCHIVE.md`; only the table rows stay.

**Acceptance:** `SPEC.MD`, `DATABASE.md`, `DECISIONS_RESOLVED.md` and `Docs/ACCEPTANCE.MD` describe exactly the code and the behaviour of the application (including 35t); no milestone number is left in the *Section* column of Q36–Q61.

## Optional milestones

Milestones that are not needed for the current goal, the **internal testing** of the application. They are implemented only when the author asks for them.

| # | Milestone | Status |
|---|-----------|--------|
| 36 | Release for real phones (arm64-v8a) | [ ] open (optional) |

### Milestone 36 – Release for real phones (arm64-v8a)

The publication of the application (not needed for internal testing). The release contains the whole functional specification (`SPEC.MD`, section 3), including Phase 4 (35c–35v must be done first;
the real-phone test of milestone 36 also covers the new glasses, the marks of wine and drinks and the check editing dialog).

- `Android arm64-v8a` Release build signed with a release keystore stored **outside** the repository; APK for
  side-loading and AAB for Google Play (optionally multi-ABI).
- **Licence gate:** `.\Build_scripts\build.ps1 -CheckLicenses` on the final package (SPEC 2.5.2) – no GPL-only library, no unneeded
  permission (the only one added by the application is `POST_NOTIFICATIONS`); the About screen shows the right
  version; `LICENSES/` is complete (including the licence of the handwriting font); the Qt source link works; the Qt 6.12.0 source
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
specification (`SPEC.MD`, section 3) is verified on it.

*Status: prepared, **not finished** – the signed package and the real-phone test need the author (no release keystore exists and no arm64 phone was available; the
only attached device is the x86_64 emulator). The milestone stays open until the checklist of `Docs/RELEASE.MD` section 5 is filled in on a phone.*

*Implementation Notes (so far):*
- **Files:** `Build_scripts/build.ps1` (`-KeystorePath` / `-KeyAlias`: signs the APK and AAB through Qt's `QT_ANDROID_SIGN_APK/AAB`, the passwords from `QT_ANDROID_KEYSTORE_*_PASS` or asked for, a keystore inside the repository is refused, the unsigned APK is not copied to `bin/` next to a signed one), `tools/check-apk-libraries.ps1` (the audit fails when `aapt2` prints no manifest data; it used to report "(none)" permissions and pass), `android/AndroidManifest.xml` (`android:allowBackup="false"`: without it Android copied the database, with the guest's age, weight and height, to the user's Google account, against "stored only on this phone"), new `Docs/RELEASE.MD` (signing procedure, privacy statement and *Data safety* answers, Czech and English store listing, real-phone checklist, final checklist).
- **`CMakeLists.txt`:** unchanged (version 2.0.0, version code 1); no new `QML_ELEMENT` types.
- **Verified:** a Release `arm64-v8a` APK and AAB built (`bin/Release-android_arm64_v8a`, unsigned): the library audit passed (64 libraries, no Quick3D / `qmldbg`), the permissions are `POST_NOTIFICATIONS` and the library's own `DYNAMIC_RECEIVER_NOT_EXPORTED_PERMISSION`, `allowBackup=false`, version `2.0.0` / code 1; the signing path worked with a throwaway keystore (deleted; the result carried a v3 signature); desktop tests 20/20; the three Qt source addresses of the About screen answered HTTP 200 (the archive is 423 MiB).
- **Left for the author:** make the release keystore and sign (`Docs/RELEASE.MD` 1), store the Qt 6.12.0 source archive with the release, publish the privacy statement with a contact address, make the store graphics, run `Docs/RELEASE.MD` section 5 on a real arm64 phone (including the upgrade install, which needs an earlier release with a lower version code).

## Future tasks

No further milestone is planned. A new requirement of the author becomes a new milestone here (in the table above, before the optional milestones); its source document goes
to `Docs/` and its merged behaviour to `SPEC.MD`.

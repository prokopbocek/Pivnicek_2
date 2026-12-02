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
- schema changes are new migrations, never edits of old ones (SPEC 3.10), each tested with a fixture database of the previous version.

When a milestone is finished: mark it `[x] done` below, move its description with its *Implementation Notes* to
`MILESTONES_ARCHIVE.md` and keep only the table row here.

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
| 20 | *(moved: it is the last milestone, 36)* | – |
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
| 35c | Confirmation dialogs: OK / Cancel, larger font | [ ] open |
| 35d | Editable session name on the check screen; no sun at counter 0 | [ ] open |
| 35e | Wine category | [ ] open |
| 35f | Average beer consumption time as a property of the beer check | [ ] open |
| 35g | Entries with a history of additions; the beer check as a list of entries; primary entry | [ ] open |
| 35h | Alcohol calculation and total price from all entries | [ ] open |
| 35i | Check editing dialog | [ ] open |
| 35j | Glass animations by the primary category (drink glass, wine glass) | [ ] open |
| 35k | Tally marks of wine and drinks; the tally of all entries | [ ] open |
| 35l | Unfoldable list of entries under the primary entry | [ ] open |
| 35m | Phase 4 polish and verification | [ ] open |
| 36 | Release for real phones (arm64-v8a) | [ ] open |

## Open milestones

### Phase 4: drinks, wine and the multi-entry beer check (milestones 35c–35m)

Source: `Docs/4.0_pivnicek_phase_4_drinks.txt`. The questions that interpret it, **Q36–Q42** in `MD files/DECISIONS_RESOLVED.md`, were **confirmed by the author**; the
milestones below implement them as written (a later change of a decision changes the milestone). The milestones are numbered 35c–35m so that the release stays
milestone 36 (the last one). Implement them **in this order** (each one builds on the previous; one milestone per session). Until a milestone is
done, `SPEC.MD` keeps describing the old behaviour; the milestone that finishes a behaviour replaces the text of `SPEC.MD` (and
`DATABASE.md`, `MENU_PRESETS.md`, the architecture tree of section 4).

**Terminology introduced by Phase 4** (goes to `SPEC.MD` 2.4 with milestone 35g): *Primary item / primary entry / primary counter / primary category*
(the one entry of the beer check that is shown with its "+" and "−" buttons; the glass animation and the average consumption time are
calculated toward it; exactly one per beer check) and *standard entries* (all other entries of a beer check).

#### Milestone 35c – Confirmation dialogs: OK / Cancel, larger font

- Every confirmation dialog (`ConfirmDialog`: remove entry, remove last beer, delete item, delete session(s) / locations, *Clear all*, *New session*)
  has the buttons **OK / Cancel** (Czech **OK / Storno**) – the action-specific texts ("Remove", "Delete", "Close session") are dropped from the buttons;
  the **title and the message carry the action** (Q42).
- The text of the dialog (title, message, buttons) is **2 steps larger** than now, defined once in `Style` / `ConfirmDialog`, not per dialog (Q42).
  The dialog still fits a small phone and a large system font (the buttons do not clip, the message wraps).
- **Review of the texts** (the author asks for suggestions): read every title and message together with the new OK / Cancel buttons and check that
  they make sense as a question answered by OK / Cancel; the changed wording is applied in both `.ts` files and **listed in the Implementation Notes
  as a proposal** for the author. The Czech wording uses the form "… ?" with the action in the title.
- Files: `qml/ConfirmDialog.qml` and its 11 users, `qml/Style.qml`, `translations/*.ts`; `tst_translations` stays green; `ACCEPTANCE.MD` texts of the dialogs.

**Acceptance:** every confirmation dialog of the application shows OK / Cancel (Czech OK / Storno) in the larger font, and the wording was reviewed.

#### Milestone 35d – Editable session name on the check screen; no sun at counter 0

- **The name of the session in the application bar reacts to touch** on both the standard check and the beer check: touching it opens a dialog to **edit the name**
  (the existing `SessionDialog` fields are reused or a smaller name-only dialog is made; Q11 already says that the title opens it – verify what exists first).
  The name is required (not empty after trimming); the date and the location of the active session are not touched here. The new session state (title "New session")
  is not editable.
- **The sun does not appear when the beer counter is 0** (the glass at 0 is empty anyway, 3.14): `BeerGlass` draws the sun, clouds, rain and lightning only with a
  counter greater than 0; when the counter drops back to 0 the sun disappears.
- Tests: the name editing in `tst_session` (trim, empty rejected, saved to the database); the visibility rule is a pure function if it is not a plain binding.

**Acceptance:** touching the session name edits it (both check types, persisted); a beer check with counter 0 shows the glass without the sun.

#### Milestone 35e – Wine category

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

#### Milestone 35f – Average beer consumption time as a property of the beer check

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

#### Milestone 35g – Entries with a history of additions; the beer check as a list of entries; primary entry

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

#### Milestone 35h – Alcohol calculation and total price from all entries

- **`AlcoholCalculator`** (3.15) adds the **standard entries**: they are **fully consumed** (`count × volumeMl` each, with their own alcohol %), and their history **does not count** toward the
  average consumption time. The primary entry is counted as now (the newest addition by its consumed fraction, the older ones in full; *Immediate* metering counts it in full). The grams of alcohol are
  summed over the entries before the formula; the start of the elimination is the **first addition record of any entry** of the check (Q38). Without any record the concentration is 0 and the estimate "–".
- **Total price (3.17 rule 9):** the total of the beer check is the **sum over all entries** of `price × count` (an entry without a price counts 0); it is shown when the sum is greater than 0 and
  hidden otherwise; accessible name as before. The standard check still has no total (decision 4).
- `SPEC.MD` 3.15, 3.17 (and decision 4 of `DECISIONS_RESOLVED.md`) are rewritten.
- Tests: `tst_alcohol` (primary + standard entries, Immediate, entries without records, a female / male fixture of known numbers), `tst_session` (the total).

**Acceptance:** the unit tests give the expected concentration and total for a check with a primary entry and standard entries; a check with only the primary entry gives the same numbers as before.

#### Milestone 35i – Check editing dialog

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

#### Milestone 35j – Glass animations by the primary category

- **Two new animated glasses**, vector drawings with their own copyright, in the style of the beer mug (`BeerGlass.qml`, 20 states 0…19, `fillState` unchanged): a **drink glass** (a shot glass; primary
  category *drink*) and a **wine glass** (primary category *wine*); the beer mug stays for *beer*. The **emptying animation is based on the primary category** and follows a change of the primary entry at once.
- The sun, the clouds, the rain and the lightning (3.14, 3.17, 35d) stay with all three glasses; the contrast is sufficient in both themes; the accessible name tells the fill in percent (and the kind of the glass).
- The glass component is split so that the sun is shared (e.g. `GlassSun.qml`) and the vessel is chosen by the category; the pure state function stays unit-tested.

**Acceptance:** a beer, wine and drink primary entry each show their own glass emptying over the average time; switching the primary entry switches the glass.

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

#### Milestone 35l – Unfoldable list of entries under the primary entry

- **Touching the primary entry** (row 1 of the entry area, 3.14) **unfolds a list of the entries downward; touching it again folds it** (Q41). The list shows the **standard entries** (the primary entry is the row above) with their
  **"+" and "−" buttons**; it **does not allow changing or removing the primary entry**, and it does not allow removing any entry either (that is done in the editing dialog, 35i): "−" stops at 0.
- A "+" on a standard entry records an addition for that entry (35g) and raises the total (35h) and the alcohol concentration (standard entries count as fully consumed); the primary entry keeps its own "+" / "−"
  in row 1. The unfolded list lies over the tally area, is **not part of the gesture area** (3.8 rule 4: swipes in it never count a beer) and scrolls when it does not fit; the beer history (3.14) is
  folded while the list is unfolded, or the two do not overlap on a small screen (the one opened last wins).
- The state (folded / unfolded) is not stored. Haptics, accessibility names and TalkBack actions as for `EntryRow`.
- Tests: the counters of the standard entries (`tst_checkmodel` / `tst_session`); the unfold state is plain QML.

**Acceptance:** the list folds and unfolds, the buttons change the counters, the total and the alcohol concentration follow, and the primary entry cannot be changed or removed there.

#### Milestone 35m – Phase 4 polish and verification

- Check every point of `Docs/4.0_pivnicek_phase_4_drinks.txt` on the emulator (both ABIs build; all unit tests pass; `qmllint` clean) and fix what does not match.
- **Upgrade test:** install the milestone 35b package, create data (a beer check with beers, records and a price; a standard check; the guest with a changed average), install this build over it: nothing is
  lost; the check has its own average; the two wine items exist once; the beer check is one primary entry with its history; reminders still work.
- Life cycle: kill the process in every state (the check editing dialog open, the entry list unfolded, reminders pending); the change of the language and the theme at run time on every new or changed screen.
- Review of all translations of Phase 4 (Czech proof-reading), the update of `Docs/ACCEPTANCE.MD` for 35c–35l, the final rewrite of `SPEC.MD` (no leftover of the old text: "one beer only", the `beer_record` table, the guest-level average), and the
  and the check that the "Section" column of Q36–Q42 in `DECISIONS_RESOLVED.md` points to the new `SPEC.MD` sections instead of the milestone numbers.

**Acceptance:** all points of the author's Phase 4 document are verified; `SPEC.MD`, `DATABASE.md` and `DECISIONS_RESOLVED.md` describe exactly the behaviour of the code.

### Milestone 36 – Release for real phones (arm64-v8a)

The last milestone: the publication of the application. The release contains the whole functional specification (`SPEC.MD`, section 3), including Phase 4 (35c–35m must be done first;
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

No further milestone is planned. A new requirement of the author becomes a new milestone here (below 36 in the table, or before it when it has to be
released with it); its source document goes to `Docs/` and its merged behaviour to `SPEC.MD`.

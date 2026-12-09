# Pivníček 2.0 – acceptance checklists (SPEC.MD section 3: milestone 19; sections 3.11–3.16: milestone 30; section 3.17: milestones 32 and 35; Phase 4: milestone 35n; Phase 4.2, the refactoring: milestones 35o–35v2, at the end)

Run on the Android emulator (Medium_Phone_API_37.0, x86_64, 1080×2400 at 420 dpi) with the Debug build of milestone 19,
on 2026-11-16. Legend: **PASS** = tried in this run; **earlier** = verified in the milestone named, not repeated;
**not tried** = see the reason. Languages: cs = Czech, en = English. Themes: L = light, D = dark. Orientation:
P = portrait, W = landscape.

The checks that need a finger on a real phone (the feel of the 2 cm marks and of the gesture, the haptic tick, a
multi-touch swipe, TalkBack) stay open for milestone 36 (the release, a real phone).

## 3.1 Categories and items, 3.2 Menu configuration

| Check | Result |
|-------|--------|
| The pre-configured menu is created on a clean install and not on an upgrade | earlier (11); upgrade run: PASS (2 items stayed, nothing added) |
| Add / edit / delete an item, validation of the fields | earlier (4, 11) |
| Menu configuration screen: rows are tappable, the pencil has a name, targets ≥ 48 dp | PASS (en, P) |

## 3.3 Check screen and the standard check

| Check | Result |
|-------|--------|
| "+" row opens the item picker; the chosen item is a **new entry with counter 1** *(counter 0 until milestone 34)*; the same item can be added again | PASS (en, L, P) |
| Rows of the picker are single accessible buttons ("Kozel, 500 ml · 4.7 %"), ≥ 48 dp | PASS (fixed in this milestone) |
| "−" / "+" on entries, long press asks "Do you want to remove …" (OK / Cancel, 3.20) | PASS (dialog shown, Cancel) |
| Everything tappable ≥ 48 dp | PASS (all screens listed below) |
| The entries of a Phase 1 check become the standard check of an active session | PASS (upgrade test) |

## 3.4 Main menu, 3.5 Settings, 3.6 About

| Check | Result |
|-------|--------|
| Main menu: Menu, Guest, Sessions, Settings, About; the menu button has a name | PASS (cs/en, L/D, P/W) |
| Settings: language cs → en while the app is running changes every screen | PASS (cs → en on the settings screen, then check, guest, sessions, session dialog, new session, beer selection) |
| Theme light → dark while the app is running | PASS (changed with the session dialog open) |
| About screen opens, no target under 48 dp | PASS (en, P); contents earlier (13) |

## 3.7 Guests, sessions and checks

| Check | Result |
|-------|--------|
| New session state: title "New session", two big icons with names "Beer check" / "Standard check" | PASS (cs/en, D, P/W) |
| Choosing a type starts the session (date as the name); beer check goes to the beer selection | PASS |
| "New session" button asks for a confirmation and closes the session; not shown in the new state | PASS (en, L/D) |
| Killing the process in the new state, with the beer selection open and in an active beer check | PASS (state restored every time; a standard check: milestone 8 and the upgrade restart) |
| **Upgrade:** Phase 1 (milestone 8) package → this build over it: 2 items, 2 check entries survive, session named by the date, schema 1 → 3 | PASS (`adb install -r`, database 20 KB → 48 KB) |

## 3.8 Beer check

| Check | Result |
|-------|--------|
| Beer selection: default = last beer / first beer of the menu, radio list with Cancel / Start, rows are accessible radio buttons | PASS (en, D, W; fixed in this milestone) |
| Counter, beer name / volume / alcohol, tally sheet; the sheet is named "N beers" for a screen reader (the counter is not read twice) | PASS (fixed in this milestone) |
| A swipe down counts a beer (3 of 3 in landscape, 4 of 4 in portrait); the "+" button counts | PASS |
| Long press on the counter asks and takes the last beer back (5 → 4) | PASS (en, P) |
| Landscape: beer and counter on the left, the tally on the right in the whole height | PASS (changed in this milestone) |
| 500 marks: all visible, no overlap, 40 beers counted in about 2 s with 510 marks on the emulator | PASS (W) |
| Kill in the middle of a 3 s swipe: counter and picture unchanged after the restart | PASS |
| Kill within 250 ms after a counted swipe: the beer is not counted (see "Known limits") | PASS (behaviour documented) |
| Up / sideways / short / slow swipes, a touch on "+" , the mouse wheel, a second finger | not tried: `adb shell input` cannot produce multi-touch or a wheel; thresholds covered by `tst_swiperecogniser` |
| Feel of 2 cm and of the gesture, haptic tick | not tried: needs a real phone (milestone 36) |

## 3.9 Guest dialog and closed sessions

| Check | Result |
|-------|--------|
| Guest dialog opens, fields, gender, Save | PASS (en, D, P); validation earlier (16) |
| Sessions list: newest first, one accessible button per row with the whole text | PASS (fixed in this milestone) |
| 200 closed sessions: the list opens and scrolls | PASS (made with 200 cycles of start / close on the emulator; no stutter seen) |
| Session dialog: name, date, address, the check; empty name → "Enter a name." | PASS (cs/en, L/D) |
| Calendar: day buttons have names ("pátek 20. listopadu 2026"), a day is picked and shown; fits in landscape | PASS (fixed in this milestone) |
| Delete asks for a confirmation and removes the session | PASS (en, P) |

## 3.10 Persistence

| Check | Result |
|-------|--------|
| Everything is stored at once (counter, entries, session state) | PASS (kills above); `tst_session`, `tst_database` |
| 500 beers on one check survive a restart | `tst_session` (new) |

## Layout, touch targets and accessibility (all screens)

- Targets measured from `uiautomator dump` (dp = px / 2.625): no target under 48 dp on the check, menu, sessions,
  session dialog, calendar buttons, guest, settings, about, menu configuration, new session view, beer selection and the
  item picker. The "Delete" button of the session dialog measures 43 dp in landscape only because it is cut by the edge
  of the scrolling form.
- Accessibility names: main menu, back, add a beer, the two check types, the tally ("N beers"), session rows, picker
  rows, calendar days and months. Not accessible without a finger: taking a beer back (the long press on the counter,
  decided in Q12).

## Known limits

- A swipe that is accepted shows its line for 250 ms and counts the beer when the line has faded (3.8 rule 4). If the
  process is killed in that quarter of a second, the beer is lost.
- In landscape the calendar shows five rows; the sixth (some months) is reached by scrolling.
- The accessible bounds of a calendar day are a little smaller (43 dp) than the cell that takes the touch (48 dp).
- `qmllint` still reports 29 warnings, all in files of earlier phases (`Main.qml`, `CheckScreen.qml`,
  `ItemConfigurationDialog.qml`, `MenuConfigurationScreen.qml`, `Style.qml`: no `pragma ComponentBehavior: Bound`, and
  `StackView.currentItem` properties); none in a file of Phase 2.
- One "Application not responding" appeared right after an `adb install -r` + first start in this run; it did not occur
  in about twenty later starts and could not be reproduced.

---

# Phase 3 – acceptance checklist of SPEC.MD sections 3.11–3.16 (milestone 30)

Run on the Android emulator (Medium_Phone_API_37.0, x86_64, 1080×2400 at 420 dpi) with the Debug build of milestone 30, on
2026-11-18. Same legend as above (PASS / earlier / not tried). Languages: cs, en. Themes: L, D. Orientation: P, W.
Targets were measured with `uiautomator dump` (dp = px / 2.625).

## 3.11 Sessions: empty sessions, selection mode, item order

| Check | Result |
|-------|--------|
| A session without any entry / beer is deleted by *New session*, not closed | earlier (21) |
| *Clear all* at the bottom of Sessions: asks, hidden while the list is empty and in the selection mode | earlier (22); PASS (cs, D, P) |
| Long press selects the row, checkboxes on the right, cancel / select all / trash in the bar, title "Selected: N" | PASS (en/cs, D, P/W) |
| Select all selects 200 of 200 sessions at once and the list stays responsive | PASS (en, D, P); `tst_sessionmodel` (200 sessions, selecting and deleting) |
| Trash asks with the number and the Czech plural ("Smazat 3 posezení s jejich účty?"), disabled with nothing selected | PASS (cs, D, P) |
| Rows are one accessible element each with the state ("…, selected" / "…, vybráno"), all targets ≥ 48 dp | PASS (en/cs) |
| The selection is not kept: after a kill in the selection mode the screen starts normally | PASS |
| Big before small in lists, the default beer | earlier (21); `tst_menuitemmodel` |
| Haptic click | not tried: needs a real phone (milestone 20) |

## 3.12 Locations

| Check | Result |
|-------|--------|
| Main menu: Locations / Podniky below Sessions, 48 dp | PASS (cs/en, D, P/W) |
| List, "+" with the name dialog, validation, rename by a tap, *Clear all*, selection mode and its delete dialog ("Smazat 1 podnik?") | PASS (cs, D, P/W) |
| Choosing the location when a session starts: type → radio list (first location by default) → OK / Skip; Back cancels and the check screen stays in the *new session* state; the name is `<Location> - <date>` (`Hospoda - 18-11-2026` in Czech) | PASS (cs, D, P) |
| With no location the dialog is not shown | earlier (24) |
| A closed session shows the location in the session dialog ("Location") | PASS (en, D, P; also a session upgraded from milestone 19) |

## 3.13 Guest dialog

| Check | Result |
|-------|--------|
| Pre-filled (Guest / 35 / 75 / 180 / 10 / 30), two radio buttons, floating labels, ≥ 48 dp | PASS (en/cs, D, P/W) |
| Out-of-range values replaced by the defaults, info line, second Save leaves | earlier (25); `tst_guest` |
| Landscape: the form scrolls and Save is reached by scrolling; with the keyboard open the Save button is under it, the *Done* key of the keyboard saves | PASS (cs, D, W) |
| **Upgrade 3 → 6** (see below) | PASS |

## 3.14 Beer check: entry area, history, average time, glass

| Check | Result |
|-------|--------|
| Row 1 like an entry (−, name, counter, +), "−" disabled at 0, targets 48 × 48 dp | PASS (en/cs, L/D, P/W) |
| Row 2: glass, concentration, sober time; the sober time is a 110 × 48 dp button | PASS (en/cs, L/D, P/W) |
| The glass: full with the smiling sun (just after a beer), empty with the storm; its accessible name tells the percentage ("Beer glass, 0 % full", "Sklenice piva, 0 % plná") | PASS (en/cs, D, P) |
| History (the date on the left, the time on the right in bold, no seconds; 3.17 point 7): folded shows the last record, a touch / a swipe up unfolds it to the middle of the screen, a swipe down at the top folds it, no beer is counted by these swipes (500 records: the list scrolls, the counter stays 500) | PASS (en, D, P/W) |
| The history is one accessible button ("Beer history, 6 records, last: …") | PASS (en/cs) |
| Kill with the history unfolded: after the restart it is folded, the records are there | PASS |
| 500 beers with 500 records: all marks visible, the concentration "213.43 ‰" and the date fit, no overlap | PASS (en/cs, D, P) |
| A Phase 2 check with beers but no records: empty history ("No beers recorded yet"), concentration 0.00 ‰, sober "–", an empty glass; the first new beer starts the records | PASS (upgrade test) |

## 3.15 Alcohol concentration and sober time estimate

| Check | Result |
|-------|--------|
| The concentration "0,42 ‰" (cs) / "0.42 ‰" (en), recalculated at every beer and every minute (0,42 → 0,41) | PASS (en/cs, D) |
| Accessible name "Alcohol concentration: 0.42 per mille" / "Koncentrace alkoholu: … promile" | PASS |
| The sober time: the time when it is today ("03:45"), the date and time otherwise ("16-01-2027 07:17", "2027-01-16 07:17"), wrapped to two lines when long; the label above it says "Sober at" / "Střízlivý v" (the remaining time: "Sober in" / "Střízlivý za", `HH:MM`, no seconds; 3.17 point 6) | PASS (en/cs, D, P) |
| A touch toggles the remaining time; "Sober" at 0 | earlier (28); `tst_session` |
| The About text says it is not a statement that driving is safe | earlier (28) |

## 3.16 Reminders of a missed beer

| Check | Result |
|-------|--------|
| Average 1 min, grace 1 min: the three alarms are set (`dumpsys alarm`: RTC_WAKEUP `.ReminderReceiver`, +2, +3, +4 minutes) | PASS |
| **The process killed (`am kill`, the application in the background): the first notification still arrives** ("Nezapomněl(a) jsi přidat pivo?", channel Reminders, no name of the guest) | PASS (cs) |
| Tapping the notification starts the application and the beer check is there with its beer and history | PASS (cs, D) |
| After the third notification the series is paused; the start of the application sets no alarm for notifications that are overdue | PASS (no alarm was set after the start, all three were overdue) |
| The permission dialog appears at the first beer of an upgraded installation; *Don't allow*: no crash, the alarms are set but the receiver posts nothing (the permission is checked when an alarm fires, so a permission given later in the system settings works without another beer) | PASS (en, D) |
| A new beer cancels and restarts the series, the series survives the language change | earlier (29) |
| The screen off, Doze on a real phone | not tried: milestone 36 |

### 3.17 points 2–4 (milestone 32)

| Check | Result |
|-------|--------|
| Back key and the back gesture on the check screen do not fold the application; in a dialog they close it; on Settings they go back | PASS (en, D, P; gesture navigation) |
| *Notifications* switch off: no pending alarm and the service stopped; on: the three alarms again | PASS (en, D, P) |
| Average 1 min, grace 1 min, application minimized (Home): the notification arrives | PASS (en) |
| The application swiped away from the recent apps: the shown notification disappears, no alarm stays pending or fires; starting it again schedules the series | PASS (en) |
| Vendors' task killers, the phone asleep | not tried: milestone 36 |

## 3.17 Phase 3 follow-up – the whole checklist (milestone 35)

Run on the Android emulator (Medium_Phone_API_37.0, x86_64, 1080×2400 at 420 dpi) with the Debug build of milestone 35, on 2026-11-18.
Points 2–4 were verified in milestone 32 (the table above); here they are repeated only where milestone 35 changed something.

| Point | Check | Result |
|-------|-------|--------|
| 1 | Settings: *Alcohol metering* with *Continuous* (default) and *Immediate*; the choice is applied at once (0,62 ‰ → 1,16 ‰ for two beers) and kept (`alcoholMetering` in the database) | PASS (en/cs, L/D, P) |
| 1 | The radio buttons and the switch are ≥ 48 dp high (126 px), the state is reported (`checked`); Czech texts "Měření alkoholu", "Průběžné", "Okamžité", "Oznámení" | PASS (en/cs, L/D, P) |
| 3 | The *Notifications* switch is now one actionable element (`CompoundButton`, clickable, checked); before it was reported as a plain text that is not clickable (the role is set to `CheckBox`). Off → 3 alarms fewer in `dumpsys alarm`, on → 3 again | PASS (en, L, P) |
| 5 | The clouds of the sun at 42 %, 32 % and 11 %: one cloud on the left far from the sun, both clouds closer, both covering the sun with the storm; clipped to the glass area | PASS (en, L, P; the same at 32 % in D) |
| 6 | "Sober at" / "Střízlivý v", "Sober in" / "Střízlivý za", "Sober" / "Střízlivý" without the label; no seconds; the label is part of the accessible name ("Sober time estimate, Sober at: …") | PASS (en/cs, L/D, P) |
| 6 | **Landscape:** the date of the sober time (two lines) ran into the concentration; the value now shrinks to its column (`HorizontalFit`, the date and the time are always two lines) | fixed in milestone 35, PASS (cs, D, W) |
| 7 | History: the date on the left, the time on the right in bold, no seconds; the date of the first record of a new day is bold (rows of two days made in the database); the dates follow the language | PASS (en/cs, L/D, P/W) |
| 7 | The history is one accessible element: "Beer history, 3 records, last: 18-11-2026 23:39" (date and time in one sentence); the rows themselves are not read one by one (as in milestone 26) | PASS (cs) |
| 8 | A new entry of a standard check starts with 1, "−" gives 0, "−" at 0 removes the entry | PASS (en, L, P) |
| 9 | The total of a beer check with a price (45.5 × 2 = *91*, × 3 = *136,5* in Czech, *136.5* in English): the handwriting font, the colour of the marks, two lines under it, recalculated at every beer, no total for a check made without a price; the accessible name "Total: 136.5" / "Celkem: 136,5" | PASS (en/cs, L/D, P/W) |
| 9 | The sheet of the marks stays above the total (83 beers in milestone 34); the total is outside the counting gesture; it is covered by the unfolded history, which unfolds over the whole sheet | PASS (milestone 34, D, P) |
| – | Landscape: the entry area, the sheet with the total and the history are laid out side by side, nothing overlaps | PASS (cs, D, W) |
| – | Life cycle: `am kill` with the total shown and the three alarms pending: the alarms stay, after the start the check, the total and the history are as before | PASS (cs, L, P) |
| – | The language and the theme changed at run time on the settings screen and the check screen: the labels "Střízlivý v / za", the history dates, the settings texts, the total's accessible name | PASS (en ↔ cs, L ↔ D) |
| – | The font scale of the system (2.0): the application keeps its own text sizes (see the known limits); the total grows with it and does not overlap the marks | PASS (cs, D, P) |
| – | Translations of the new texts (Czech proof-read; the About screen now says in both languages that the reminders work only while the application runs and can be switched off, and calls the screen "pivní účet", not "pivní kontrola") | done, `tst_translations` |

**Upgrade test (milestone 30 package → milestone 35 build, `adb install -r`).** The milestone 30 package (commit `4fa6f27`) was installed on a clean
emulator and filled on the screens: a beer check with 3 beers and no price (closed), a standard check (Pilsner × 2, Rum × 0; closed), a beer check with a
price of 45.5 and 2 beers (active) and the guest *Anna* (female, 28, 61.5 kg).

| Check | Result |
|-------|--------|
| The database before and after the installation: the same sessions, checks, entries, beer records, guest and settings (`diff` of the dumps is empty; version 6) | PASS |
| The application starts; the active check shows its 2 beers, the history and the total *91*; the closed sessions open in the session dialog (the Pilsner × 2 and Rum × 0 of the standard check are kept – counter 0 stays valid for old entries) | PASS |
| The two new settings have their defaults: *Continuous*, *Notifications* on (the keys are written only when the user changes them) | PASS |
| The concentration is calculated with the corrected formula after the upgrade (the active check: 2 beers → 0.62 ‰; the milestone 30 build showed 1.29 ‰ for 3 beers just before; the formula itself is covered by `tst_alcohol`) | PASS |

**What needs a real phone (milestone 36):** the haptic click, the feel of the gesture, the animated glass and sun at the real frame rate, the legibility of the
handwriting font and of the two lines at the real size, the reminders with the phone asleep and after a swipe from the recent apps (vendors' task killers), the Back
gesture of a phone with three-button navigation, TalkBack.

## Upgrade test (milestone 19 package → Phase 3 build)

The package was built from commit `2b5e23e` (milestone 19) and installed on a clean emulator (database version 3). Data: an active beer
check with 3 beers (made on the screens) and the guest *Anna* (female, 28, 61.5 kg), a closed standard check (two entries; guest age 150,
gender *not specified*, no weight) and a closed beer check with the location "U Fleku" (5 beers; guest age 17, gender *other*, 80.5 kg);
the last two sessions and the guest values were written into the database with `sqlite3` because the Phase 2 screens cannot make
them. The Phase 3 build was installed over it (`adb install -r`).

| Check | Result |
|-------|--------|
| Database version 3 → 6, the application starts | PASS |
| Sessions (3), checks, entries, the beer counts (3 and 5), the location, the menu (12 items) | PASS, nothing lost |
| Guest *Anna*: every value kept; the other two: age 150 and 17 → 35, no weight → 75, gender *not specified* / *other* → male, the weight 80.5 kept; height 180, grace 10 and average 30 added to all | PASS |
| The active beer check: 3 beers, empty history, empty glass, "0.00 ‰", sober "–"; the first new beer adds the first record, the sun and the concentration | PASS |
| The closed sessions open in the session dialog with the check and the location | PASS |

## Layout, touch targets and accessibility (Phase 3 screens)

- Measured with `uiautomator dump`: no target under 48 dp on the check screen (the "−", "+", the sober time, the history, *New
  session*), Locations (rows, "+", *Clear all*), Sessions (rows 77 dp), the selection bar (cancel, select all, trash), the guest dialog
  (radio buttons, Save), the location choice and the location name dialogs. In landscape the same.
- Accessibility names: the selection state in the row names, the three icons of the selection bar, the glass (percentage), the
  concentration, the sober time estimate, the history (the count and the last record).
- Dark theme: the dim behind a dialog was light grey in the Material style (the whole dark screen turned grey and the dialog lost its
  contrast); the six dialogs now use a dark dim (`Style.modalDim`). The title of the loading screen is dark over the beer (it was light
  yellow on amber).

## Known limits (Phase 3)

- In landscape the unfolded history covers the second row of the entry area (the glass and the values): it unfolds "up to the middle
  of the screen" (3.14), which on a phone in landscape reaches into that row.
- In landscape Android shows the keyboard in its full-screen mode for the text fields (the name of a location, the guest dialog); this is
  the behaviour of the platform, the same for the earlier dialogs.
- The reminders are checked on an emulator only; Doze, the screen off, the haptic click and the feel of the gesture and of the glass
  wait for a real phone (milestone 36).
- A new beer check offers only the two beers of the menu (*Pilsner Urquell Large / Small*); the rest of the pre-configured menu are
  drinks and food, which the *Choose a beer* dialog does not list (the answer to the open point 3 of milestone 29a: the menu is complete).
- Changing the language at run time was tried on the settings screen and then on the check, Sessions and Locations screens; it was not
  tried while a Locations dialog was open.
- The text sizes of the application are fixed (`font.pixelSize`) and do not follow the font scale of the system; only the total of the beer check does. This is the
  case on all the screens since Phase 1 and is left as it is.
- The unfolded history covers the sheet of the marks and with it the total (it unfolds over the whole sheet up to the middle of the screen).
- `qmllint` reports nothing new for the files of milestones 21–30 (the warnings are those of the older files listed above).

---

# Phase 4 – acceptance checklist of `Docs/4.0_pivnicek_phase_4_drinks.txt` and `Docs/4.1_pivnicek_phase_4_UI_reduction.txt` (milestone 35n)

Run on the Android emulator (Medium_Phone_API_37.0, x86_64, 1080×2400 at 420 dpi) with the Debug build of milestone 35n, on 2026-12-07. Same legend as above
(PASS / earlier / not tried). Every point of the two documents was also compared with the code (`SPEC.MD` 3.1, 3.8, 3.9, 3.14, 3.18–3.20): no point is missing. Desktop tests 22/22, both
ABIs build (x86_64 and arm64-v8a Debug), `qmllint` reports the 29 known warnings of the older files and nothing new.

## 4.0 Drinks, wine and the multi-entry beer check

| Check | Result |
|-------|--------|
| Wine between Drinks and Food in the category toolbars (item picker of the check editing dialog: Beer, Drinks, Wine; no Food); the two wine items exist once (100 ml 13 % / 100 ml 11 %) | PASS (en/cs, L/D, P) |
| Check editing dialog opens by a touch on the glass; the average consumption time, the list of entries (the primary one highlighted), the big "+" with the item picker that hides the items already in the draft | PASS (en/cs, L/D, P) |
| Adding an item and touching its row makes it the primary entry: the glass becomes a wine glass (smiling sun), the history shows the record of the new entry, the old primary entry stays on the check as a standard entry, the total is unchanged without prices | PASS (cs, D, P) |
| The list of the standard entries under the primary entry: rows with "+" / "−", the touch on the counter folds it, the tally shows the bars of the standard entry and the V of the wine in the order of the addition (the V last) | PASS (en/cs, L/D, P) |
| Confirmations: OK / Cancel (Czech OK / Storno), larger text (the discard dialog, the removal of the last beer) | PASS (en/cs, L/D, P) |
| The sun is not drawn at counter 0 and the average is a property of the check; the session name is edited by a touch on the title | earlier (35d, 35f); unit tests |
| The drink glass, the little men of the drinks, the long press removal in the editing dialog | earlier (35i, 35j, 35k) |

## 4.1 UI reduction

| Check | Result |
|-------|--------|
| Check editing dialog without explanatory texts; the label is **"Average consumption time"** (Czech "Průměrná doba vypití"); the change list says "New average consumption time: 40 min" | PASS (en/cs, L/D, P; fixed in this milestone: the label had the suffix "(minutes)") |
| *OK* applies at once; *Back* (arrow, Android button) with a change asks "Discard these changes?" with the list; *Storno* stays, *OK* leaves; killing the process with the dialog open and a draft pending loses nothing and applies nothing | PASS (cs, D, P) |
| The glass row above the primary entry row, no chevron; touching the row unfolds the list, touching anything outside it folds it | PASS (en/cs, L/D, P) |
| Session dialog: no heading *Check*, the date is a line edit in the date format of the language, Save / Delete at the bottom, the summary in a separate card without the entries with counter 0 | PASS (en, L, P) |
| Item configuration dialog shows the category of an existing item read-only | not tried on the emulator (code and Q46) |

## Upgrade test (milestone 35b package → milestone 35n build, `adb install -r`)

The 35b package (commit `d522177`, database version 7) was installed on a clean emulator; the menu came from the first start, the other data was written into its database with `sqlite3`
(the old screens cannot make a Phase 3 beer check with records): the guest *Anna* (female, 28, 61.5 kg, average 20 min edited, grace 5), a closed beer check with 3 beers and
records at the location "U Fleků", a closed standard check (Pilsner × 2, Rum × 0), an active beer check with a price of 45.5, 2 beers and 2 records.

| Check | Result |
|-------|--------|
| The database 7 → 9, `integrity_check` ok, the three sessions, the guest, the location and the settings unchanged | PASS |
| Each beer check became one primary entry (`primary_entry_id`) with its counter and its records (3 and 2 `entry_record` rows); the average and the time of its edit were copied to the check | PASS |
| The menu has 14 items, the wine items exist once and `wine_seeded` is set | PASS |
| The active check shows 2 beers, its history, the total *91* and the concentration; the closed sessions open in the session dialog (the Rum × 0 is not listed) | PASS (en, L, P) |
| The check editing dialog shows the average calculated from the check's own value and records (23 min) | PASS |
| The reminders: after the start the alarms of the series are pending (`dumpsys alarm`: `.ReminderReceiver` at last beer + average + grace and +5 min) | PASS |
| Language cs and theme dark set on the settings screen are kept after killing the process | PASS |

**Not tried (milestone 36, a real phone):** the haptic click, the feel of the gesture, the animation of the glasses at the real frame rate, the delivery of the reminder with the phone
asleep (on the emulator the notification permission of the clean install was not granted, so only the scheduling was checked), TalkBack.

**Left as it is (reviewed, not a defect):** the discard dialog repeats "Discard" in its title and its message (the wording of Q43); the texts "Add a beer", "Remove last beer" and the
reminder text say *beer* also for a wine or a drink as the primary entry (a wording question for the author, not part of the Phase 4 documents).

---

# Phase 4.2 – acceptance checklist of `Docs/4.2_pivnicek_phase_4_refactoring.txt` (milestones 35o–35v2)

The refactoring changes the structure of the code (folders, entities, repositories, services, the `EntryDisplay` component) and **one behaviour** (35t: open checks follow the menu, `SPEC.MD` 2.4, 3.1, 3.9). Everything else keeps the behaviour of
the checklists above, which therefore still apply unchanged. Same legend (PASS / earlier / not tried); the milestone in brackets is the one whose acceptance required the check. The last full run (the regression pass, the upgrade test and the tests below) was made in milestone
35v1 on the emulator (Medium_Phone_API_37.0, x86_64) with the Debug build; 35v2 changes only the documentation.

## What is verified by the unit tests (desktop toolset, 28 tests)

| Area | Test |
|------|------|
| Entities are plain value classes (no SQL, QML or `QVariant` includes), validation, the size-word sort | `tst_entities`, `tst_item` |
| `IRepository<T>` and `Repositories` on a fake storage (add / get / update with a copy / remove, a failing write leaves the content unchanged, notifications, `instance` / `setInstance` / `ScopedInstance`, `transaction()` commit, rollback, no nesting) | `tst_repositories` |
| The configuration repositories on a temporary database (item, category, options as the `setting` rows, guest, location) | `tst_configrepositories` |
| The runtime repositories (session, check, entry with its addition times, a transaction over several repositories, a database written by the previous build read unchanged, schema version 9) | `tst_runtimerepositories`, `tst_database` |
| The rules of the beer check, one test per rule (only beer / wine / drink, no duplicate item, the first entry is primary, removing the primary entry, the last entry cannot be removed) | `tst_beercheckrules` |
| The total of a check (no price, price 0, several entries, empty check) | `tst_checkcalculation` |
| The alcohol calculation, the average consumption time and the reminders keep their numbers on the services | `tst_alcohol`, `tst_beerrecord`, `tst_reminders` |
| Open checks follow the menu: an edit of an item changes the entry, the total and the alcohol estimate; closing freezes the values and a later edit or delete does not change the closed session; deleting an item used by an open check keeps the entry; an existing database | `tst_runtimerepositories`, `tst_session`, `tst_checkmodel`, `tst_database` |
| The models on the common roles (`entryId`, `category`, `name`, `volumeMl`, `alcohol`, `count`, `primary`) | `tst_checkmodel`, `tst_standardentrymodel`, `tst_checkeditor`, `tst_sessionmodel` |

## Open checks follow the menu (35t), on the emulator

| Check | Result |
|-------|--------|
| Editing the price of an item changes the entry of a running standard check and the total of a running beer check at once; editing the volume or the alcohol changes the alcohol concentration and the sober time | earlier (35t) |
| After *New session* the closed session shows the values of the moment of closing; editing the item again does not change it (session dialog) | earlier (35t) |
| Deleting an item that a running check uses: the confirmation says the entries stay; the entry stays on the check with its values | earlier (35t) |
| The open check follows the menu after the package of 35n is replaced by the current build (small beer 300 → 250 ml), the closed session keeps 300 ml | PASS (35v1) |

## `EntryDisplay` (35u1–35u3), on the emulator

| Check | Result |
|-------|--------|
| Standard check: "+", "−", the long press with its confirmation, "−" at 0 removes, the big "+" row and the item picker; long lists scroll through the parent only, with no bounce and without a scrollbar of the list itself | earlier (35u2) |
| Beer check: the list under the primary entry unfolds and folds by the rules of 3.14, "−" stops at 0, a swipe in it counts no beer | earlier (35u2) |
| Check editing dialog: the primary entry highlighted, a touch makes an entry primary, a long press removes it (not the last one), the big "+" offers beer, drinks and wine without the items already in the draft | earlier (35u3) |
| Session dialog: the summary lists the entries with their counters (not those with counter 0) and the total | earlier (35u3) |
| Both themes, both languages, portrait and landscape look as before the refactoring | earlier (35u2, 35u3) |

## Regression pass and upgrade test (35v1)

| Check | Result |
|-------|--------|
| The 35n package (commit `51c092d`) with a beer check (3 × large, small, wine, tally records), a closed standard check, a closed beer check, dark theme and immediate metering; the current build installed over it (`adb install -r`): the database dump identical (schema 9), settings and the three reminder alarms survived | PASS |
| The process killed right after adding a beer: nothing lost, the reminders rescheduled | PASS |
| `qmllint`: only the 26 warnings of `Main.qml`, `MenuConfigurationScreen.qml` and `Style.qml` that existed before 4.2 (`pragma ComponentBehavior: Bound`, `StackView.currentItem`) | PASS (nothing new) |
| Both ABIs (`x86_64`, `arm64-v8a` Debug) build without warnings | PASS |

**Not tried (milestone 36, a real phone):** the same list as for Phase 4 above (the haptic click, the feel of the gesture, the animation of the glasses at the real frame rate, the reminders with the phone asleep, TalkBack).

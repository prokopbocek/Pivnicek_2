# Pivníček 2.0 – acceptance checklists (SPEC.MD section 3: milestone 19; sections 3.11–3.16: milestone 30, below)

Run on the Android emulator (Medium_Phone_API_37.0, x86_64, 1080×2400 at 420 dpi) with the Debug build of milestone 19,
on 2026-11-16. Legend: **PASS** = tried in this run; **earlier** = verified in the milestone named, not repeated;
**not tried** = see the reason. Languages: cs = Czech, en = English. Themes: L = light, D = dark. Orientation:
P = portrait, W = landscape.

The checks that need a finger on a real phone (the feel of the 2 cm marks and of the gesture, the haptic tick, a
multi-touch swipe, TalkBack) stay open for milestone 20.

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
| "−" / "+" on entries, long press asks "Do you want to remove …" (Cancel / Remove) | PASS (dialog shown, Cancel) |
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
| Feel of 2 cm and of the gesture, haptic tick | not tried: needs a real phone (milestone 20) |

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
| History: folded shows the last record, a touch / a swipe up unfolds it to the middle of the screen, a swipe down at the top folds it, no beer is counted by these swipes (500 records: the list scrolls, the counter stays 500) | PASS (en, D, P/W) |
| The history is one accessible button ("Beer history, 6 records, last: …") | PASS (en/cs) |
| Kill with the history unfolded: after the restart it is folded, the records are there | PASS |
| 500 beers with 500 records: all marks visible, the concentration "213.43 ‰" and the date fit, no overlap | PASS (en/cs, D, P) |
| A Phase 2 check with beers but no records: empty history ("No beers recorded yet"), concentration 0.00 ‰, sober "–", an empty glass; the first new beer starts the records | PASS (upgrade test) |

## 3.15 Alcohol concentration and sober time estimate

| Check | Result |
|-------|--------|
| The concentration "0,42 ‰" (cs) / "0.42 ‰" (en), recalculated at every beer and every minute (0,42 → 0,41) | PASS (en/cs, D) |
| Accessible name "Alcohol concentration: 0.42 per mille" / "Koncentrace alkoholu: … promile" | PASS |
| The sober time: the time when it is today ("03:45"), the date and time otherwise ("16-01-2027 07:17", "2027-01-16 07:17"), wrapped to two lines when long | PASS (en/cs, D, P) |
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
| The screen off, Doze on a real phone | not tried: milestone 20 |

### 3.17 points 2–4 (milestone 32)

| Check | Result |
|-------|--------|
| Back key and the back gesture on the check screen do not fold the application; in a dialog they close it; on Settings they go back | PASS (en, D, P; gesture navigation) |
| *Notifications* switch off: no pending alarm and the service stopped; on: the three alarms again | PASS (en, D, P) |
| Average 1 min, grace 1 min, application minimized (Home): the notification arrives | PASS (en) |
| The application swiped away from the recent apps: the shown notification disappears, no alarm stays pending or fires; starting it again schedules the series | PASS (en) |
| Vendors' task killers, the phone asleep | not tried: milestone 36 |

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
  wait for a real phone (milestone 20).
- A new beer check offers only the two beers of the menu (*Pilsner Urquell Large / Small*); the rest of the pre-configured menu are
  drinks and food, which the *Choose a beer* dialog does not list (the answer to the open point 3 of milestone 29a: the menu is complete).
- Changing the language at run time was tried on the settings screen and then on the check, Sessions and Locations screens; it was not
  tried while a Locations dialog was open.
- `qmllint` reports nothing new for the files of milestones 21–30 (the warnings are those of the older files listed above).

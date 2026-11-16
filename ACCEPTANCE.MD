# Pivníček 2.0 – acceptance checklist of SPEC.MD section 3 (milestone 19)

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
| "+" row opens the item picker; the chosen item is a **new entry with counter 0**; the same item can be added again | PASS (en, L, P) |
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

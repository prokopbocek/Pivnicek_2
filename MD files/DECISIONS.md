<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Decisions

The decisions that are valid now and the questions that are still open. The behaviour they lead to is described in `SPEC.MD`
(section numbers below refer to it). Crossed-out and superseded decisions (the former Q5, Q15, Q16, Q27 and the old rules of
Phase 1) are not repeated here; they are in the git history of the old `SPEC.MD` and in `MD files/MILESTONES_ARCHIVE.md`.
The numbers of the questions are kept, so the gaps are intentional.

## 1. Key decisions

1. **Entries store a snapshot of the item** (name, price, volume, alcohol), so later editing or deleting an item does not alter an existing check.
   The beer check stores the chosen beer the same way.
2. **The same item can appear on a check several times** (each choice adds another, independent entry).
3. **Android package name** `cz.prokopbocek.pivnicek2`.
4. **No totals** of prices or alcohol are shown on the standard check. The only exception is the total price of a beer check (Q32, 3.17).
5. **Strict C++ / QML separation:** logic, data and I/O in C++ (`QML_ELEMENT` types, no `qmlRegisterType`), QML only for the presentation; all SQL uses prepared statements (2.3).
6. **Free Qt licence (LGPLv3) only:** no GPL-only module, dynamic linking, no QML tooling plugins in a release package, the Qt version is pinned (2.5).
7. **Data stays on the phone:** no network permission, `allowBackup="false"`; the only permission of the application is `POST_NOTIFICATIONS`.
8. **Sessions are never edited in their content once closed;** a session without any entry is deleted instead of closed (Q13, Q19).
9. **The alcohol estimate is rough, not a measurement** and not a statement that driving is safe (Q24); the About screen says so.

## 2. Resolved questions (confirmed by the author)

| # | Question | Decision | Section |
|---|----------|----------|---------|
| Q1 | Language rule | Czech only on a Czech system, English otherwise; the user can override it in the settings. | 2.1 |
| Q2 | "Plisner" vs "Pilsner" | Use "Pilsner". | 3.1 |
| Q3 | Are the names of the pre-configured items translated? | Created once, in the language of the first start; they are ordinary data and are never changed afterwards. | 3.1 |
| Q4 | "Swiping no longer moves the screen" | Only the needless bounce: the list scrolls only when the entries do not fit. | 3.3 |
| Q6 | Back from the item configuration dialog | Both back controls go to the check screen; Save / Delete return to the menu configuration screen. | 3.2 |
| Q7 | "−" at counter 0 | Removes the entry at once, without a confirmation (the long-press removal keeps its confirmation). | 3.3 |
| Q8 | Choices of the settings screen | Theme: System / Light / Dark. Language: System / Čeština / English. | 3.5 |
| Q9 | Czech words for "session" | "Posezení" ("Nové posezení", "Posezení" in the main menu); "Host" for guest. | 3.4 |
| Q10 | Does "New session" ask for a confirmation? | Yes (a closed session cannot be re-opened). | 3.7 |
| Q11 | End of the *new session* state, name of a session | The state ends when a check type is chosen; the name can be changed by tapping the title (the session dialog). | 3.7 |
| Q12 | Beer check details | Long press on the counter (or "−") removes the last mark after a confirmation; when the area is full all marks shrink together, no overlap; the gesture thresholds of 3.8; a visible "+" button as the alternative; the beer is chosen once. | 3.8 |
| Q13 | Editing a closed session | Name, date and location; the content is shown read-only; delete with a confirmation. | 3.9 |
| Q14 | Guest fields | Ranges and defaults of 3.13; only the name is mandatory. | 3.13 |
| Q17 | Upgrade from Phase 1 | The old check becomes the standard check of an active session named by the date of the upgrade; an empty check → *new session* state. | 3.7 |
| Q18 | Freeware terms | The text of 3.6, no contact address. | 3.6 |
| Q19 | "A session with zero items" | Zero **entries** (rows) of a standard check, or zero beers of a beer check (an entry with counter 0 still counts). Such a session is deleted, not closed. | 3.11 |
| Q20 | Big before small | By the size word at the end of the name (*Velký/Velká/Large*, *Malý/Malá/Small*); sort by category, base name, large before small. No size word → by name. | 3.11 |
| Q21 | Location flow and selection mode | Back cancels the start of the session (stays in *new session*); a tap renames a location; names are unique (case-insensitive); Back leaves the selection mode; the bar shows "Selected: N"; *Clear all* is hidden in the selection mode. | 3.11, 3.12 |
| Q22 | Values that do not pass the guest dialog check | The values are replaced by the defaults and saved; the dialog stays open and shows an info line; *Save* again leaves it. | 3.13 |
| Q23 | Average beer consumption time | Calculated from the last 3 beer records (2 intervals): none or one record `A₀`; two records `(A₀ + d₁)/2`; three or more `(d₁ + d₂)/2`; clamped to 1–1000. Per beer check, not stored. An override in the guest dialog becomes the new `A₀` and only records after it (`avg_edited_at`) count. | 3.14 |
| Q24 | Accuracy of the alcohol estimate | The newest beer is consumed evenly over the average time, older beers count in full; elimination counts from the first beer. A rough estimate, not a measurement and not a statement that driving is safe (disclaimer in the About screen). A stepwise model is possible later. | 3.15 |
| Q25 | Beer history gestures | The history is outside the gesture area of the counting; an unfolded list scrolls first, a swipe down folds it only at the top; a touch folds it. | 3.14 |
| Q26 | How are the reminders delivered | Scheduled with `AlarmManager` and posted by a Java receiver, so that they arrive with the screen off; tapping one opens the application. Permission `POST_NOTIFICATIONS`. Grace period 0–1000 minutes (default 10), 0 = one notification only. Limited to a running application by Q28. | 3.16 |
| Q28 | When do the reminders work | While the application is running (foreground, or minimized = still in the recent apps). *Dismissed* = swiped away from the recent apps: pending alarms and notifications are cancelled and nothing is scheduled until the application is started again. Can be switched off in the settings. | 3.16, 3.17 |
| Q29 | Back on the check screen | Does nothing (it is consumed). On every other screen, dialog and in the selection mode it works as usual. Home and the system gesture still leave the application. | 3.17 |
| Q30 | What does *Immediate* alcohol metering change | Only the consumed volume: every beer counts in full at once (`n × volume`); elimination from the first beer, the glass and the average time stay. Applied at once; stored as `alcoholMetering` (`continuous` / `immediate`), default *Continuous*. | 3.15, 3.17 |
| Q31 | Beer history dates, texts of the sober estimate | The date is bold on every row whose date differs from the previous (older) row, never on the oldest row. Labels "Sober at" / "Střízlivý v" (date and time) and "Sober in" / "Střízlivý za" (remaining time `HH:MM`, rounded up). | 3.17 |
| Q32 | Total of the beer check | Shown when the price is greater than 0 and at least one beer is counted: `price × count`, locale number, up to 2 decimals, no currency. A bundled handwriting font under the SIL OFL (licence and notices added), double underline drawn by hand-like lines. | 3.17 |

## 3. Open questions

**Proposed with milestone 35b, implemented, awaiting the author's confirmation** (`Docs/3.4_pivnicek_phase_3_sobirety_threshold.txt` is silent here).

| # | Question | Decision (proposed, implemented) | Section |
|---|----------|----------------------------------|---------|
| Q33 | "The sobriety estimate is calculated towards this value": does the threshold also change the displayed concentration or when "Sober" is shown? | Only the sober time estimate: `hoursToSober = max(0, (concentration − threshold) / β)`. The concentration shows the real value. "Sober" / "Střízlivý" is shown as soon as the concentration is at or below the threshold. The field is a decimal like the weight (comma and point); a value outside 0–1 is replaced by the default 0.3 (the rule of 3.13). | 3.19 |
| Q34 | Which category does the menu configuration screen start with, and what does "+" add while a category is selected? | *Beer* (the first category). "+" opens the new-item dialog with the selected category pre-selected; the volume and alcohol defaults follow it. An item whose category is changed leaves the filtered list when it is saved. | 3.19 |
| Q35 | Does the item picker of the standard check remember the selected category? | While the application runs, yes (it is one dialog); it is not stored. The menu configuration screen starts at *Beer* every time it is opened. | 3.19 |

**Proposed with the Phase 4 milestones 35c–35m** (`Docs/4.0_pivnicek_phase_4_drinks.txt` is silent or ambiguous here). Nothing of this is implemented yet; each
milestone follows the proposal until the author answers. The numbers in the last column are the milestones.

| # | Question | Decision (proposed) | Milestone |
|---|----------|---------------------|-----------|
| Q36 | How is the Wine category stored, seeded and defaulted? | A new stored value that keeps existing rows valid (no renumbering of beer / drink / food) plus a separate display rank, so the order is Beer, Drinks, Wine, Food everywhere. The two wine items (*Red wine* / *Červené víno* 100 ml 13 %, *White wine* / *Bílé víno* 100 ml 11 %) are created once on a fresh start and once on upgrade of an already seeded menu (setting `wine_seeded`); deleted ones do not come back. A **new** wine item defaults to 100 ml and 12 % (the document gives no default). Czech name of the category: *Víno*. | 35e |
| Q37 | What exactly is "the average consumption time as a property of the beer check"? | `guest_check.avg_beer_minutes` (copied from the guest when the check is created) and `guest_check.avg_edited_at`; the calculation of 3.14 is unchanged but uses the check's value and the records of the **primary entry**. Editing it in the check editing dialog is an override like the one of the guest dialog (only records after the edit count). The guest dialog then edits only the default for new checks and no longer shows "the current calculated value"; `guest.avg_edited_at` is no longer used. A change of the guest value never changes an existing check, also not a running one. | 35f, 35i |
| Q38 | How do standard entries enter the alcohol calculation? | Every standard entry counts `count × volume × alcohol` in full (also under *Continuous* metering). The primary entry is counted as in 3.15. The elimination starts at the **first addition record of any entry** of the check; an entry without records (migrated data) adds its alcohol but sets no start. Without any record the concentration is 0. | 35h |
| Q39 | What does the tally area show with several entries, and what does the gesture count? | The tally shows the marks of **all** entries (bar for beer, V for wine, little man for drinks), grouped by entry in the order of the entries; the random shape is a deterministic function of the entry and the mark's index within it. The swipe gesture, the "+" button of the screen and the long press on the counter work on the **primary entry** only. | 35k |
| Q40 | How does the check editing dialog work? | A draft that is applied on OK after a confirmation dialog that lists the changes; Cancel / Back discards it. "Change the beer" = choose another primary entry or add an item and choose it (the old primary entry becomes a standard entry; its history stays with it). An item cannot be on the check twice. Rows show the counters **without** "+" / "−" (counting is done on the check screen, 35l); removal by long press with a confirmation; a new entry has counter 1 and its first addition record is made at the confirmation. Removing the primary entry selects the first remaining entry; the last entry cannot be removed. The dialog is also available for a beer check with counter 0. | 35i |
| Q41 | What does the unfolded list under the primary entry contain? | The **standard entries** only (the primary entry is the row above it), each with "+" and "−"; "−" stops at 0 (removal and the choice of the primary entry are in the editing dialog). The list is not part of the gesture area; it and the beer history are not open at the same time. | 35l |
| Q42 | What are "2 steps larger" and "OK / Cancel" in the confirmation dialogs? | Two steps of the font scale defined in `Style` (if there is no scale, +2 sp per step is added in `Style` once); the OK / Cancel buttons replace the action-specific button texts ("Remove", "Delete", "Close session") and the title carries the action; the new wording of the titles and messages is proposed in milestone 35c for the author's review. Czech: OK / Storno. | 35c |

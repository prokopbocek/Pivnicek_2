<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Open questions

The questions that are still waiting for the author's answer. The decisions that are **valid now** (the key decisions and all confirmed questions, Q1–Q42) are in
**`MD files/DECISIONS_RESOLVED.md`**; the behaviour they lead to is described in `SPEC.MD`. A question that is answered moves from here to the table of
`DECISIONS_RESOLVED.md` (the numbers are kept, so the gaps are intentional; the next free number is **Q48**).

## Open questions

The Phase 4 questions Q36–Q42 and the questions Q33–Q35 of milestone 35b were confirmed by the author. The questions below arose in milestone 35m (`Docs/4.1_pivnicek_phase_4_UI_reduction.txt`);
the answer in the *Implemented as* column is what the application does now, and it holds until the author decides otherwise.

| # | Question | Implemented as | Section |
|---|----------|----------------|---------|
| Q43 | What does the confirmation on leaving the check editing dialog ask, and does *Cancel* count as "back"? | *Back* (the arrow, the Android button) and the *Cancel* button, **when the draft has changes**, ask "Discard these changes?" with the list of the changes (OK discards and leaves, Cancel stays); without changes they leave at once. *OK* applies the changes without a question. | 3.14 |
| Q44 | Which touches fold the unfolded list of the standard entries? | A touch (a press) **anywhere outside the list** folds it, also on the buttons of the primary entry (the button still works). The row of the primary entry outside its buttons is the exception: it unfolds and folds the list itself. | 3.14 |
| Q45 | Does the check total of the session summary apply to the standard check too? | Yes: the summary of both check types shows the total (the sum of `price × count`) when it is greater than 0; the check screen of the standard check still has no total (key decision 4). | 3.9 |
| Q46 | How is the category of an existing item shown when it can no longer be changed? | The category toolbar is shown only for a new item; an existing item shows its category as an icon with its name (read-only). The data layer still accepts a category in `updateItem` (not offered by the UI). | 3.2 |
| Q47 | How are the tally marks ordered over the whole check? | By the time of the addition record of each unit (the n-th mark of an entry belongs to its n-th record); a mark without a record (data of an older version) comes before all the others; equal times keep the order of the entries. | 3.8 |

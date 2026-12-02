<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Persistence and the database model

> Moved out of `SPEC.MD` (section 3.10; code and documents refer to it as "3.10"). The current schema version is **8**. Other section numbers (3.x) refer to `SPEC.MD`.

## Persistence

- SQLite database file in `QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)`, created on first run
  (directory created if it does not exist). Every change is written immediately, so nothing is lost if the app is
  killed by Android. On start everything is loaded from the database.
- Schema is versioned (`PRAGMA user_version`) with migrations: an existing migration is never edited, a new one is
  added. The application must always be able to upgrade the data of the previous release.
- **Schema, version 1:**

```sql
CREATE TABLE menu_item (
    id        INTEGER PRIMARY KEY AUTOINCREMENT,
    category  INTEGER NOT NULL,          -- 0 beer, 1 drink, 2 food, 3 wine (display order: beer, drink, wine, food)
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

- **Versions 2 and 3** (note that `check` is a reserved word in SQL, so the table is called `guest_check`):

```sql
-- version 2: settings and the "menu was pre-configured" flag
CREATE TABLE setting (key TEXT PRIMARY KEY, value TEXT NOT NULL);   -- 'theme', 'language', 'menu_seeded'

-- version 3: guests, sessions, checks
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

- **Versions 4–7** (3.11–3.16, 3.19):

```sql
-- version 4: locations. session.address holds the location text (the UI calls it Location)
CREATE TABLE location (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL);
-- setting 'last_location' = id of the location chosen last

-- version 5: the new guest fields; the old rows are brought into the new ranges (3.13)
ALTER TABLE guest ADD COLUMN height_cm INTEGER;
ALTER TABLE guest ADD COLUMN avg_beer_minutes REAL;     -- average beer consumption time: the configured starting value (3.14)
ALTER TABLE guest ADD COLUMN avg_edited_at INTEGER;     -- when the value was last edited in the guest dialog (ms since the epoch, UTC); NULL = never
ALTER TABLE guest ADD COLUMN beer_grace_minutes INTEGER;
-- UPDATE: gender not in (1, 2) -> 1; age / weight / height / the two times: NULL or outside the range -> the default

-- version 6: the beer history
CREATE TABLE beer_record (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    check_id INTEGER NOT NULL REFERENCES guest_check(id) ON DELETE CASCADE,
    added_at INTEGER NOT NULL);                 -- milliseconds since the epoch, UTC (time zone and DST safe)
-- the current average consumption time is not stored: it is computed from the records (3.14)
-- the reminders (3.16) need no table: their times are computed from the last record, the average and the grace period
```

Beer checks that existed before version 6 have a `beer_count` but no records; they get none (3.14 describes what is shown).

Keys of the `setting` table: `theme`, `language`, `menu_seeded`, `wine_seeded` (the two wine items were created, Q36; no schema change), `last_location`, `last_beer`, `alcoholMetering` (`continuous` default /
`immediate`) and `notifications` (`on` default / `off`). A missing or unknown value is the default.

```sql
-- version 7: the sobriety threshold of the guest (3.13, 3.15, 3.19). The literal is the default of
-- Guest::defaultSobrietyThreshold at the time of this migration.
ALTER TABLE guest ADD COLUMN sobriety_threshold REAL;
UPDATE guest SET sobriety_threshold = 0.3;    -- every existing guest gets the default
```

```sql
-- version 8: the average beer consumption time belongs to the beer check (3.13, 3.14). A beer check copies the guest's configured value when it is started.
ALTER TABLE guest_check ADD COLUMN avg_beer_minutes REAL;   -- the starting value A0 of the check; NULL (other checks) reads as the default 30
ALTER TABLE guest_check ADD COLUMN avg_edited_at INTEGER;   -- when the value was last overridden (ms since the epoch, UTC); NULL = never
UPDATE guest_check SET avg_beer_minutes = <the guest's avg_beer_minutes>, avg_edited_at = <the guest's avg_edited_at> WHERE type = 2;   -- existing beer checks
-- guest.avg_beer_minutes stays (the default for new beer checks); guest.avg_edited_at is no longer used
```

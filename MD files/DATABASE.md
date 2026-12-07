<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Persistence and the database model

> Moved out of `SPEC.MD` (section 3.10; code and documents refer to it as "3.10"). The current schema version is **9**. Other section numbers (3.x) refer to `SPEC.MD`.

## Access layer

The tables are read and written through the entity classes of `src/Entities/` (`Item`, `Entry`, `Check`, `Guest`, `Session`, `Location`, `Options`). **`src/databasemapping.{h,cpp}`** is the only place that knows the column lists of these tables: the
`SELECT` / `INSERT` / `UPDATE` statements of an entity, `readX(query)` and `bindX(query, entity)`. Mapping of the names: `menu_item` = `Item`, `check_entry` = `Entry` (the addition times of an entry are the rows of `entry_record`, not an entity),
`guest_check` = `Check`, `setting` = the `Options` entity (one row per key). `Database` keeps the connection, the migrations, the transactions and the statements that write a single column.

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

```sql
-- version 9: every entry has a history of additions, the beer check is a list of entries with one primary entry (3.8, 3.14)
CREATE TABLE entry_record (
    id       INTEGER PRIMARY KEY AUTOINCREMENT,
    entry_id INTEGER NOT NULL REFERENCES check_entry(id) ON DELETE CASCADE,
    added_at INTEGER NOT NULL);                  -- milliseconds since the epoch, UTC
CREATE INDEX entry_record_entry ON entry_record(entry_id);
ALTER TABLE guest_check ADD COLUMN primary_entry_id INTEGER;   -- the primary entry of a beer check (a check_entry of the check); NULL = none
-- every beer check that has a beer (type = 2 AND name IS NOT NULL): INSERT one check_entry (the snapshot columns of the check, count = beer_count, position 1),
-- primary_entry_id = that entry, and every beer_record of the check becomes an entry_record of that entry (in the order of beer_record.id)
-- the columns name, price, volume_ml, alcohol, menu_item_id, category, beer_count of guest_check and the table beer_record stay, unused: nothing is dropped
```

Since version 9 `guest_check` is read as follows: `beer` and `beerCount` come from the primary entry (`check_entry` joined by `primary_entry_id`). The rules of the beer check
(only the categories beer / wine / drink, one entry per `menu_item_id`, the first entry is primary, removing the primary entry makes the first entry of the check primary, the last entry
cannot be removed) are enforced in C++ (`Database::insertCheckEntry`, `removeCheckEntry`, `setPrimaryEntry`), not in SQL. A check entry created before version 9 (and the migrated
beer of a Phase 2 check) has no `entry_record` rows.

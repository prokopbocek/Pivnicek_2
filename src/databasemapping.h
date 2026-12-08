// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "check.h"
#include "entry.h"
#include "guest.h"
#include "item.h"
#include "location.h"
#include "options.h"
#include "session.h"

#include <QHash>
#include <QString>

#include <optional>

class QSqlQuery;

// The mapping between the entities and the tables of the database (MD files/DATABASE.md): the column lists, the statements
// of an entity as a whole, reading an entity from a query and binding an entity to a prepared statement. The repositories
// use it and Database keeps no column names of the entities. A select lists the columns in the order readX() reads them; an insert
// or an update takes the values in the order bindX() binds them (an update takes the id of the entity after them).
namespace DatabaseMapping {

// The keys of the `setting` table, where the Options are stored
QString themeKey();
QString languageKey();
QString alcoholMeteringKey();
QString notificationsKey();
QString lastLocationKey();
QString lastBeerKey();
QString menuSeededKey();
QString wineSeededKey();

// Item (table menu_item)
QString itemSelect(); // all items, to be followed by WHERE / ORDER BY
QString itemInsert();
QString itemUpdate(); // WHERE id = ?
QString itemFreezeEntries(); // ? = item id, ? = the number of the closed session state
QString itemDelete(); // ? = id
Item readItem(const QSqlQuery &query);
void bindItem(QSqlQuery &query, const Item &item);

// Entry (table check_entry). The addition times are in another table (entry_record): they are read with
// entryTimesSelect() and written with entryTimeInsert(); the position of a new entry is the next one of its check.
QString entrySelect();
QString entryInsert();
QString entryUpdate(); // the item, its values and the counter (the check and the position do not change); WHERE id = ?
Entry readEntry(const QSqlQuery &query);
void bindEntry(QSqlQuery &query, const Entry &entry);
void bindEntryUpdate(QSqlQuery &query, const Entry &entry); // the values of the update, then the id
// The times of the entries of the check (? = check id): entry id, time; in the order of the additions
QString entryTimesSelect();
QString entryTimesAllSelect();   // the same for all the entries
QString entryTimeInsert();       // entry id, time
QString entryTimesOfEntrySelect(); // the times of one entry (? = entry id), oldest first
QString entryLastTimeDelete();   // ? = entry id

// Guest (table guest)
QString guestSelect();
QString guestInsert();
QString guestUpdate();
QString guestDelete(); // ? = id
Guest readGuest(const QSqlQuery &query);
void bindGuest(QSqlQuery &query, const Guest &guest);

// Session (table session)
QString sessionSelect();
QString sessionInsert();
QString sessionUpdate();
QString sessionDelete(); // ? = id; the checks of the session and their entries go with it (cascade)
Session readSession(const QSqlQuery &query);
void bindSession(QSqlQuery &query, const Session &session);

// Check (table guest_check). The update writes the type and the average only: the primary entry is changed by its own call.
QString checkSelect();
QString checkInsert();
QString checkUpdate();
QString checkDelete(); // ? = id; its entries go with it (cascade)
Check readCheck(const QSqlQuery &query);
void bindCheck(QSqlQuery &query, const Check &check);       // the values of the insert
void bindCheckUpdate(QSqlQuery &query, const Check &check); // the values of the update, then the id

// Location (table location)
QString locationSelect();
QString locationInsert();
QString locationUpdate();
QString locationDelete(); // ? = id
Location readLocation(const QSqlQuery &query);
void bindLocation(QSqlQuery &query, const Location &location);

// Options (table setting, one row per key): the entity from the rows and the rows of the entity. A row whose value is empty
// is deleted (a flag that is not set has no row).
QString optionsSelect(); // key, value of all rows
QString settingSelect(); // the value of one key (? = key)
QString settingWrite();  // key, value: inserts or replaces the row
QString settingRemove(); // ? = key
Options optionsFromRows(const QHash<QString, QString> &rows);
QHash<QString, std::optional<QString>> optionsToRows(const Options &options);

} // namespace DatabaseMapping

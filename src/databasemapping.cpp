// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "databasemapping.h"

#include <QDate>
#include <QDateTime>
#include <QSqlQuery>
#include <QVariant>

namespace DatabaseMapping {

namespace {

template<typename T>
QVariant toSql(const std::optional<T> &value)
{
    // A typed null, so that SQLite stores NULL
    return value ? QVariant::fromValue(*value) : QVariant(QMetaType::fromType<T>());
}

// Empty text is stored as NULL
QVariant toSql(const QString &text)
{
    return text.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(text);
}

QVariant toSql(const QDate &date)
{
    return date.isValid() ? QVariant(date.toString(Qt::ISODate)) : QVariant(QMetaType::fromType<QString>());
}

QVariant toSql(const QDateTime &time)
{
    return time.isValid() ? QVariant(time.toString(Qt::ISODate)) : QVariant(QMetaType::fromType<QString>());
}

// -1 (no entity) is stored as NULL
QVariant idToSql(qint64 id)
{
    return id < 0 ? QVariant(QMetaType::fromType<qint64>()) : QVariant(id);
}

qint64 idFromSql(const QVariant &value)
{
    return value.isNull() ? -1 : value.toLongLong();
}

std::optional<double> optionalDouble(const QVariant &value)
{
    return value.isNull() ? std::nullopt : std::optional<double>(value.toDouble());
}

std::optional<int> optionalInt(const QVariant &value)
{
    return value.isNull() ? std::nullopt : std::optional<int>(value.toInt());
}

std::optional<qint64> optionalLongLong(const QVariant &value)
{
    return value.isNull() ? std::nullopt : std::optional<qint64>(value.toLongLong());
}

// The values of an item (category, name, price, volume_ml, alcohol): the same five columns of menu_item and check_entry
ItemValues readItemValues(const QSqlQuery &query, int first)
{
    ItemValues values;
    values.category = static_cast<ItemCategory::Value>(query.value(first).toInt());
    values.name = query.value(first + 1).toString();
    values.price = optionalDouble(query.value(first + 2));
    values.volumeMl = optionalInt(query.value(first + 3));
    values.alcohol = optionalDouble(query.value(first + 4));
    return values;
}

void bindItemValues(QSqlQuery &query, const ItemValues &values)
{
    query.addBindValue(static_cast<int>(values.category));
    query.addBindValue(values.name);
    query.addBindValue(toSql(values.price));
    query.addBindValue(toSql(values.volumeMl));
    query.addBindValue(toSql(values.alcohol));
}

QString notificationsValue(bool on)
{
    return on ? QStringLiteral("on") : QStringLiteral("off");
}

qint64 idFromText(const QString &text)
{
    bool ok = false;
    const qint64 id = text.toLongLong(&ok);
    return ok && id >= 0 ? id : -1;
}

} // namespace

QString themeKey() { return QStringLiteral("theme"); }
QString languageKey() { return QStringLiteral("language"); }
QString alcoholMeteringKey() { return QStringLiteral("alcoholMetering"); }
QString notificationsKey() { return QStringLiteral("notifications"); }
QString lastLocationKey() { return QStringLiteral("last_location"); }
QString lastBeerKey() { return QStringLiteral("last_beer"); }
QString menuSeededKey() { return QStringLiteral("menu_seeded"); }
QString wineSeededKey() { return QStringLiteral("wine_seeded"); }

QString itemSelect()
{
    return QStringLiteral("SELECT id, category, name, price, volume_ml, alcohol FROM menu_item");
}

QString itemInsert()
{
    return QStringLiteral("INSERT INTO menu_item (category, name, price, volume_ml, alcohol) VALUES (?, ?, ?, ?, ?)");
}

QString itemUpdate()
{
    return QStringLiteral("UPDATE menu_item SET category = ?, name = ?, price = ?, volume_ml = ?, alcohol = ? WHERE id = ?");
}

QString itemFreezeEntries()
{
    // The entries of the open checks (sessions that are not closed) that were made from the item store its current values
    return QStringLiteral(
        "UPDATE check_entry SET "
        "category = (SELECT category FROM menu_item WHERE menu_item.id = check_entry.menu_item_id), "
        "name = (SELECT name FROM menu_item WHERE menu_item.id = check_entry.menu_item_id), "
        "price = (SELECT price FROM menu_item WHERE menu_item.id = check_entry.menu_item_id), "
        "volume_ml = (SELECT volume_ml FROM menu_item WHERE menu_item.id = check_entry.menu_item_id), "
        "alcohol = (SELECT alcohol FROM menu_item WHERE menu_item.id = check_entry.menu_item_id) "
        "WHERE menu_item_id = ? AND check_id IN ("
        "SELECT guest_check.id FROM guest_check JOIN session ON session.id = guest_check.session_id WHERE session.state <> ?)");
}

QString itemDelete()
{
    return QStringLiteral("DELETE FROM menu_item WHERE id = ?");
}

Item readItem(const QSqlQuery &query)
{
    Item item;
    static_cast<ItemValues &>(item) = readItemValues(query, 1);
    item.id = query.value(0).toLongLong();
    return item;
}

void bindItem(QSqlQuery &query, const Item &item)
{
    bindItemValues(query, item);
}

QString entrySelect()
{
    return QStringLiteral(
        "SELECT id, check_id, menu_item_id, count, position, category, name, price, volume_ml, alcohol FROM check_entry");
}

QString entryInsert()
{
    return QStringLiteral(
        "INSERT INTO check_entry (check_id, menu_item_id, category, name, price, volume_ml, alcohol, count, position) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, (SELECT COALESCE(MAX(position), 0) + 1 FROM check_entry WHERE check_id = ?))");
}

QString entryUpdate()
{
    return QStringLiteral(
        "UPDATE check_entry SET menu_item_id = ?, category = ?, name = ?, price = ?, volume_ml = ?, alcohol = ?, count = ? "
        "WHERE id = ?");
}

Entry readEntry(const QSqlQuery &query)
{
    Entry entry;
    entry.id = query.value(0).toLongLong();
    entry.checkId = idFromSql(query.value(1));
    entry.itemId = idFromSql(query.value(2));
    entry.count = query.value(3).toInt();
    entry.position = query.value(4).toInt();
    entry.item = readItemValues(query, 5);
    return entry;
}

void bindEntry(QSqlQuery &query, const Entry &entry)
{
    query.addBindValue(entry.checkId);
    query.addBindValue(idToSql(entry.itemId));
    bindItemValues(query, entry.item);
    query.addBindValue(entry.count);
    query.addBindValue(entry.checkId); // the position: the next one of the check
}

void bindEntryUpdate(QSqlQuery &query, const Entry &entry)
{
    query.addBindValue(idToSql(entry.itemId));
    bindItemValues(query, entry.item);
    query.addBindValue(entry.count);
    query.addBindValue(entry.id);
}

QString entryTimesSelect()
{
    return QStringLiteral(
        "SELECT entry_id, added_at FROM entry_record "
        "WHERE entry_id IN (SELECT id FROM check_entry WHERE check_id = ?) ORDER BY id");
}

QString entryTimesAllSelect()
{
    return QStringLiteral("SELECT entry_id, added_at FROM entry_record ORDER BY id");
}

QString entryTimeInsert()
{
    return QStringLiteral("INSERT INTO entry_record (entry_id, added_at) VALUES (?, ?)");
}

QString entryTimesOfEntrySelect()
{
    return QStringLiteral("SELECT added_at FROM entry_record WHERE entry_id = ? ORDER BY id");
}

QString entryLastTimeDelete()
{
    return QStringLiteral("DELETE FROM entry_record WHERE id = (SELECT MAX(id) FROM entry_record WHERE entry_id = ?)");
}

QString guestSelect()
{
    return QStringLiteral(
        "SELECT id, name, age, gender, weight_kg, height_cm, beer_grace_minutes, avg_beer_minutes, avg_edited_at, "
        "sobriety_threshold FROM guest");
}

QString guestInsert()
{
    return QStringLiteral(
        "INSERT INTO guest (name, age, gender, weight_kg, height_cm, beer_grace_minutes, avg_beer_minutes, "
        "avg_edited_at, sobriety_threshold) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)");
}

QString guestUpdate()
{
    return QStringLiteral(
        "UPDATE guest SET name = ?, age = ?, gender = ?, weight_kg = ?, height_cm = ?, beer_grace_minutes = ?, "
        "avg_beer_minutes = ?, avg_edited_at = ?, sobriety_threshold = ? WHERE id = ?");
}

QString guestDelete()
{
    return QStringLiteral("DELETE FROM guest WHERE id = ?");
}

Guest readGuest(const QSqlQuery &query)
{
    Guest guest;
    guest.id = query.value(0).toLongLong();
    guest.name = query.value(1).toString();
    guest.age = query.value(2).toInt();
    guest.gender = Guest::genderFromInt(query.value(3).toInt());
    guest.weightKg = query.value(4).toDouble();
    guest.heightCm = query.value(5).toInt();
    guest.beerGraceMinutes = query.value(6).toInt();
    guest.avgBeerMinutes = query.value(7).toDouble();
    guest.avgEditedAt = optionalLongLong(query.value(8));
    guest.sobrietyThreshold = query.value(9).toDouble();
    return guest;
}

void bindGuest(QSqlQuery &query, const Guest &guest)
{
    query.addBindValue(guest.name);
    query.addBindValue(guest.age);
    query.addBindValue(static_cast<int>(guest.gender));
    query.addBindValue(guest.weightKg);
    query.addBindValue(guest.heightCm);
    query.addBindValue(guest.beerGraceMinutes);
    query.addBindValue(guest.avgBeerMinutes);
    query.addBindValue(toSql(guest.avgEditedAt));
    query.addBindValue(guest.sobrietyThreshold);
}

QString sessionSelect()
{
    return QStringLiteral("SELECT id, name, date, address, state, guest_id, started_at, closed_at FROM session");
}

QString sessionInsert()
{
    return QStringLiteral(
        "INSERT INTO session (name, date, address, state, guest_id, started_at, closed_at) VALUES (?, ?, ?, ?, ?, ?, ?)");
}

QString sessionUpdate()
{
    return QStringLiteral(
        "UPDATE session SET name = ?, date = ?, address = ?, state = ?, guest_id = ?, started_at = ?, closed_at = ? "
        "WHERE id = ?");
}

QString sessionDelete()
{
    return QStringLiteral("DELETE FROM session WHERE id = ?");
}

Session readSession(const QSqlQuery &query)
{
    Session session;
    session.id = query.value(0).toLongLong();
    session.name = query.value(1).toString();
    session.date = QDate::fromString(query.value(2).toString(), Qt::ISODate);
    session.address = query.value(3).toString();
    session.state = Session::stateFromInt(query.value(4).toInt());
    session.guestId = query.value(5).toLongLong();
    session.startedAt = QDateTime::fromString(query.value(6).toString(), Qt::ISODate);
    session.closedAt = QDateTime::fromString(query.value(7).toString(), Qt::ISODate);
    return session;
}

void bindSession(QSqlQuery &query, const Session &session)
{
    query.addBindValue(toSql(session.name));
    query.addBindValue(toSql(session.date));
    query.addBindValue(toSql(session.address));
    query.addBindValue(static_cast<int>(session.state));
    query.addBindValue(session.guestId);
    query.addBindValue(toSql(session.startedAt));
    query.addBindValue(toSql(session.closedAt));
}

QString checkSelect()
{
    return QStringLiteral(
        "SELECT id, session_id, guest_id, type, primary_entry_id, avg_beer_minutes, avg_edited_at FROM guest_check");
}

QString checkInsert()
{
    return QStringLiteral(
        "INSERT INTO guest_check (session_id, guest_id, type, avg_beer_minutes, avg_edited_at) VALUES (?, ?, ?, ?, ?)");
}

QString checkUpdate()
{
    return QStringLiteral("UPDATE guest_check SET type = ?, avg_beer_minutes = ?, avg_edited_at = ? WHERE id = ?");
}

QString checkDelete()
{
    return QStringLiteral("DELETE FROM guest_check WHERE id = ?");
}

Check readCheck(const QSqlQuery &query)
{
    Check check;
    check.id = query.value(0).toLongLong();
    check.sessionId = query.value(1).toLongLong();
    check.guestId = query.value(2).toLongLong();
    check.type = Check::typeFromInt(query.value(3).toInt());
    check.primaryEntryId = idFromSql(query.value(4));
    if (!query.value(5).isNull()) // a check that is not a beer check has none: the default stays
        check.avgBeerMinutes = query.value(5).toDouble();
    check.avgEditedAt = optionalLongLong(query.value(6));
    return check;
}

void bindCheck(QSqlQuery &query, const Check &check)
{
    query.addBindValue(check.sessionId);
    query.addBindValue(check.guestId);
    query.addBindValue(static_cast<int>(check.type));
    query.addBindValue(check.avgBeerMinutes);
    query.addBindValue(toSql(check.avgEditedAt));
}

void bindCheckUpdate(QSqlQuery &query, const Check &check)
{
    query.addBindValue(static_cast<int>(check.type));
    query.addBindValue(check.avgBeerMinutes);
    query.addBindValue(toSql(check.avgEditedAt));
    query.addBindValue(check.id);
}

QString locationSelect()
{
    return QStringLiteral("SELECT id, name FROM location");
}

QString locationInsert()
{
    return QStringLiteral("INSERT INTO location (name) VALUES (?)");
}

QString locationUpdate()
{
    return QStringLiteral("UPDATE location SET name = ? WHERE id = ?");
}

QString locationDelete()
{
    return QStringLiteral("DELETE FROM location WHERE id = ?");
}

Location readLocation(const QSqlQuery &query)
{
    Location location;
    location.id = query.value(0).toLongLong();
    location.name = query.value(1).toString();
    return location;
}

void bindLocation(QSqlQuery &query, const Location &location)
{
    query.addBindValue(location.name);
}

QString optionsSelect()
{
    return QStringLiteral("SELECT key, value FROM setting");
}

QString settingSelect()
{
    return QStringLiteral("SELECT value FROM setting WHERE key = ?");
}

QString settingWrite()
{
    return QStringLiteral("INSERT OR REPLACE INTO setting (key, value) VALUES (?, ?)");
}

QString settingRemove()
{
    return QStringLiteral("DELETE FROM setting WHERE key = ?");
}

Options optionsFromRows(const QHash<QString, QString> &rows)
{
    Options options;
    options.theme = rows.value(themeKey(), options.theme);
    options.language = rows.value(languageKey(), options.language);
    options.alcoholMetering = rows.value(alcoholMeteringKey(), options.alcoholMetering);
    options.notifications = rows.value(notificationsKey()) != QLatin1String("off");
    options.lastLocationId = idFromText(rows.value(lastLocationKey()));
    options.lastBeerItemId = idFromText(rows.value(lastBeerKey()));
    options.menuSeeded = rows.contains(menuSeededKey());
    options.wineSeeded = rows.contains(wineSeededKey());
    return options;
}

QHash<QString, std::optional<QString>> optionsToRows(const Options &options)
{
    const auto id = [](qint64 value) -> std::optional<QString> {
        return value >= 0 ? std::optional<QString>(QString::number(value)) : std::nullopt;
    };
    const auto flag = [](bool set) -> std::optional<QString> {
        return set ? std::optional<QString>(QStringLiteral("1")) : std::nullopt;
    };
    return {
        {themeKey(), options.theme},
        {languageKey(), options.language},
        {alcoholMeteringKey(), options.alcoholMetering},
        {notificationsKey(), notificationsValue(options.notifications)},
        {lastLocationKey(), id(options.lastLocationId)},
        {lastBeerKey(), id(options.lastBeerItemId)},
        {menuSeededKey(), flag(options.menuSeeded)},
        {wineSeededKey(), flag(options.wineSeeded)},
    };
}

} // namespace DatabaseMapping

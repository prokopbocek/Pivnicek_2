// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>

// Helpers of the tests that turn a current database back into the one of an earlier release.

// Turns the beer data of a current database back into the layout of version 8 (before milestone 35g): the primary entry of
// every beer check goes back into the beer columns of guest_check (name ... beer_count), the records of that entry into
// beer_record, and the entry, the table entry_record and the column primary_entry_id are removed. The caller sets
// `PRAGMA user_version` and can undo earlier migrations. Use a raw connection (foreign keys are off on it).
inline bool downgradeBeerChecksToVersion8(QSqlDatabase &raw)
{
    QSqlQuery query(raw);
    const QString entryOf = QStringLiteral("(SELECT %1 FROM check_entry e WHERE e.id = guest_check.primary_entry_id)");
    const QStringList statements = {
        QStringLiteral("UPDATE guest_check SET menu_item_id = %1, category = %2, name = %3, price = %4, volume_ml = %5, "
                       "alcohol = %6, beer_count = %7 WHERE primary_entry_id IS NOT NULL")
            .arg(entryOf.arg(QStringLiteral("e.menu_item_id")), entryOf.arg(QStringLiteral("e.category")),
                 entryOf.arg(QStringLiteral("e.name")), entryOf.arg(QStringLiteral("e.price")),
                 entryOf.arg(QStringLiteral("e.volume_ml")), entryOf.arg(QStringLiteral("e.alcohol")),
                 entryOf.arg(QStringLiteral("e.count"))),
        QStringLiteral("INSERT INTO beer_record (check_id, added_at) SELECT g.id, r.added_at FROM entry_record r "
                       "JOIN guest_check g ON g.primary_entry_id = r.entry_id ORDER BY r.id"),
        QStringLiteral("DELETE FROM check_entry WHERE id IN "
                       "(SELECT primary_entry_id FROM guest_check WHERE primary_entry_id IS NOT NULL)"),
        QStringLiteral("DROP TABLE entry_record"),
        QStringLiteral("ALTER TABLE guest_check DROP COLUMN primary_entry_id"),
    };
    for (const QString &statement : statements) {
        if (!query.exec(statement)) {
            qWarning("Cannot downgrade the test database: %s (%s)", qPrintable(query.lastError().text()),
                     qPrintable(statement));
            return false;
        }
    }
    return true;
}

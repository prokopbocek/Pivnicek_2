// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"

#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

namespace {

MenuItemData beer(const QString &name = QStringLiteral("Pilsner Urquell"))
{
    MenuItemData item = MenuItemData::defaults();
    item.name = name;
    return item;
}

MenuItemData food(const QString &name = QStringLiteral("Svíčková"))
{
    MenuItemData item;
    item.category = ItemCategory::Food;
    item.name = name;
    item.price = 189.0;
    return item;
}

// The check of the current session: every database has one
qint64 currentCheckId(const Database &db)
{
    const std::optional<GuestCheck> check = db.currentCheck();
    return check ? check->id : -1;
}

void expectWarning()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^Database: .*")));
}

} // namespace

class TstDatabase : public QObject
{
    Q_OBJECT

private slots:
    void init() { QVERIFY(m_dir.isValid()); m_path = m_dir.filePath(QStringLiteral("test.db")); }
    void cleanup() { QFile::remove(m_path); }

    void createsDatabaseWithLatestSchema()
    {
        Database db(m_path);
        QVERIFY(!db.isOpen());
        QVERIFY(db.open());
        QVERIFY(db.isOpen());
        QVERIFY(QFile::exists(m_path));
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());
        QVERIFY(db.menuItems().isEmpty());
        QVERIFY(db.checkEntries(currentCheckId(db)).isEmpty());
    }

    void createsMissingDirectory()
    {
        const QString nested = m_dir.filePath(QStringLiteral("a/b/test.db"));
        Database db(nested);
        QVERIFY(db.open());
        QVERIFY(QFile::exists(nested));
    }

    void dataSurvivesReopen()
    {
        qint64 itemId = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            itemId = db.insertMenuItem(beer());
            QVERIFY(itemId > 0);
            CheckEntryData entry;
            entry.item = *db.menuItem(itemId);
            entry.count = 3;
            QVERIFY(db.insertCheckEntry(currentCheckId(db), entry) > 0);
        }
        Database db(m_path);
        QVERIFY(db.open());
        QCOMPARE(db.menuItems().size(), 1);
        QCOMPARE(db.menuItems().first().name, QStringLiteral("Pilsner Urquell"));
        QCOMPARE(db.checkEntries(currentCheckId(db)).size(), 1);
        QCOMPARE(db.checkEntries(currentCheckId(db)).first().count, 3);
        QCOMPARE(db.checkEntries(currentCheckId(db)).first().item.id, itemId);
    }

    void rejectsDatabaseFromNewerVersion()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
        }
        const QString name = QStringLiteral("tst-newer-schema");
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QSqlQuery query(raw);
            QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = %1").arg(Database::latestSchemaVersion() + 1)));
        }
        QSqlDatabase::removeDatabase(name);

        Database db(m_path);
        expectWarning();
        QVERIFY(!db.open());
        QVERIFY(!db.isOpen());
        QVERIFY(!db.lastError().isEmpty());
    }

    void menuItemRoundTrip()
    {
        Database db(m_path);
        QVERIFY(db.open());
        MenuItemData item = beer();
        item.price = 54.5;
        const qint64 id = db.insertMenuItem(item);
        QVERIFY(id > 0);

        const std::optional<MenuItemData> loaded = db.menuItem(id);
        QVERIFY(loaded);
        QCOMPARE(loaded->id, id);
        QCOMPARE(loaded->category, ItemCategory::Beer);
        QCOMPARE(loaded->name, QStringLiteral("Pilsner Urquell"));
        QCOMPARE(*loaded->price, 54.5);
        QCOMPARE(*loaded->volumeMl, 500);
        QCOMPARE(*loaded->alcohol, 4.7);
    }

    void emptyValuesAreStoredAsNull()
    {
        Database db(m_path);
        QVERIFY(db.open());
        const qint64 id = db.insertMenuItem(beer()); // the default item has no price
        const MenuItemData loaded = *db.menuItem(id);
        QVERIFY(!loaded.price);

        MenuItemData dish = food();
        dish.price.reset();
        const MenuItemData loadedFood = *db.menuItem(db.insertMenuItem(dish));
        QVERIFY(!loadedFood.price);
        QVERIFY(!loadedFood.volumeMl);
        QVERIFY(!loadedFood.alcohol);
        QCOMPARE(loadedFood.name, QStringLiteral("Svíčková")); // diacritics survive
    }

    void updateAndRemoveMenuItem()
    {
        Database db(m_path);
        QVERIFY(db.open());
        const qint64 id = db.insertMenuItem(beer());
        MenuItemData item = *db.menuItem(id);
        item.name = QStringLiteral("Kozel");
        item.price = 45.0;
        QVERIFY(db.updateMenuItem(item));
        QCOMPARE(db.menuItem(id)->name, QStringLiteral("Kozel"));
        QCOMPARE(*db.menuItem(id)->price, 45.0);

        QVERIFY(db.removeMenuItem(id));
        QVERIFY(!db.menuItem(id));
        QVERIFY(db.menuItems().isEmpty());
    }

    void changingMissingMenuItemFails()
    {
        Database db(m_path);
        QVERIFY(db.open());
        MenuItemData item = beer();
        item.id = 12345;
        expectWarning();
        QVERIFY(!db.updateMenuItem(item));
        expectWarning();
        QVERIFY(!db.removeMenuItem(12345));
    }

    void checkEntriesKeepInsertionOrder()
    {
        Database db(m_path);
        QVERIFY(db.open());
        const QStringList names = {QStringLiteral("C"), QStringLiteral("A"), QStringLiteral("B")};
        for (const QString &name : names) {
            CheckEntryData entry;
            entry.item = beer(name);
            QVERIFY(db.insertCheckEntry(currentCheckId(db), entry) > 0);
        }
        const QList<CheckEntryData> entries = db.checkEntries(currentCheckId(db));
        QCOMPARE(entries.size(), 3);
        for (int i = 0; i < 3; ++i)
            QCOMPARE(entries.at(i).item.name, names.at(i));
    }

    void checkEntriesAreRemovedFromTheMiddleWithoutReordering()
    {
        Database db(m_path);
        QVERIFY(db.open());
        QList<qint64> ids;
        for (const char *name : {"A", "B", "C"}) {
            CheckEntryData entry;
            entry.item = beer(QString::fromLatin1(name));
            ids.append(db.insertCheckEntry(currentCheckId(db), entry));
        }
        QVERIFY(db.removeCheckEntry(ids.at(1)));
        CheckEntryData another;
        another.item = beer(QStringLiteral("D"));
        QVERIFY(db.insertCheckEntry(currentCheckId(db), another) > 0);

        const QList<CheckEntryData> entries = db.checkEntries(currentCheckId(db));
        QCOMPARE(entries.size(), 3);
        QCOMPARE(entries.at(0).item.name, QStringLiteral("A"));
        QCOMPARE(entries.at(1).item.name, QStringLiteral("C"));
        QCOMPARE(entries.at(2).item.name, QStringLiteral("D"));
    }

    void checkEntryCounter()
    {
        Database db(m_path);
        QVERIFY(db.open());
        CheckEntryData entry;
        entry.item = beer();
        const qint64 id = db.insertCheckEntry(currentCheckId(db), entry);
        QVERIFY(db.setCheckEntryCount(id, 7));
        QCOMPARE(db.checkEntries(currentCheckId(db)).first().count, 7);
        QVERIFY(db.setCheckEntryCount(id, 0)); // zero is allowed, the row stays
        QCOMPARE(db.checkEntries(currentCheckId(db)).first().count, 0);
        expectWarning();
        QVERIFY(!db.setCheckEntryCount(id, -1));
        QCOMPARE(db.checkEntries(currentCheckId(db)).first().count, 0);
    }

    void clearCheck()
    {
        Database db(m_path);
        QVERIFY(db.open());
        const qint64 itemId = db.insertMenuItem(beer());
        for (int i = 0; i < 3; ++i) {
            CheckEntryData entry;
            entry.item = *db.menuItem(itemId);
            QVERIFY(db.insertCheckEntry(currentCheckId(db), entry) > 0);
        }
        QVERIFY(db.clearCheck(currentCheckId(db)));
        QVERIFY(db.checkEntries(currentCheckId(db)).isEmpty());
        QCOMPARE(db.menuItems().size(), 1); // the configured items are untouched
    }

    void deletingMenuItemKeepsCheckSnapshot()
    {
        Database db(m_path);
        QVERIFY(db.open());
        const qint64 itemId = db.insertMenuItem(beer());
        CheckEntryData entry;
        entry.item = *db.menuItem(itemId);
        entry.count = 2;
        QVERIFY(db.insertCheckEntry(currentCheckId(db), entry) > 0);

        QVERIFY(db.removeMenuItem(itemId));
        const QList<CheckEntryData> entries = db.checkEntries(currentCheckId(db));
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().item.id, -1);
        QCOMPARE(entries.first().item.name, QStringLiteral("Pilsner Urquell"));
        QCOMPARE(entries.first().count, 2);
    }

    void editingMenuItemDoesNotChangeCheckSnapshot()
    {
        Database db(m_path);
        QVERIFY(db.open());
        const qint64 itemId = db.insertMenuItem(beer());
        CheckEntryData entry;
        entry.item = *db.menuItem(itemId);
        QVERIFY(db.insertCheckEntry(currentCheckId(db), entry) > 0);

        MenuItemData edited = *db.menuItem(itemId);
        edited.name = QStringLiteral("Kozel");
        QVERIFY(db.updateMenuItem(edited));
        QCOMPARE(db.checkEntries(currentCheckId(db)).first().item.name, QStringLiteral("Pilsner Urquell"));
        QCOMPARE(db.checkEntries(currentCheckId(db)).first().item.id, itemId);
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstDatabase)
#include "tst_database.moc"

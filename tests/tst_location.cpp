// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"
#include "testhelpers.h"
#include "legacyschema.h"
#include "locationmodel.h"
#include "sessionmodel.h"

#include <QRegularExpression>
#include <QSignalSpy>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

namespace {

const QString connectionName = QStringLiteral("tst_location_fixture");

QStringList names(const LocationModel &model)
{
    QStringList result;
    for (int row = 0; row < model.rowCount(); ++row)
        result << model.data(model.index(row), LocationModel::NameRole).toString();
    return result;
}

bool selected(const LocationModel &model, int row)
{
    return model.data(model.index(row), LocationModel::SelectedRole).toBool();
}

void expectWarning()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^Database: .*")));
}

} // namespace

class TstLocation : public QObject
{
    Q_OBJECT

private slots:
    void init() { QVERIFY(m_dir.isValid()); m_path = m_dir.filePath(QStringLiteral("test.db")); }
    void cleanup() { QFile::remove(m_path); }

    // ---- the data ----

    void startsEmpty()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QCOMPARE(model.rowCount(), 0);
        QCOMPARE(model.property("count").toInt(), 0);
        QCOMPARE(model.selectedCount(), 0);
        QVERIFY(!model.allSelected());
    }

    void rolesAreNamed()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        const QHash<int, QByteArray> roles = model.roleNames();
        QCOMPARE(roles.value(LocationModel::IdRole), QByteArray("locationId"));
        QCOMPARE(roles.value(LocationModel::NameRole), QByteArray("name"));
        QCOMPARE(roles.value(LocationModel::SelectedRole), QByteArray("selected"));
    }

    void addStoresTheTrimmedName()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
        QSignalSpy countChanged(&model, &LocationModel::countChanged);

        const qint64 id = model.add(QStringLiteral("  U Fleků "));
        QVERIFY(id > 0);
        QCOMPARE(inserted.size(), 1);
        QCOMPARE(countChanged.size(), 1);
        QCOMPARE(names(model), QStringList{QStringLiteral("U Fleků")});
        QCOMPARE(model.data(model.index(0), LocationModel::IdRole).toLongLong(), id);
        QCOMPARE(model.indexOfId(id), 0);
        QCOMPARE(model.get(0).value(QStringLiteral("name")).toString(), QStringLiteral("U Fleků"));

        QCOMPARE(TestHelpers::locations().size(), 1);
        QCOMPARE(TestHelpers::locations().first().name, QStringLiteral("U Fleků"));
        QVERIFY(model.get(5).isEmpty());
    }

    void locationsAreSortedByNameIgnoringCase()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QVERIFY(model.add(QStringLiteral("U Medvídků")) > 0);
        QVERIFY(model.add(QStringLiteral("Bukowski")) > 0);
        QVERIFY(model.add(QStringLiteral("kozlovna")) > 0);
        QVERIFY(model.add(QStringLiteral("Zlý časy")) > 0);
        QCOMPARE(names(model), (QStringList{QStringLiteral("Bukowski"), QStringLiteral("kozlovna"),
                                            QStringLiteral("U Medvídků"), QStringLiteral("Zlý časy")}));

        // a model created later sorts the stored rows the same way
        LocationModel again;
        QCOMPARE(names(again), names(model));
    }

    // ---- validation ----

    void emptyNameIsRejected()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QCOMPARE(model.validate(QString()), int(LocationModel::NameMissing));
        QCOMPARE(model.validate(QStringLiteral("   ")), int(LocationModel::NameMissing));
        QCOMPARE(model.add(QStringLiteral("  ")), qint64(-1));
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(TestHelpers::locations().isEmpty());
    }

    void duplicateNameIsRejectedIgnoringCase()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QVERIFY(model.add(QStringLiteral("U Fleků")) > 0);

        QCOMPARE(model.validate(QStringLiteral("U Fleků")), int(LocationModel::NameTaken));
        QCOMPARE(model.validate(QStringLiteral("  u fleků ")), int(LocationModel::NameTaken));
        QCOMPARE(model.validate(QStringLiteral("U FLEKŮ")), int(LocationModel::NameTaken));
        QCOMPARE(model.validate(QStringLiteral("U Fleků 2")), 0);
        QCOMPARE(model.add(QStringLiteral("u fleků")), qint64(-1));
        QCOMPARE(model.rowCount(), 1);
    }

    void aLocationIsNotADuplicateOfItself()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        const qint64 id = model.add(QStringLiteral("U Fleků"));
        const qint64 other = model.add(QStringLiteral("Bukowski"));
        QCOMPARE(model.validate(QStringLiteral("U Fleků"), id), 0);
        QCOMPARE(model.validate(QStringLiteral("U FLEKŮ"), id), 0);
        QCOMPARE(model.validate(QStringLiteral("U Fleků"), other), int(LocationModel::NameTaken));
    }

    // ---- rename ----

    void renameChangesTheNameAndTheOrder()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        const qint64 a = model.add(QStringLiteral("Alfa"));
        QVERIFY(model.add(QStringLiteral("Beta")) > 0);
        QVERIFY(model.add(QStringLiteral("Gama")) > 0);

        QSignalSpy moved(&model, &QAbstractItemModel::rowsMoved);
        QVERIFY(model.rename(a, QStringLiteral(" Omega ")));
        QCOMPARE(moved.size(), 1);
        QCOMPARE(names(model), (QStringList{QStringLiteral("Beta"), QStringLiteral("Gama"), QStringLiteral("Omega")}));
        QCOMPARE(model.indexOfId(a), 2);

        // the other direction, and a rename that keeps the place
        QVERIFY(model.rename(a, QStringLiteral("Aaa")));
        QCOMPARE(names(model).first(), QStringLiteral("Aaa"));
        QVERIFY(model.rename(a, QStringLiteral("Aab")));
        QCOMPARE(names(model), (QStringList{QStringLiteral("Aab"), QStringLiteral("Beta"), QStringLiteral("Gama")}));
        QCOMPARE(TestHelpers::locations().size(), 3);
        for (const Location &location : TestHelpers::locations()) {
            if (location.id == a)
                QCOMPARE(location.name, QStringLiteral("Aab"));
        }
    }

    void renameKeepsTheCaseChangeOfTheSameName()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        const qint64 id = model.add(QStringLiteral("u fleků"));
        QVERIFY(model.rename(id, QStringLiteral("U Fleků")));
        QCOMPARE(names(model), QStringList{QStringLiteral("U Fleků")});
    }

    void renameRejectsInvalidNames()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        const qint64 a = model.add(QStringLiteral("Alfa"));
        QVERIFY(model.add(QStringLiteral("Beta")) > 0);
        QVERIFY(!model.rename(a, QStringLiteral("  ")));
        QVERIFY(!model.rename(a, QStringLiteral("beta")));
        QVERIFY(!model.rename(9999, QStringLiteral("Gama"))); // there is no such location
        QCOMPARE(names(model), (QStringList{QStringLiteral("Alfa"), QStringLiteral("Beta")}));
    }

    // ---- delete ----

    void removeDeletesOneLocation()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QVERIFY(model.add(QStringLiteral("Alfa")) > 0);
        const qint64 b = model.add(QStringLiteral("Beta"));
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy countChanged(&model, &LocationModel::countChanged);

        QVERIFY(model.remove(b));
        QCOMPARE(removed.size(), 1);
        QCOMPARE(countChanged.size(), 1);
        QCOMPARE(names(model), QStringList{QStringLiteral("Alfa")});
        QCOMPARE(TestHelpers::locations().size(), 1);
        QVERIFY(!model.remove(b)); // already gone
    }

    void aDeletedNameCanBeUsedAgain()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        const qint64 id = model.add(QStringLiteral("Alfa"));
        QVERIFY(model.remove(id));
        QVERIFY(model.add(QStringLiteral("Alfa")) > 0);
    }

    void deletingALocationDoesNotChangeTheSessions()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        const qint64 id = model.add(QStringLiteral("U Fleků"));

        Session session = *db.currentSession();
        QVERIFY(session.start(CheckType::Standard, QDateTime(QDate(2026, 11, 15), QTime(20, 0))));
        session.address = QStringLiteral("U Fleků");
        QVERIFY(session.close(QDateTime(QDate(2026, 11, 15), QTime(23, 0))));
        QVERIFY(db.updateSession(session));

        QVERIFY(model.rename(id, QStringLiteral("U Fleků (Praha)")));
        QCOMPARE(db.session(session.id)->address, QStringLiteral("U Fleků"));
        QVERIFY(model.remove(id));
        QCOMPARE(db.session(session.id)->address, QStringLiteral("U Fleků"));

        SessionModel sessions(&db);
        QCOMPARE(sessions.data(sessions.index(0), SessionModel::LocationRole).toString(), QStringLiteral("U Fleků"));
    }

    // ---- the selection of the selection mode (the same interface as of the sessions) ----

    void toggleSelectsAndDeselectsARow()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QVERIFY(model.add(QStringLiteral("Alfa")) > 0);
        QVERIFY(model.add(QStringLiteral("Beta")) > 0);
        QSignalSpy selection(&model, &LocationModel::selectionChanged);
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);

        model.toggle(1);
        QVERIFY(!selected(model, 0));
        QVERIFY(selected(model, 1));
        QCOMPARE(model.selectedCount(), 1);
        QVERIFY(!model.allSelected());
        QCOMPARE(selection.size(), 1);
        QCOMPARE(changed.size(), 1);
        QCOMPARE(model.get(1).value(QStringLiteral("selected")).toBool(), true);

        model.toggle(1);
        QCOMPARE(model.selectedCount(), 0);
        model.toggle(7); // out of range
        model.toggle(-1);
        QCOMPARE(model.selectedCount(), 0);
    }

    void selectAllSelectsAndThenDeselectsAll()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QVERIFY(model.add(QStringLiteral("Alfa")) > 0);
        QVERIFY(model.add(QStringLiteral("Beta")) > 0);
        QVERIFY(model.add(QStringLiteral("Gama")) > 0);

        model.toggle(0);
        model.selectAll(); // some are selected: select all
        QCOMPARE(model.selectedCount(), 3);
        QVERIFY(model.allSelected());
        model.selectAll(); // all are selected: deselect all
        QCOMPARE(model.selectedCount(), 0);
        QVERIFY(!model.allSelected());
        model.selectAll();
        model.clearSelection();
        QCOMPARE(model.selectedCount(), 0);
    }

    void selectionSurvivesAReSortingAndFollowsTheLocation()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        const qint64 a = model.add(QStringLiteral("Alfa"));
        QVERIFY(model.add(QStringLiteral("Beta")) > 0);
        model.toggle(0); // Alfa
        QVERIFY(model.rename(a, QStringLiteral("Omega")));
        QCOMPARE(model.indexOfId(a), 1);
        QVERIFY(!selected(model, 0));
        QVERIFY(selected(model, 1));
        QCOMPARE(model.selectedCount(), 1);
    }

    void removeSelectedDeletesOnlyTheSelectedRows()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        for (const QString &name : {QStringLiteral("Alfa"), QStringLiteral("Beta"), QStringLiteral("Gama"),
                                    QStringLiteral("Delta")})
            QVERIFY(model.add(name) > 0);
        QVERIFY(!model.removeSelected()); // nothing is selected
        QCOMPARE(model.rowCount(), 4);

        model.toggle(0); // Alfa
        model.toggle(2); // Delta (sorted: Alfa, Beta, Delta, Gama)
        QSignalSpy selection(&model, &LocationModel::selectionChanged);
        QVERIFY(model.removeSelected());
        QCOMPARE(names(model), (QStringList{QStringLiteral("Beta"), QStringLiteral("Gama")}));
        QCOMPARE(TestHelpers::locations().size(), 2);
        QCOMPARE(model.selectedCount(), 0);
        QVERIFY(!selection.isEmpty());
    }

    void removeAllDeletesEverything()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QVERIFY(!model.removeAll()); // nothing to delete
        QVERIFY(model.add(QStringLiteral("Alfa")) > 0);
        QVERIFY(model.add(QStringLiteral("Beta")) > 0);
        model.toggle(0);
        QSignalSpy countChanged(&model, &LocationModel::countChanged);
        QVERIFY(model.removeAll());
        QCOMPARE(model.rowCount(), 0);
        QCOMPARE(model.selectedCount(), 0);
        QVERIFY(!model.allSelected());
        QVERIFY(TestHelpers::locations().isEmpty());
        QVERIFY(!countChanged.isEmpty());
    }

    void aFailedDeletionChangesNothing()
    {
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QVERIFY(model.add(QStringLiteral("Alfa")) > 0);
        QVERIFY(model.add(QStringLiteral("Beta")) > 0);
        // The second row disappears behind the back of the model: the whole deletion is rolled back and the model shows
        // what the database holds
        QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        raw.setDatabaseName(m_path);
        QVERIFY(raw.open());
        {
            QSqlQuery query(raw);
            QVERIFY(query.exec(QStringLiteral("DELETE FROM location WHERE name = 'Beta'")));
        }
        raw.close();
        raw = QSqlDatabase();
        QSqlDatabase::removeDatabase(connectionName);

        expectWarning(); // the failed write of the database
        QVERIFY(!model.removeAll());
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.get(0).value(QStringLiteral("name")).toString(), QStringLiteral("Alfa"));
        QCOMPARE(TestHelpers::locations().size(), 1); // Alfa was not deleted
    }

    // ---- persistence and the migration ----

    void locationsSurviveReopen()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            LocationModel model;
            QVERIFY(model.add(QStringLiteral("U Fleků")) > 0);
            const qint64 b = model.add(QStringLiteral("Bukowski"));
            QVERIFY(model.rename(b, QStringLiteral("Bukowski Bar")));
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        QCOMPARE(names(model), (QStringList{QStringLiteral("Bukowski Bar"), QStringLiteral("U Fleků")}));
        QCOMPARE(model.selectedCount(), 0); // the selection is not stored
    }

    void migrationFromVersion3KeepsTheData()
    {
        qint64 sessionId = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(db.latestSchemaVersion() >= 4);
            Session session = *db.currentSession();
            QVERIFY(session.start(CheckType::Standard, QDateTime(QDate(2026, 11, 15), QTime(20, 0))));
            session.address = QStringLiteral("U Fleků");
            QVERIFY(db.updateSession(session));
            sessionId = session.id;
            QVERIFY(TestHelpers::setSetting(db, QStringLiteral("theme"), QStringLiteral("dark")));
        }

        // Back to the schema of the previous release: no location table, version 3
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QSqlQuery query(raw);
            QVERIFY(query.exec(QStringLiteral("DROP TABLE location")));
            // ... the entries of the beer checks of version 9
            QVERIFY(downgradeBeerChecksToVersion8(raw));
            // ... the beer history of version 6
            QVERIFY(query.exec(QStringLiteral("DROP TABLE beer_record")));
            // ... and the guest columns of versions 5 and 7
            for (const char *column : {"height_cm", "avg_beer_minutes", "avg_edited_at", "beer_grace_minutes",
                                       "sobriety_threshold"})
                QVERIFY(query.exec(QStringLiteral("ALTER TABLE guest DROP COLUMN %1").arg(QLatin1String(column))));
            // ... and the average of the check of version 8
            QVERIFY(query.exec(QStringLiteral("ALTER TABLE guest_check DROP COLUMN avg_beer_minutes")));
            QVERIFY(query.exec(QStringLiteral("ALTER TABLE guest_check DROP COLUMN avg_edited_at")));
            QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = 3")));
            raw.close();
        }
        QSqlDatabase::removeDatabase(connectionName);

        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());
        QVERIFY(TestHelpers::locations().isEmpty());
        QCOMPARE(db.session(sessionId)->address, QStringLiteral("U Fleků"));
        QCOMPARE(TestHelpers::setting(db, QStringLiteral("theme")), std::optional<QString>(QStringLiteral("dark")));
        LocationModel model;
        QVERIFY(model.add(QStringLiteral("U Fleků")) > 0);
        QCOMPARE(TestHelpers::locations().size(), 1);
    }

    void manyLocationsAreHandled()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel model;
        for (int i = 0; i < 200; ++i)
            QVERIFY(model.add(QStringLiteral("Pub %1").arg(i, 3, 10, QLatin1Char('0'))) > 0);
        QCOMPARE(model.rowCount(), 200);
        model.selectAll();
        QVERIFY(model.allSelected());
        QVERIFY(model.removeSelected());
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(TestHelpers::locations().isEmpty());
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstLocation)
#include "tst_location.moc"

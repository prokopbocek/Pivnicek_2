// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "alcoholcalculator.h"
#include "appsettings.h"
#include "beerhistorymodel.h"
#include "beerrecord.h"
#include "primaryitemmodel.h"
#include "beermarks.h"
#include "checkmodel.h"
#include "database.h"
#include "testhelpers.h"
#include "legacyschema.h"
#include "locationmodel.h"
#include "menuitemmodel.h"
#include "notifier.h"
#include "sessioncontroller.h"

#include <QElapsedTimer>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

namespace {

const QString connectionName = QStringLiteral("tst_session_fixture");

const QDateTime evening(QDate(2026, 11, 15), QTime(20, 30));

// Creates a database of schema version 2 (milestones 11-13), as the previous release wrote it: one item, a setting
// and, when requested, a check with entries (which have no check_id yet).
void createVersion2Database(const QString &path, bool withEntries)
{
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
        db.setDatabaseName(path);
        QVERIFY(db.open());
        QSqlQuery query(db);
        QStringList statements = {
            QStringLiteral("CREATE TABLE menu_item (id INTEGER PRIMARY KEY AUTOINCREMENT, category INTEGER NOT NULL, "
                           "name TEXT NOT NULL, price REAL, volume_ml INTEGER, alcohol REAL)"),
            QStringLiteral("CREATE TABLE check_entry (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                           "menu_item_id INTEGER REFERENCES menu_item(id) ON DELETE SET NULL, category INTEGER NOT NULL, "
                           "name TEXT NOT NULL, price REAL, volume_ml INTEGER, alcohol REAL, "
                           "count INTEGER NOT NULL DEFAULT 1, position INTEGER NOT NULL)"),
            QStringLiteral("CREATE INDEX check_entry_position ON check_entry(position)"),
            QStringLiteral("CREATE TABLE setting (key TEXT PRIMARY KEY, value TEXT NOT NULL)"),
            QStringLiteral("INSERT INTO setting (key, value) VALUES ('theme', 'dark')"),
            QStringLiteral("INSERT INTO menu_item (category, name, price, volume_ml, alcohol) "
                           "VALUES (0, 'Kozel', 40, 500, 4.0)"),
        };
        if (withEntries) {
            statements << QStringLiteral("INSERT INTO check_entry (menu_item_id, category, name, price, volume_ml, "
                                         "alcohol, count, position) VALUES (1, 0, 'Kozel', 40, 500, 4.0, 3, 1)")
                       << QStringLiteral("INSERT INTO check_entry (menu_item_id, category, name, price, volume_ml, "
                                         "alcohol, count, position) VALUES (NULL, 2, 'Guláš', NULL, NULL, NULL, 0, 2)");
        }
        statements << QStringLiteral("PRAGMA user_version = 2");
        for (const QString &statement : statements)
            QVERIFY2(query.exec(statement), qPrintable(query.lastError().text()));
        db.close();
    }
    QSqlDatabase::removeDatabase(connectionName);
}

Item beerItem(const QString &name)
{
    Item item = Item::defaults();
    item.name = name;
    return item;
}

// Starts the current session with a beer check of the given beer
void startBeerCheck(Database &db, const Item &beer, int count)
{
    std::optional<Session> session = db.currentSession();
    QVERIFY(session);
    QVERIFY(session->start(CheckType::Beer, evening));
    QVERIFY(db.updateSession(*session));
    std::optional<Check> check = db.guestCheckOf(session->id, session->guestId);
    QVERIFY(check);
    check->type = CheckType::Beer;
    QVERIFY(TestHelpers::storeBeerCheck(db, *check, beer, count));
}

// Closes the current session and creates the next one
void closeCurrentSession(Database &db)
{
    std::optional<Session> session = db.currentSession();
    QVERIFY(session);
    QVERIFY(session->close(evening.addSecs(3600)));
    QVERIFY(db.updateSession(*session));
    QVERIFY(db.ensureCurrentSession());
}

} // namespace

class TstSession : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates)); // the default name has a date
        QVERIFY(m_dir.isValid());
        m_path = m_dir.filePath(QStringLiteral("test.db"));
    }
    void cleanup() { QFile::remove(m_path); }

    // ---- the state machine ----

    void newSessionHasNoDateAndNoName()
    {
        const Session session;
        QCOMPARE(session.state, SessionState::New);
        QVERIFY(!session.date.isValid());
        QVERIFY(session.name.isEmpty());
        QVERIFY(!session.startedAt.isValid());
    }

    void startingGivesDateDefaultNameAndState()
    {
        Session session;
        QVERIFY(session.start(CheckType::Standard, evening));
        QCOMPARE(session.state, SessionState::Active);
        QCOMPARE(session.date, QDate(2026, 11, 15));
        QCOMPARE(session.name, QStringLiteral("2026-11-15"));
        QCOMPARE(session.startedAt, evening);
        QVERIFY(!session.closedAt.isValid());
    }

    void startingKeepsAnExistingName()
    {
        Session session;
        session.name = QStringLiteral("Birthday");
        QVERIFY(session.start(CheckType::Beer, evening));
        QCOMPARE(session.name, QStringLiteral("Birthday"));
    }

    void startingNeedsACheckType()
    {
        Session session;
        QVERIFY(!session.start(CheckType::Unknown, evening));
        QVERIFY(!session.start(CheckType::Standard, QDateTime()));
        QCOMPARE(session.state, SessionState::New);
        QVERIFY(!session.date.isValid());
    }

    void forbiddenTransitions()
    {
        Session session;
        QVERIFY(!session.close(evening)); // a new session has nothing to close
        QCOMPARE(session.state, SessionState::New);

        QVERIFY(session.start(CheckType::Standard, evening));
        QVERIFY(!session.start(CheckType::Beer, evening.addDays(1))); // already started
        QCOMPARE(session.date, QDate(2026, 11, 15));

        QVERIFY(session.close(evening.addSecs(60)));
        QCOMPARE(session.state, SessionState::Closed);
        QCOMPARE(session.closedAt, evening.addSecs(60));
        QVERIFY(!session.close(evening.addSecs(120))); // closed sessions stay closed
        QVERIFY(!session.start(CheckType::Standard, evening));
        QCOMPARE(session.closedAt, evening.addSecs(60));
    }

    void unknownStoredNumbersFallBack()
    {
        QCOMPARE(Session::stateFromInt(7), SessionState::New);
        QCOMPARE(Check::typeFromInt(7), CheckType::Unknown);
        QCOMPARE(Guest::genderFromInt(7), Guest::Gender::Male);
        QCOMPARE(Guest::genderFromInt(0), Guest::Gender::Male);
        QCOMPARE(Guest::genderFromInt(3), Guest::Gender::Male);
        QCOMPARE(Guest::genderFromInt(2), Guest::Gender::Female);
    }

    // ---- a fresh database ----

    void freshDatabaseHasOneGuestAndOneNewSession()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());
        QVERIFY(Database::latestSchemaVersion() >= 3);

        const std::optional<Guest> guest = TestHelpers::firstGuest();
        QVERIFY(guest);
        QVERIFY(guest->name == Guest::defaultName(QStringLiteral("cs")) || guest->name == Guest::defaultName(QStringLiteral("en")));
        QCOMPARE(guest->age, 35);
        QCOMPARE(guest->weightKg, 75.0);
        QCOMPARE(guest->heightCm, 180);
        QCOMPARE(guest->beerGraceMinutes, 10);
        QCOMPARE(guest->avgBeerMinutes, 30.0);
        QVERIFY(!guest->avgEditedAt);
        QCOMPARE(guest->gender, Guest::Gender::Male);

        QCOMPARE(db.sessions().size(), 1);
        const std::optional<Session> session = db.currentSession();
        QVERIFY(session);
        QCOMPARE(session->state, SessionState::New);
        QCOMPARE(session->guestId, guest->id);
        QVERIFY(!session->date.isValid());

        const std::optional<Check> check = db.currentCheck();
        QVERIFY(check);
        QCOMPARE(check->sessionId, session->id);
        QCOMPARE(check->guestId, guest->id);
        QCOMPARE(check->type, CheckType::Unknown);
        QCOMPARE(check->primaryEntryId, qint64(-1));
        QVERIFY(db.checkEntries(check->id).isEmpty());
    }

    void defaultGuestNameFollowsTheLanguage()
    {
        QCOMPARE(Guest::defaultName(QStringLiteral("cs")), QStringLiteral("Host"));
        QCOMPARE(Guest::defaultName(QStringLiteral("en")), QStringLiteral("Guest"));
        QCOMPARE(Guest::defaultName(QString()), QStringLiteral("Guest"));
    }

    void openingAgainDoesNotCreateAnotherSession()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(db.ensureCurrentSession());
        QCOMPARE(db.sessions().size(), 1);
        QVERIFY(TestHelpers::firstGuest());
    }

    void sessionAndStandardCheckSurviveReopen()
    {
        qint64 checkId = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            const qint64 itemId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
            std::optional<Session> session = db.currentSession();
            QVERIFY(session->start(CheckType::Standard, evening));
            session->address = QStringLiteral("U Fleků");
            QVERIFY(db.updateSession(*session));
            Check check = *db.currentCheck();
            check.type = CheckType::Standard;
            QVERIFY(db.updateGuestCheck(check));
            checkId = check.id;
            Entry entry;
            TestHelpers::setItem(entry, *TestHelpers::item(itemId));
            entry.count = 4;
            QVERIFY(db.insertCheckEntry(checkId, entry) > 0);
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QCOMPARE(db.sessions().size(), 1);
        const std::optional<Session> session = db.currentSession();
        QVERIFY(session);
        QCOMPARE(session->state, SessionState::Active);
        QCOMPARE(session->name, QStringLiteral("2026-11-15"));
        QCOMPARE(session->date, QDate(2026, 11, 15));
        QCOMPARE(session->address, QStringLiteral("U Fleků"));
        QCOMPARE(session->startedAt, evening);
        QCOMPARE(db.currentCheck()->id, checkId);
        QCOMPARE(db.currentCheck()->type, CheckType::Standard);
        QCOMPARE(db.checkEntries(checkId).size(), 1);
        QCOMPARE(db.checkEntries(checkId).first().count, 4);
    }

    // ---- sessions one after another ----

    void closingASessionCreatesANewOne()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 first = db.currentSession()->id;
        const qint64 firstCheck = db.currentCheck()->id;
        startBeerCheck(db, beerItem(QStringLiteral("Kozel")), 2);
        if (QTest::currentTestFailed())
            return;
        closeCurrentSession(db);
        if (QTest::currentTestFailed())
            return;

        QCOMPARE(db.sessions().size(), 2);
        const std::optional<Session> closed = db.session(first);
        QVERIFY(closed);
        QCOMPARE(closed->state, SessionState::Closed);
        QCOMPARE(closed->closedAt, evening.addSecs(3600));

        const std::optional<Session> current = db.currentSession();
        QVERIFY(current);
        QVERIFY(current->id != first);
        QCOMPARE(current->state, SessionState::New);
        QCOMPARE(current->guestId, closed->guestId); // the same implicit guest
        QCOMPARE(db.currentCheck()->type, CheckType::Unknown);
        QVERIFY(db.currentCheck()->id != firstCheck);
        // nothing is lost: the closed session keeps its check
        QCOMPARE(TestHelpers::primaryEntry(db, db.guestCheck(firstCheck))->count, 2);
        QCOMPARE(TestHelpers::primaryEntry(db, db.guestCheck(firstCheck))->item.name, QStringLiteral("Kozel"));
    }

    void onlyOneSessionIsEverOpen()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        for (int i = 0; i < 3; ++i) {
            startBeerCheck(db, beerItem(QStringLiteral("Kozel")), i);
            if (QTest::currentTestFailed())
                return;
            closeCurrentSession(db);
            if (QTest::currentTestFailed())
                return;
        }
        const QList<Session> sessions = db.sessions();
        QCOMPARE(sessions.size(), 4);
        int open = 0;
        for (const Session &session : sessions)
            open += session.state != SessionState::Closed;
        QCOMPARE(open, 1);
        QCOMPARE(db.currentSession()->id, sessions.last().id);
    }

    void closingAndCreatingIsAtomicInsideATransaction()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        startBeerCheck(db, beerItem(QStringLiteral("Kozel")), 1);
        if (QTest::currentTestFailed())
            return;
        QVERIFY(db.beginTransaction());
        Session session = *db.currentSession();
        QVERIFY(session.close(evening));
        QVERIFY(db.updateSession(session));
        QVERIFY(db.ensureCurrentSession()); // joins the open transaction
        db.rollbackTransaction();

        QCOMPARE(db.sessions().size(), 1);
        QCOMPARE(db.currentSession()->state, SessionState::Active);
    }

    // ---- the guest ----

    void guestRoundTrip()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Guest guest = *TestHelpers::firstGuest();
        guest.name = QStringLiteral("Prokop");
        guest.age = 42;
        guest.gender = Guest::Gender::Female;
        guest.weightKg = 81.5;
        guest.heightCm = 171;
        guest.beerGraceMinutes = 0;
        guest.avgBeerMinutes = 45;
        guest.avgEditedAt = 1763400000000;
        QVERIFY(TestHelpers::updateGuest(guest));

        const std::optional<Guest> loaded = TestHelpers::guest(guest.id);
        QVERIFY(loaded);
        QCOMPARE(loaded->name, QStringLiteral("Prokop"));
        QCOMPARE(loaded->age, 42);
        QCOMPARE(loaded->gender, Guest::Gender::Female);
        QCOMPARE(loaded->weightKg, 81.5);
        QCOMPARE(loaded->heightCm, 171);
        QCOMPARE(loaded->beerGraceMinutes, 0);
        QCOMPARE(loaded->avgBeerMinutes, 45.0);
        QCOMPARE(loaded->avgEditedAt, std::optional<qint64>(1763400000000));

        guest.avgEditedAt.reset();
        QVERIFY(TestHelpers::updateGuest(guest));
        QVERIFY(!TestHelpers::guest(guest.id)->avgEditedAt);
    }

    // ---- deleting ----

    void deletingASessionDeletesItsCheckAndEntriesOnly()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 itemId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        const qint64 sessionId = db.currentSession()->id;
        const qint64 checkId = db.currentCheck()->id;
        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(itemId));
        QVERIFY(db.insertCheckEntry(checkId, entry) > 0);
        QVERIFY(db.insertCheckEntry(checkId, entry) > 0);
        {
            Session session = *db.currentSession();
            QVERIFY(session.start(CheckType::Standard, evening));
            QVERIFY(db.updateSession(session));
        }
        closeCurrentSession(db);
        if (QTest::currentTestFailed())
            return;
        QCOMPARE(db.sessions().size(), 2);
        const qint64 otherCheck = db.currentCheck()->id;
        QVERIFY(db.insertCheckEntry(otherCheck, entry) > 0);

        QVERIFY(db.removeSession(sessionId));
        QVERIFY(!db.session(sessionId));
        QVERIFY(!db.guestCheck(checkId));
        QVERIFY(db.checkEntries(checkId).isEmpty());
        QCOMPARE(db.sessions().size(), 1);
        QCOMPARE(db.checkEntries(otherCheck).size(), 1); // another check is untouched
        QCOMPARE(TestHelpers::items().size(), 1);               // so are the configured items
        QVERIFY(TestHelpers::firstGuest());                          // and the guest
    }

    void removingAMissingSessionFails()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^Database: .*")));
        QVERIFY(!db.removeSession(12345));
        QCOMPARE(db.sessions().size(), 1);
    }

    void deletingAMenuItemKeepsTheSnapshots()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 itemId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        const qint64 otherId = TestHelpers::addItem(beerItem(QStringLiteral("Budvar")));
        Entry entry;
        TestHelpers::setItem(entry, *TestHelpers::item(otherId));
        QVERIFY(db.insertCheckEntry(db.currentCheck()->id, entry) > 0);
        startBeerCheck(db, *TestHelpers::item(itemId), 5);
        if (QTest::currentTestFailed())
            return;

        QVERIFY(TestHelpers::removeItem(itemId));
        QVERIFY(TestHelpers::removeItem(otherId));
        const Check check = *db.currentCheck();
        const std::optional<Entry> primary = TestHelpers::primaryEntry(db, check);
        QVERIFY(primary);
        QCOMPARE(primary->itemId, -1);
        QCOMPARE(primary->item.name, QStringLiteral("Kozel"));
        QCOMPARE(*primary->item.volumeMl, 500);
        QCOMPARE(db.checkEntries(check.id).first().itemId, -1);
        QCOMPARE(db.checkEntries(check.id).first().item.name, QStringLiteral("Budvar")); // the entry added first
    }

    // ---- the beer check and "the last beer of the guest" ----

    void beerCheckRoundTrip()
    {
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 itemId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        Item beer = *TestHelpers::item(itemId);
        beer.price = 39.5;
        startBeerCheck(db, beer, 12);
        if (QTest::currentTestFailed())
            return;

        Database again(m_path);
        QVERIFY(again.open());
        const std::optional<Check> check = again.currentCheck();
        QVERIFY(check);
        QCOMPARE(check->type, CheckType::Beer);
        const std::optional<Entry> primary = TestHelpers::primaryEntry(again, check);
        QVERIFY(primary);
        QCOMPARE(primary->count, 12);
        QCOMPARE(primary->itemId, itemId);
        QCOMPARE(primary->item.category, ItemCategory::Beer);
        QCOMPARE(primary->item.name, QStringLiteral("Kozel"));
        QCOMPARE(*primary->item.price, 39.5);
        QCOMPARE(*primary->item.volumeMl, 500);
        QCOMPARE(*primary->item.alcohol, 4.7);
    }

    void lastBeerIsNothingForANewGuest()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(!TestHelpers::lastBeer(db, TestHelpers::firstGuest()->id));
    }

    void lastBeerIsTheBeerOfTheLatestBeerCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 guestId = TestHelpers::firstGuest()->id;
        const qint64 kozel = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        const qint64 plzen = TestHelpers::addItem(beerItem(QStringLiteral("Plzeň")));

        startBeerCheck(db, *TestHelpers::item(kozel), 3);
        if (QTest::currentTestFailed())
            return;
        closeCurrentSession(db);
        if (QTest::currentTestFailed())
            return;
        QCOMPARE(TestHelpers::lastBeer(db, guestId)->id, kozel);

        startBeerCheck(db, *TestHelpers::item(plzen), 1);
        if (QTest::currentTestFailed())
            return;
        closeCurrentSession(db);
        if (QTest::currentTestFailed())
            return;
        QCOMPARE(TestHelpers::lastBeer(db, guestId)->id, plzen);
        QCOMPARE(TestHelpers::lastBeer(db, guestId)->name, QStringLiteral("Plzeň"));

        // a standard check or a new session does not change it
        Session session = *db.currentSession();
        QVERIFY(session.start(CheckType::Standard, evening));
        QVERIFY(db.updateSession(session));
        Check check = *db.currentCheck();
        check.type = CheckType::Standard;
        QVERIFY(db.updateGuestCheck(check));
        QCOMPARE(TestHelpers::lastBeer(db, guestId)->id, plzen);
    }

    void lastBeerIsNothingWhenItsItemWasDeleted()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 guestId = TestHelpers::firstGuest()->id;
        const qint64 kozel = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        const qint64 plzen = TestHelpers::addItem(beerItem(QStringLiteral("Plzeň")));
        startBeerCheck(db, *TestHelpers::item(kozel), 3);
        if (QTest::currentTestFailed())
            return;
        closeCurrentSession(db);
        if (QTest::currentTestFailed())
            return;
        startBeerCheck(db, *TestHelpers::item(plzen), 1);
        if (QTest::currentTestFailed())
            return;

        QVERIFY(TestHelpers::removeItem(plzen));
        QVERIFY(!TestHelpers::lastBeer(db, guestId)); // not the one before: only the last beer counts
    }

    void lastBeerIgnoresABeerCheckWithoutABeer()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 guestId = TestHelpers::firstGuest()->id;
        // a beer check whose beer was never chosen
        Session session = *db.currentSession();
        QVERIFY(session.start(CheckType::Beer, evening));
        QVERIFY(db.updateSession(session));
        Check check = *db.currentCheck();
        check.type = CheckType::Beer;
        QVERIFY(db.updateGuestCheck(check));
        QVERIFY(!TestHelpers::lastBeer(db, guestId));
    }

    // ---- the check model follows the check ----

    void checkModelShowsTheEntriesOfTheCurrentCheckOnly()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 itemId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        CheckModel model(&db);
        QCOMPARE(model.checkId(), db.currentCheck()->id);
        QVERIFY(model.addMenuItem(itemId));
        QCOMPARE(model.rowCount(), 1);
        const qint64 firstCheck = model.checkId();

        // the old session is closed, a new one is created
        Session session = *db.currentSession();
        QVERIFY(session.start(CheckType::Standard, evening));
        QVERIFY(session.close(evening));
        QVERIFY(db.updateSession(session));
        QVERIFY(db.ensureCurrentSession());
        model.setCheckId(db.currentCheck()->id);
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(model.addMenuItem(itemId));
        QVERIFY(model.addMenuItem(itemId));
        QCOMPARE(model.rowCount(), 2);

        model.setCheckId(firstCheck);
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(db.checkEntries(db.currentCheck()->id).size(), 2);
    }

    // ---- the upgrade from schema version 2 ----

    void upgradeWithoutEntriesStartsWithANewSession()
    {
        createVersion2Database(m_path, false);
        if (QTest::currentTestFailed())
            return;
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());
        QCOMPARE(db.sessions().size(), 1);
        QCOMPARE(db.currentSession()->state, SessionState::New);
        QCOMPARE(db.currentCheck()->type, CheckType::Unknown);
        QVERIFY(db.checkEntries(db.currentCheck()->id).isEmpty());
        // the old data is intact
        QCOMPARE(TestHelpers::items().size(), 1);
        QCOMPARE(TestHelpers::setting(db, QStringLiteral("theme")), std::optional<QString>(QStringLiteral("dark")));
    }

    void upgradeWithEntriesMakesThemTheStandardCheckOfAnActiveSession()
    {
        createVersion2Database(m_path, true);
        if (QTest::currentTestFailed())
            return;
        const QDate before = QDate::currentDate();
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const QDate after = QDate::currentDate();
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());

        QCOMPARE(db.sessions().size(), 1);
        const Session session = *db.currentSession();
        QCOMPARE(session.state, SessionState::Active);
        QVERIFY(session.date == before || session.date == after);
        QCOMPARE(session.name, Session::defaultName(session.date)); // named by the date of the upgrade
        QVERIFY(session.startedAt.isValid());

        const Check check = *db.currentCheck();
        QCOMPARE(check.type, CheckType::Standard);
        QCOMPARE(check.sessionId, session.id);
        QCOMPARE(check.guestId, TestHelpers::firstGuest()->id);
        const QList<Entry> entries = db.checkEntries(check.id);
        QCOMPARE(entries.size(), 2);
        QCOMPARE(entries.at(0).item.name, QStringLiteral("Kozel"));
        QCOMPARE(entries.at(0).count, 3);
        QCOMPARE(entries.at(0).itemId, qint64(1));
        QCOMPARE(entries.at(1).item.name, QStringLiteral("Guláš"));
        QCOMPARE(entries.at(1).count, 0);
        QCOMPARE(TestHelpers::items().size(), 1);
        QCOMPARE(TestHelpers::setting(db, QStringLiteral("theme")), std::optional<QString>(QStringLiteral("dark")));

        // a second start does not change anything
        Database again(m_path);
        QVERIFY(again.open());
        QCOMPARE(again.sessions().size(), 1);
        QCOMPARE(again.currentSession()->id, session.id);
        QCOMPARE(again.checkEntries(check.id).size(), 2);
    }

    void checkModelWorksAfterTheUpgrade()
    {
        createVersion2Database(m_path, true);
        if (QTest::currentTestFailed())
            return;
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.data(model.index(0, 0), CheckModel::CountRole).toInt(), 3);
        QVERIFY(model.increment(0));
        QVERIFY(model.decrement(1)); // 0 -> the entry is removed
        QCOMPARE(model.rowCount(), 1);
    }

    // ---- the life cycle on the check screen (SessionController) ----

    void controllerStartsInTheNewState()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(!controller.isStarted());
        QVERIFY(controller.name().isEmpty());
        QVERIFY(!controller.newSession()); // a new session has nothing to close
        QCOMPARE(db.sessions().size(), 1);
        QCOMPARE(db.currentSession()->state, SessionState::New);
    }

    void renamingTheActiveSessionTrimsStoresAndKeepsTheRest()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 location = TestHelpers::addLocation(QStringLiteral("Pivnice"));
        QVERIFY(controller.startStandardCheck(location));
        const Session before = *db.currentSession();
        QSignalSpy changed(&controller, &SessionController::changed);

        QVERIFY(controller.renameSession(QStringLiteral("  Friday night \t")));
        QCOMPARE(controller.name(), QStringLiteral("Friday night"));
        QCOMPARE(changed.count(), 1);
        const Session after = *db.currentSession();
        QCOMPARE(after.name, QStringLiteral("Friday night"));
        QCOMPARE(after.date, before.date);
        QCOMPARE(after.address, before.address);
        QCOMPARE(after.state, SessionState::Active);

        QVERIFY(controller.renameSession(QStringLiteral("Friday night "))); // the same name: nothing to store
        QCOMPARE(changed.count(), 1);
    }

    void renamingRejectsAnEmptyNameAndTheNewState()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(!controller.renameSession(QStringLiteral("Name"))); // the new session is not editable
        QVERIFY(db.currentSession()->name.isEmpty());

        QVERIFY(controller.startStandardCheck());
        const QString name = controller.name();
        QVERIFY(!controller.renameSession(QString()));
        QVERIFY(!controller.renameSession(QStringLiteral(" \t ")));
        QCOMPARE(controller.name(), name);
        QCOMPARE(db.currentSession()->name, name);
    }

    void renamedSessionKeepsItsNameAfterReopen()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            QVERIFY(controller.startStandardCheck());
            QVERIFY(controller.renameSession(QStringLiteral("Birthday")));
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QCOMPARE(controller.name(), QStringLiteral("Birthday"));
    }

    void startingAStandardCheckGivesTheSessionItsNameAndType()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QSignalSpy changed(&controller, &SessionController::changed);

        const QString before = QDate::currentDate().toString(Qt::ISODate);
        QVERIFY(controller.startStandardCheck());
        const QString after = QDate::currentDate().toString(Qt::ISODate);
        QCOMPARE(changed.count(), 1);
        QVERIFY(controller.isStarted());
        QVERIFY(controller.name() == before || controller.name() == after); // the default name is the date

        const std::optional<Session> session = db.currentSession();
        QVERIFY(session);
        QCOMPARE(session->state, SessionState::Active);
        QCOMPARE(session->name, controller.name());
        QVERIFY(session->date.isValid());
        QCOMPARE(db.currentCheck()->type, CheckType::Standard);
        QVERIFY(!controller.startStandardCheck()); // it cannot be started twice
        QCOMPARE(changed.count(), 1);
    }

    void startingWithALocationNamesTheSessionAfterIt()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 location = TestHelpers::addLocation(QStringLiteral("U Fleků"));

        QVERIFY(controller.startStandardCheck(location));
        const QString date = QDate::currentDate().toString(Qt::ISODate);
        const QString suffix = QStringLiteral("U Fleků - ");
        QVERIFY(controller.name().startsWith(suffix));
        QCOMPARE(controller.name().size(), suffix.size() + date.size());
        const std::optional<Session> session = db.currentSession();
        QCOMPARE(session->address, QStringLiteral("U Fleků"));
        QCOMPARE(session->name, controller.name());
        QCOMPARE(TestHelpers::setting(db, DatabaseMapping::lastLocationKey()).value_or(QString()), QString::number(location));
    }

    void startingWithoutALocationKeepsTheDateOnlyName()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        TestHelpers::addLocation(QStringLiteral("U Fleků"));

        QVERIFY(controller.startStandardCheck());
        QCOMPARE(controller.name().size(), QDate::currentDate().toString(Qt::ISODate).size());
        QVERIFY(db.currentSession()->address.isEmpty());
        QVERIFY(!TestHelpers::setting(db, DatabaseMapping::lastLocationKey())); // skipping does not remember anything
    }

    void startingABeerCheckWithALocation()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 location = TestHelpers::addLocation(QStringLiteral("Pivnice"));
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));

        QVERIFY(controller.startBeerCheck(beerId, location));
        QVERIFY(controller.isBeerCheck());
        QVERIFY(controller.name().startsWith(QStringLiteral("Pivnice - ")));
        QCOMPARE(db.currentSession()->address, QStringLiteral("Pivnice"));
        QCOMPARE(TestHelpers::setting(db, DatabaseMapping::lastLocationKey()).value_or(QString()), QString::number(location));
    }

    void skippingAfterAnOkLeavesTheLastLocation()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 location = TestHelpers::addLocation(QStringLiteral("Pivnice"));

        QVERIFY(controller.startStandardCheck(location));
        QVERIFY(model.addMenuItem(TestHelpers::addItem(beerItem(QStringLiteral("Kozel")))));
        QVERIFY(controller.newSession());
        QVERIFY(controller.startStandardCheck()); // Skip
        QCOMPARE(TestHelpers::setting(db, DatabaseMapping::lastLocationKey()).value_or(QString()), QString::number(location));
        QVERIFY(db.currentSession()->address.isEmpty());
    }

    void startingWithAnUnknownLocationChangesNothing()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));

        QVERIFY(!controller.startStandardCheck(12345));
        QVERIFY(!controller.startBeerCheck(beerId, 12345));
        QVERIFY(!controller.isStarted());
        QCOMPARE(db.currentSession()->state, SessionState::New);
        QVERIFY(!TestHelpers::setting(db, DatabaseMapping::lastLocationKey()));
    }

    void theChoiceOffersTheLastLocationOrTheFirstOne()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        LocationModel locations;
        QCOMPARE(locations.defaultLocationId(), -1); // no locations: no dialog

        const qint64 zlaty = locations.add(QStringLiteral("Zlatý tygr"));
        const qint64 fleku = locations.add(QStringLiteral("U Fleků"));
        QCOMPARE(locations.defaultLocationId(), fleku); // never chosen: the first one of the (sorted) list

        QVERIFY(controller.startStandardCheck(zlaty));
        QCOMPARE(locations.defaultLocationId(), zlaty); // the last chosen one

        QVERIFY(locations.remove(zlaty));
        QCOMPARE(locations.defaultLocationId(), fleku); // deleted: the first one again
        QVERIFY(locations.remove(fleku));
        QCOMPARE(locations.defaultLocationId(), -1);
    }

    void theLastLocationSurvivesARestart()
    {
        qint64 location = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            TestHelpers::addLocation(QStringLiteral("A"));
            location = TestHelpers::addLocation(QStringLiteral("B"));
            QVERIFY(controller.startStandardCheck(location));
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        LocationModel locations;
        QCOMPARE(locations.defaultLocationId(), location);
    }

    void fullCycleNewStandardNewSession()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);

        for (int round = 0; round < 3; ++round) {
            QVERIFY(!controller.isStarted());
            QCOMPARE(model.rowCount(), 0); // the new session has an empty check
            QVERIFY(controller.startStandardCheck());

            const qint64 itemId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
            QVERIFY(model.addMenuItem(itemId));
            QVERIFY(model.increment(0));
            QCOMPARE(model.rowCount(), 1);

            const qint64 sessionId = db.currentSession()->id;
            const qint64 checkId = db.currentCheck()->id;
            QVERIFY(controller.newSession());
            QVERIFY(!controller.isStarted());
            QVERIFY(controller.name().isEmpty());
            QCOMPARE(model.rowCount(), 0);

            // nothing was lost: the closed session keeps its check and entries
            const std::optional<Session> closed = db.session(sessionId);
            QVERIFY(closed);
            QCOMPARE(closed->state, SessionState::Closed);
            QVERIFY(closed->closedAt.isValid());
            QCOMPARE(db.checkEntries(checkId).size(), 1);
            QCOMPARE(db.checkEntries(checkId).first().count, 2); // starts at 1, one "+"
            QCOMPARE(db.currentSession()->state, SessionState::New);
            QCOMPARE(db.currentCheck()->type, CheckType::Unknown);
            QCOMPARE(db.sessions().size(), round + 2);
        }
    }

    void sessionStateSurvivesARestartInEveryState()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            QVERIFY(controller.startStandardCheck());
        }
        QString name;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            QVERIFY(controller.isStarted()); // Active after a restart
            name = controller.name();
            QVERIFY(!name.isEmpty());
            QVERIFY(model.addMenuItem(TestHelpers::addItem(beerItem(QStringLiteral("Kozel"))))); // an empty one is deleted
            QVERIFY(controller.newSession());
        }
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            QVERIFY(!controller.isStarted()); // New after a restart
            QCOMPARE(db.sessions().size(), 2);
            QCOMPARE(db.sessions().first().name, name); // the closed one is still there
        }
    }

    void failedTransitionsChangeNothing()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.startStandardCheck());
        const Session before = *db.currentSession();
        QVERIFY(!controller.startStandardCheck());
        const Session after = *db.currentSession();
        QCOMPARE(after.id, before.id);
        QCOMPARE(after.startedAt, before.startedAt);
        QCOMPARE(db.sessions().size(), 1);
    }

    // ---- empty sessions are not saved (milestone 21, SPEC.MD 3.11.1) ----

    void aNewSessionOnAnEmptyStandardCheckDeletesTheSession()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QSignalSpy closed(&controller, &SessionController::sessionClosed);

        for (int round = 0; round < 3; ++round) {
            QVERIFY(controller.startStandardCheck());
            const qint64 sessionId = db.currentSession()->id;
            const qint64 checkId = db.currentCheck()->id;
            QVERIFY(controller.newSession());

            QVERIFY(!controller.isStarted());
            QCOMPARE(db.sessions().size(), 1); // only the fresh one, nothing piles up
            QCOMPARE(db.currentSession()->state, SessionState::New);
            QVERIFY(db.currentSession()->id != sessionId);
            QVERIFY(!db.session(sessionId));
            QVERIFY(!db.guestCheck(checkId)); // the check went with the session
            QCOMPARE(db.currentCheck()->type, CheckType::Unknown);
            QCOMPARE(model.rowCount(), 0);
        }
        QCOMPARE(closed.count(), 0);
        QVERIFY(db.closedSessions().isEmpty());
    }

    void aRowWithCounterZeroStillCountsAsAnEntry()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QSignalSpy closed(&controller, &SessionController::sessionClosed);

        QVERIFY(controller.startStandardCheck());
        QVERIFY(model.addMenuItem(TestHelpers::addItem(beerItem(QStringLiteral("Kozel")))));
        QCOMPARE(model.data(model.index(0), CheckModel::CountRole).toInt(), 1); // a new row starts at 1 (3.17 point 8)
        QVERIFY(model.decrement(0)); // "-" at 1 gives 0, and the row is still an entry (Q19)
        QCOMPARE(model.data(model.index(0), CheckModel::CountRole).toInt(), 0);
        QCOMPARE(model.rowCount(), 1);
        QVERIFY(controller.newSession());
        QCOMPARE(closed.count(), 1);
        QCOMPARE(db.closedSessions().size(), 1);
    }

    void aNewSessionOnABeerCheckWithoutABeerDeletesTheSession()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QSignalSpy closed(&controller, &SessionController::sessionClosed);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));

        QVERIFY(controller.startBeerCheck(beerId));
        const qint64 sessionId = db.currentSession()->id;
        QVERIFY(controller.newSession());
        QCOMPARE(closed.count(), 0);
        QVERIFY(!controller.isStarted());
        QVERIFY(!db.session(sessionId));
        QCOMPARE(db.sessions().size(), 1);

        // a beer that was counted and taken back leaves the check empty again
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.addBeer());
        QVERIFY(controller.removeLastBeer());
        QVERIFY(controller.newSession());
        QCOMPARE(closed.count(), 0);
        QCOMPARE(db.sessions().size(), 1);
        QVERIFY(!TestHelpers::lastBeer(db, TestHelpers::firstGuest()->id)); // a deleted check is not "the last beer check"
    }

    void aSessionWithAnEntryOrABeerIsClosedAsBefore()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QSignalSpy closed(&controller, &SessionController::sessionClosed);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));

        QVERIFY(controller.startStandardCheck());
        QVERIFY(model.addMenuItem(beerId));
        QVERIFY(controller.newSession());
        QCOMPARE(closed.count(), 1);

        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.addBeer());
        QVERIFY(controller.newSession());
        QCOMPARE(closed.count(), 2);
        QCOMPARE(db.closedSessions().size(), 2);
        QCOMPARE(db.sessions().size(), 3);
    }

    // ---- the beer check (SessionController, PrimaryItemModel) ----

    void startingABeerCheckStoresTheBeerAsASnapshot()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(!controller.isBeerCheck());
        QVERIFY(!controller.startBeerCheck(12345)); // no such item
        QVERIFY(!controller.isStarted());

        Item food;
        food.category = ItemCategory::Food;
        food.name = QStringLiteral("Guláš");
        const qint64 foodId = TestHelpers::addItem(food);
        QVERIFY(!controller.startBeerCheck(foodId)); // only a beer can be chosen
        QVERIFY(!controller.isStarted());

        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QSignalSpy changed(&controller, &SessionController::changed);
        QVERIFY(controller.startBeerCheck(beerId));
        QCOMPARE(changed.count(), 1);
        QVERIFY(controller.isStarted());
        QVERIFY(controller.isBeerCheck());
        QCOMPARE(controller.beerName(), QStringLiteral("Kozel"));
        QCOMPARE(controller.beerVolumeMl().toInt(), 500);
        QCOMPARE(controller.beerAlcohol().toDouble(), 4.7);
        QCOMPARE(controller.beerCount(), 0);
        QCOMPARE(controller.checkId(), db.currentCheck()->id);
        QCOMPARE(db.currentSession()->state, SessionState::Active);
        QCOMPARE(db.currentCheck()->type, CheckType::Beer);
        QCOMPARE(TestHelpers::primaryEntry(db, db.currentCheck())->item.name, QStringLiteral("Kozel"));
        QCOMPARE(TestHelpers::primaryEntry(db, db.currentCheck())->itemId, beerId);

        QVERIFY(!controller.startBeerCheck(beerId)); // it cannot be started twice
        QVERIFY(!controller.startStandardCheck());
        QCOMPARE(changed.count(), 1);
    }

    void aStandardCheckIsNotABeerCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.startStandardCheck());
        QVERIFY(!controller.isBeerCheck());
        QVERIFY(!controller.addBeer());
        QVERIFY(!controller.removeLastBeer());
        QCOMPARE(controller.beerCount(), 0);
    }

    void theCounterIsStoredAtOnceAndNeverGoesBelowZero()
    {
        qint64 checkId = -1;
        qint64 beerId = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
            CheckModel model(&db);
            SessionController controller(&db, &model);
            QVERIFY(!controller.addBeer()); // the new state has no beer check
            QVERIFY(controller.startBeerCheck(beerId));
            QVERIFY(!controller.removeLastBeer()); // nothing to take back
            for (int i = 0; i < 7; ++i)
                QVERIFY(controller.addBeer());
            QCOMPARE(controller.beerCount(), 7);
            QCOMPARE(TestHelpers::primaryEntry(db, db.currentCheck())->count, 7); // stored, not only remembered
            QVERIFY(controller.removeLastBeer());
            QCOMPARE(controller.beerCount(), 6);
            QCOMPARE(TestHelpers::primaryEntry(db, db.currentCheck())->count, 6);
            checkId = controller.checkId();
        }
        // killed and started again: the same check with the same counter
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.isBeerCheck());
        QCOMPARE(controller.checkId(), checkId);
        QCOMPARE(controller.beerCount(), 6);
        QCOMPARE(controller.beerName(), QStringLiteral("Kozel"));
    }

    void aClosedBeerCheckKeepsItsCounterAndTheNextSessionIsNew()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.addBeer());
        QVERIFY(controller.addBeer());
        const qint64 closedCheckId = controller.checkId();
        QVERIFY(controller.newSession());

        QVERIFY(!controller.isBeerCheck());
        QVERIFY(!controller.addBeer());
        QCOMPARE(controller.beerCount(), 0);
        QVERIFY(controller.checkId() != closedCheckId);
        QCOMPARE(TestHelpers::primaryEntry(db, db.guestCheck(closedCheckId))->count, 2);
        QCOMPARE(db.guestCheck(closedCheckId)->type, CheckType::Beer);
    }

    void theBeerSelectionListsTheBeersOnly()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        MenuItemModel items;
        PrimaryItemModel beers(&db, &items);
        QCOMPARE(beers.rowCount(), 0);
        QCOMPARE(beers.defaultItemId(), qint64(-1));

        QVERIFY(items.addItem(ItemCategory::Drink, QStringLiteral("Cola"), QVariant(), 330, 0) > 0);
        QCOMPARE(beers.rowCount(), 0); // a drink is not a beer: the list shows the selected category (beer)
        QCOMPARE(beers.offeredCount(), 1);
        QVERIFY(beers.defaultItemId() > 0); // but a beer check offers it as its primary item
        beers.setCategory(ItemCategory::Drink);
        QCOMPARE(beers.rowCount(), 1);
        beers.setCategory(ItemCategory::Beer);

        const qint64 kozel = items.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0);
        const qint64 budvar = items.addItem(ItemCategory::Beer, QStringLiteral("Budvar"), QVariant(), 500, 4.0);
        QCOMPARE(beers.rowCount(), 2);
        QCOMPARE(beers.indexOfId(budvar), 0); // by name
        QCOMPARE(beers.indexOfId(kozel), 1);
        QCOMPARE(beers.indexOfId(99999), -1);
        QCOMPARE(beers.data(beers.index(0, 0), MenuItemModel::NameRole).toString(), QStringLiteral("Budvar"));
        QCOMPARE(beers.defaultItemId(), budvar); // never used: the first beer of the menu

        QVERIFY(items.removeItem(budvar));
        QCOMPARE(beers.rowCount(), 1);
        QCOMPARE(beers.defaultItemId(), kozel);
    }

    void theDefaultBeerIsTheLastBeerOfTheGuest()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        MenuItemModel items;
        PrimaryItemModel beers(&db, &items);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 budvar = items.addItem(ItemCategory::Beer, QStringLiteral("Budvar"), QVariant(), 500, 4.0);
        const qint64 kozel = items.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0);
        QCOMPARE(beers.defaultItemId(), budvar);

        // a standard check does not count
        QVERIFY(controller.startStandardCheck());
        QVERIFY(controller.newSession());
        QCOMPARE(beers.defaultItemId(), budvar);

        QVERIFY(controller.startBeerCheck(kozel));
        QVERIFY(controller.addBeer()); // a beer check without a beer is deleted, not closed
        QVERIFY(controller.newSession());
        QCOMPARE(beers.defaultItemId(), kozel); // the last beer of a beer check

        // when that item is deleted the first beer of the menu is offered again
        QVERIFY(items.removeItem(kozel));
        QCOMPARE(beers.defaultItemId(), budvar);
    }

    void theBeerCheckOffersBeerDrinkAndWineAsItsPrimaryItem()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        MenuItemModel items;
        PrimaryItemModel offered(&db, &items);
        QVERIFY(PrimaryItemModel::offersCategory(ItemCategory::Beer));
        QVERIFY(PrimaryItemModel::offersCategory(ItemCategory::Drink));
        QVERIFY(PrimaryItemModel::offersCategory(ItemCategory::Wine));
        QVERIFY(!PrimaryItemModel::offersCategory(ItemCategory::Food));
        QCOMPARE(offered.offeredCount(), 0);
        QCOMPARE(offered.defaultItemId(), qint64(-1));
        QCOMPARE(offered.defaultCategory(), int(ItemCategory::Beer));

        QSignalSpy offeredChanged(&offered, &PrimaryItemModel::offeredCountChanged);
        QVERIFY(items.addItem(ItemCategory::Food, QStringLiteral("Guláš"), QVariant(), QVariant(), QVariant()) > 0);
        QCOMPARE(offered.offeredCount(), 0); // food is not offered
        QCOMPARE(offered.defaultItemId(), qint64(-1));
        const qint64 red = items.addItem(ItemCategory::Wine, QStringLiteral("Red wine"), QVariant(), 100, 13);
        QVERIFY(offeredChanged.count() > 0);
        QCOMPARE(offered.offeredCount(), 1);
        QCOMPARE(offered.defaultItemId(), red);
        QCOMPARE(offered.defaultCategory(), int(ItemCategory::Wine));
        const qint64 rum = items.addItem(ItemCategory::Drink, QStringLiteral("Rum"), QVariant(), 40, 40);
        // the first item of the first non-empty category: beer, drink, wine
        QCOMPARE(offered.defaultItemId(), rum);
        QCOMPARE(offered.defaultCategory(), int(ItemCategory::Drink));
        const qint64 kozel = items.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0);
        QCOMPARE(offered.defaultItemId(), kozel);
        QCOMPARE(offered.offeredCount(), 3);

        // The list shows one category at a time
        QSignalSpy categoryChanged(&offered, &PrimaryItemModel::categoryChanged);
        QCOMPARE(offered.category(), int(ItemCategory::Beer));
        QCOMPARE(offered.rowCount(), 1);
        offered.setCategory(ItemCategory::Wine);
        QCOMPARE(categoryChanged.count(), 1);
        QCOMPARE(offered.rowCount(), 1);
        QCOMPARE(offered.indexOfId(red), 0);
        QCOMPARE(offered.indexOfId(kozel), -1);
        offered.setCategory(ItemCategory::Food);
        QCOMPARE(offered.rowCount(), 1); // the model itself does not hide food; the dialog never offers it
        QCOMPARE(offered.offeredCount(), 3);
    }

    void theDefaultPrimaryItemIsTheLastOneOfAnyOfTheThreeCategories()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        MenuItemModel items;
        PrimaryItemModel offered(&db, &items);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 kozel = items.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0);
        const qint64 red = items.addItem(ItemCategory::Wine, QStringLiteral("Red wine"), QVariant(), 100, 13);
        QCOMPARE(offered.defaultItemId(), kozel);

        QVERIFY(controller.startBeerCheck(red)); // a wine as the primary item
        QCOMPARE(controller.beerName(), QStringLiteral("Red wine"));
        QCOMPARE(controller.beerCategory(), int(ItemCategory::Wine)); // it decides the glass
        QCOMPARE(TestHelpers::primaryEntry(db, db.currentCheck())->item.category, ItemCategory::Wine);
        QVERIFY(controller.addBeer());
        QVERIFY(controller.newSession());
        QCOMPARE(offered.defaultItemId(), red);
        QCOMPARE(offered.defaultCategory(), int(ItemCategory::Wine));

        QVERIFY(items.removeItem(red)); // deleted: the first item of the first non-empty category again
        QCOMPARE(offered.defaultItemId(), kozel);
    }

    void aBeerCheckCanStartWithADrink()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        Item rum;
        rum.category = ItemCategory::Drink;
        rum.name = QStringLiteral("Rum");
        rum.volumeMl = 40;
        rum.alcohol = 40;
        QVERIFY(controller.startBeerCheck(TestHelpers::addItem(rum)));
        QVERIFY(controller.isBeerCheck());
        QCOMPARE(controller.beerName(), QStringLiteral("Rum"));
        QCOMPARE(controller.beerCategory(), int(ItemCategory::Drink));
        QCOMPARE(controller.beerVolumeMl().toInt(), 40);
        QVERIFY(controller.addBeer());
        QCOMPARE(db.checkEntries(controller.checkId()).first().item.category, ItemCategory::Drink);
    }

    void theBeerCheckIsAListOfEntriesAndItsBeerIsThePrimaryEntry()
    {
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));

        // The beer is one entry of the check, with counter 0 and no records yet
        const qint64 checkId = controller.checkId();
        QList<Entry> entries = db.checkEntries(checkId);
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().item.name, QStringLiteral("Kozel"));
        QCOMPARE(entries.first().count, 0);
        QCOMPARE(db.currentCheck()->primaryEntryId, entries.first().id);
        QVERIFY(db.entryRecordTimes(entries.first().id).isEmpty());
        QCOMPARE(model.rowCount(), 1); // the model of the check shows the same entry

        for (int i = 0; i < 3; ++i)
            QVERIFY(controller.addBeer());
        entries = db.checkEntries(checkId);
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.first().count, 3);
        QCOMPARE(db.entryRecordTimes(entries.first().id).size(), 3); // the beer history is the history of the primary entry
        QCOMPARE(controller.beerHistory()->count(), 3);
        QVERIFY(controller.removeLastBeer());
        QCOMPARE(db.entryRecordTimes(entries.first().id).size(), 2);

        // A restart reads the same: the history comes from the primary entry
        Database again(m_path);
        QVERIFY(again.open());
        CheckModel againModel(&again);
        SessionController restarted(&again, &againModel);
        QCOMPARE(restarted.beerCount(), 2);
        QCOMPARE(restarted.beerHistory()->count(), 2);
        QCOMPARE(restarted.lastBeerAt(), db.entryRecordTimes(entries.first().id).last());
    }

    void aBeerCheckWithAStandardEntryIsNotEmpty()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        MenuItemModel items;
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 kozel = items.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0);
        const qint64 red = items.addItem(ItemCategory::Wine, QStringLiteral("Red wine"), QVariant(), 100, 13);

        // Nothing counted: the session is deleted (3.11 point 1)
        QVERIFY(controller.startBeerCheck(kozel));
        QVERIFY(model.addMenuItem(red)); // a standard entry with counter 1
        QCOMPARE(controller.beerCount(), 0);
        const qint64 sessionId = db.currentSession()->id;
        QVERIFY(controller.newSession());
        QVERIFY(db.session(sessionId)); // it is kept: the standard entry counts
        QCOMPARE(db.session(sessionId)->state, SessionState::Closed);
    }

    void theDefaultNameOfASessionHasTheDateOfTheLanguage()
    {
        const QDate date(2026, 11, 17);
        QCOMPARE(Session::defaultName(date), QStringLiteral("2026-11-17"));
        QCOMPARE(Session::defaultName(date, QStringLiteral("U Fleků")), QStringLiteral("U Fleků - 2026-11-17"));
        QLocale::setDefault(QLocale(QLocale::Czech, QLocale::CzechRepublic));
        QCOMPARE(Session::defaultName(date), QStringLiteral("17-11-2026"));
        QCOMPARE(Session::defaultName(date, QStringLiteral("U Fleků")), QStringLiteral("U Fleků - 17-11-2026"));
    }

    void theDefaultBeerSurvivesASessionThatWasDeletedForHavingNoBeer()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        MenuItemModel items;
        PrimaryItemModel beers(&db, &items);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 large = items.addItem(ItemCategory::Beer, QStringLiteral("Pils Large"), QVariant(), 500, 4.7);
        const qint64 small = items.addItem(ItemCategory::Beer, QStringLiteral("Pils Small"), QVariant(), 300, 4.7);
        QCOMPARE(beers.defaultItemId(), large);

        // the small beer is chosen but no beer is added, so the session is deleted with its check
        QVERIFY(controller.startBeerCheck(small));
        QVERIFY(controller.newSession());
        QCOMPARE(beers.defaultItemId(), small);

        // a standard check does not change the memory
        QVERIFY(controller.startStandardCheck());
        QVERIFY(controller.newSession());
        QCOMPARE(beers.defaultItemId(), small);

        // the item is deleted: the first beer again
        QVERIFY(items.removeItem(small));
        QCOMPARE(beers.defaultItemId(), large);
    }

    void aDeletedBeerDoesNotChangeTheRunningBeerCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        MenuItemModel items;
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 kozel = items.addItem(ItemCategory::Beer, QStringLiteral("Kozel"), QVariant(), 500, 4.0);
        QVERIFY(controller.startBeerCheck(kozel));
        QVERIFY(controller.addBeer());
        QVERIFY(items.removeItem(kozel));
        QVERIFY(controller.addBeer());
        QCOMPARE(controller.beerName(), QStringLiteral("Kozel"));
        QCOMPARE(controller.beerCount(), 2);
    }

    // Milestone 19: a long evening, 500 beers on one check: every beer is stored at once and survives a restart
    void fiveHundredBeersAreStoredAndStayQuick()
    {
        qint64 checkId = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
            QVERIFY(controller.startBeerCheck(beerId));
            QElapsedTimer timer;
            timer.start();
            for (int i = 0; i < 500; ++i)
                QVERIFY(controller.addBeer());
            const qint64 ms = timer.elapsed();
            qInfo() << "500 beers:" << ms << "ms";
            QVERIFY2(ms < 5000, "counting 500 beers is too slow");
            QCOMPARE(controller.beerCount(), 500);
            checkId = controller.checkId();
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QCOMPARE(controller.checkId(), checkId);
        QCOMPARE(controller.beerCount(), 500);
        // ... and so do the 500 records, newest first
        QCOMPARE(controller.beerHistory()->count(), 500);
        QCOMPARE(db.beerRecordTimes(checkId).size(), 500);
    }

    // ---- the inputs of the glass (milestone 27, SPEC.MD 3.14) ----

    void theGlassInputsFollowTheRecordsAndTheGuest()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QCOMPARE(controller.lastBeerAt(), qint64(-1));
        QCOMPARE(controller.averageBeerMinutes(), Guest::defaultAvgBeerMinutes);

        QVERIFY(controller.startBeerCheck(beerId));
        QCOMPARE(controller.lastBeerAt(), qint64(-1)); // no beer, an empty glass
        const qint64 before = QDateTime::currentMSecsSinceEpoch();
        QVERIFY(controller.addBeer());
        QVERIFY(controller.lastBeerAt() >= before && controller.lastBeerAt() <= QDateTime::currentMSecsSinceEpoch());
        QCOMPARE(controller.lastBeerAt(), controller.beerHistory()->newestTime());
        QCOMPARE(controller.averageBeerMinutes(), Guest::defaultAvgBeerMinutes); // one record: the starting value

        // Two records: (A0 + d1) / 2, and it is taken back with the last beer
        QVERIFY(controller.addBeer());
        QVERIFY(controller.averageBeerMinutes() < Guest::defaultAvgBeerMinutes);
        QVERIFY(controller.removeLastBeer());
        QCOMPARE(controller.averageBeerMinutes(), Guest::defaultAvgBeerMinutes);
        QVERIFY(controller.removeLastBeer());
        QCOMPARE(controller.lastBeerAt(), qint64(-1));
    }

    // ---- the reminders of a missed beer (milestone 29, SPEC.MD 3.16) ----

    void theRemindersFollowTheBeerRecords()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(Notifier::scheduledTimes().isEmpty());
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(Notifier::scheduledTimes().isEmpty()); // no beer yet

        // The defaults: the average 30 minutes (the first beer), the grace period 10 minutes
        QVERIFY(controller.addBeer());
        const qint64 added = controller.lastBeerAt();
        QCOMPARE(Notifier::scheduledTimes(),
                 QList<qint64>({ added + 40 * 60000, added + 50 * 60000, added + 60 * 60000 }));

        // Taking the beer back cancels them
        QVERIFY(controller.removeLastBeer());
        QVERIFY(Notifier::scheduledTimes().isEmpty());
    }

    void editingTheGuestSchedulesTheRemindersAgain()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.addBeer());
        const qint64 added = controller.lastBeerAt();

        std::optional<Guest> guest = TestHelpers::guest(db.currentSession()->guestId);
        QVERIFY(guest);
        guest->beerGraceMinutes = 0;
        QVERIFY(TestHelpers::updateGuest(*guest));
        controller.refreshAverage();
        QCOMPARE(Notifier::scheduledTimes(), QList<qint64>({ added + 30 * 60000 })); // one notification only

        // The average belongs to the check: a new guest value does not move the reminders of the running check
        guest->beerGraceMinutes = 1;
        guest->avgBeerMinutes = 5;
        QVERIFY(TestHelpers::updateGuest(*guest));
        controller.refreshAverage();
        QCOMPARE(Notifier::scheduledTimes(),
                 QList<qint64>({ added + 31 * 60000, added + 32 * 60000, added + 33 * 60000 }));
    }

    void closingTheSessionCancelsTheReminders()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.addBeer());
        QCOMPARE(Notifier::scheduledTimes().size(), 3);
        QVERIFY(controller.newSession());
        QVERIFY(Notifier::scheduledTimes().isEmpty());
    }

    void theRemindersAreScheduledAgainAtTheStartOfTheApplication()
    {
        qint64 added = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
            QVERIFY(controller.startBeerCheck(beerId));
            QVERIFY(controller.addBeer());
            added = controller.lastBeerAt();
        }
        Notifier::cancel(); // the alarms of the old process are gone (a process kill, a restart of the phone)
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QCOMPARE(Notifier::scheduledTimes(),
                 QList<qint64>({ added + 40 * 60000, added + 50 * 60000, added + 60 * 60000 }));
    }

    void overdueRemindersAreNotReplayed()
    {
        qint64 checkId = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
            QVERIFY(controller.startBeerCheck(beerId));
            QVERIFY(controller.addBeer());
            checkId = controller.checkId();
        }
        // The only record is 45 minutes old: the reminder at 40 minutes is overdue, those at 50 and 60 are not
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QVERIFY(db.removeLastBeerRecord(checkId));
        BeerRecord record;
        record.checkId = checkId;
        record.addedAt = QDateTime::currentMSecsSinceEpoch() - 45 * 60000;
        QVERIFY(db.insertBeerRecord(record) >= 0);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QCOMPARE(Notifier::scheduledTimes(),
                 QList<qint64>({ record.addedAt + 50 * 60000, record.addedAt + 60 * 60000 }));
    }

    void theNotificationsSwitchControlsTheReminders()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        AppSettings settings;
        SessionController controller(&db, &model);
        controller.setSettings(&settings);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.addBeer());
        QCOMPARE(Notifier::scheduledTimes().size(), 3);

        // Off: everything is cancelled and nothing is scheduled by a new beer, an edit of the guest or a language change
        settings.setNotifications(false);
        QVERIFY(Notifier::scheduledTimes().isEmpty());
        QVERIFY(controller.addBeer());
        QVERIFY(Notifier::scheduledTimes().isEmpty());
        controller.refreshAverage();
        controller.rescheduleReminders();
        QVERIFY(Notifier::scheduledTimes().isEmpty());

        // On: the series of the active beer check is scheduled again, from the last beer record
        settings.setNotifications(true);
        const qint64 added = controller.lastBeerAt();
        QCOMPARE(Notifier::scheduledTimes().size(), 3);
        QVERIFY(Notifier::scheduledTimes().first() > added);
    }

    void theNotificationsSwitchedOffAtTheStartSchedulesNothing()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
            QVERIFY(controller.startBeerCheck(beerId));
            QVERIFY(controller.addBeer());
            AppSettings settings;
            settings.setNotifications(false);
        }
        Notifier::cancel();
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        AppSettings settings;
        QVERIFY(!settings.notifications());
        SessionController controller(&db, &model);
        controller.setSettings(&settings);
        QVERIFY(Notifier::scheduledTimes().isEmpty());
        settings.setNotifications(true);
        QCOMPARE(Notifier::scheduledTimes().size(), 3);
    }

    // ---- the alcohol estimate (milestone 28, SPEC.MD 3.15) ----

    void theAlcoholEstimateFollowsTheRecords()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QCOMPARE(controller.soberAt(), qint64(-1));
        QVERIFY(controller.startBeerCheck(beerId));
        QCOMPARE(controller.alcoholPromile(), 0.0); // no beer records: no estimate
        QCOMPARE(controller.soberAt(), qint64(-1));

        QSignalSpy spy(&controller, &SessionController::alcoholChanged);
        const qint64 before = QDateTime::currentMSecsSinceEpoch();
        QVERIFY(controller.addBeer());
        QVERIFY(spy.count() >= 1);
        QVERIFY(controller.alcoholPromile() < 0.01); // the beer is not consumed yet
        QVERIFY(controller.soberAt() >= before);

        // Taking it back removes the estimate again
        QVERIFY(controller.removeLastBeer());
        QCOMPARE(controller.soberAt(), qint64(-1));
    }

    void theAlcoholMeteringOfTheSettingsChangesTheEstimateAtOnce()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        AppSettings settings;
        SessionController controller(&db, &model);
        controller.setSettings(&settings);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.addBeer());
        // Continuous: the beer that was just added is not consumed yet
        QVERIFY(controller.alcoholPromile() < 0.01);

        QSignalSpy spy(&controller, &SessionController::alcoholChanged);
        settings.setAlcoholMetering(AppSettings::immediateValue());
        QCOMPARE(spy.count(), 1);
        QVERIFY(controller.alcoholPromile() > 0.2); // 500 ml of 4.7 %, all at once

        settings.setAlcoholMetering(AppSettings::continuousValue());
        QCOMPARE(spy.count(), 2);
        QVERIFY(controller.alcoholPromile() < 0.01);
    }

    void theAlcoholEstimateOfOldRecordsSurvivesARestart()
    {
        qint64 checkId = -1;
        QList<qint64> times;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
            QVERIFY(controller.startBeerCheck(beerId));
            QVERIFY(controller.addBeer());
            checkId = controller.checkId();
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        // Replace the record by three old ones: 4, 3 and 2 hours ago
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        QVERIFY(db.removeLastBeerRecord(checkId));
        for (const qint64 hoursAgo : {4, 3, 2}) {
            BeerRecord record;
            record.checkId = checkId;
            record.addedAt = now - hoursAgo * 3600 * 1000;
            QVERIFY(db.insertBeerRecord(record) >= 0);
            times << record.addedAt;
        }
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QCOMPARE(controller.beerHistory()->count(), 3);

        const Guest guest = *TestHelpers::firstGuest();
        const AlcoholCalculator::Result expected = AlcoholCalculator::estimate(
            guest, 500, 4.7, times, controller.averageBeerMinutes(), QDateTime::currentMSecsSinceEpoch());
        QVERIFY(controller.alcoholPromile() > 0);
        QVERIFY2(std::abs(controller.alcoholPromile() - expected.concentration) < 1e-3,
                 qPrintable(QStringLiteral("%1 vs %2").arg(controller.alcoholPromile()).arg(expected.concentration)));
        const qint64 expectedSoberAt = QDateTime::currentMSecsSinceEpoch() + std::llround(expected.hoursToSober * 3600e3);
        QVERIFY(std::abs(controller.soberAt() - expectedSoberAt) < 5000);

        // A guest who weighs more has a lower concentration (the guest dialog refreshes the controller)
        const double before = controller.alcoholPromile();
        Guest heavy = guest;
        heavy.weightKg = 150;
        QVERIFY(TestHelpers::updateGuest(heavy));
        controller.refreshAverage();
        QVERIFY(controller.alcoholPromile() < before);
    }

    void theBeerCheckCopiesTheAverageOfTheGuestWhenItStarts()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));

        std::optional<Guest> guest = TestHelpers::guest(db.currentSession()->guestId);
        QVERIFY(guest);
        guest->avgBeerMinutes = 12;
        guest->avgEditedAt = 1763400000000; // the edit time of the guest is not copied
        QVERIFY(TestHelpers::updateGuest(*guest));

        QVERIFY(controller.startBeerCheck(beerId));
        QCOMPARE(controller.averageBeerMinutes(), 12.0);
        QCOMPARE(db.currentCheck()->avgBeerMinutes, 12.0);
        QVERIFY(!db.currentCheck()->avgEditedAt);

        // The copy is stored: it is the same after a restart
        CheckModel reloadedModel(&db);
        SessionController reloaded(&db, &reloadedModel);
        QCOMPARE(reloaded.averageBeerMinutes(), 12.0);
    }

    void editingTheGuestDoesNotChangeARunningBeerCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QSignalSpy changed(&controller, &SessionController::changed);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        QCOMPARE(controller.averageBeerMinutes(), Guest::defaultAvgBeerMinutes);
        changed.clear();

        std::optional<Guest> guest = TestHelpers::guest(db.currentSession()->guestId);
        QVERIFY(guest);
        guest->avgBeerMinutes = 12;
        QVERIFY(TestHelpers::updateGuest(*guest));
        controller.refreshAverage();
        QCOMPARE(controller.averageBeerMinutes(), Guest::defaultAvgBeerMinutes);
        QCOMPARE(db.currentCheck()->avgBeerMinutes, Guest::defaultAvgBeerMinutes);
        QCOMPARE(changed.count(), 0);

        // The edited value is the default of the next beer check; two checks keep their own averages
        QVERIFY(controller.addBeer());
        QVERIFY(controller.newSession());
        QVERIFY(controller.startBeerCheck(beerId));
        QCOMPARE(controller.averageBeerMinutes(), 12.0);
        QCOMPARE(db.currentCheck()->avgBeerMinutes, 12.0);
        const QList<Session> closed = db.closedSessions();
        QCOMPARE(closed.size(), 1);
        QCOMPARE(db.guestCheckOf(closed.first().id, closed.first().guestId)->avgBeerMinutes,
                 Guest::defaultAvgBeerMinutes);
    }

    // ---- the beer history (milestone 26, SPEC.MD 3.14) ----

    void everyBeerGetsARecordWithTheCurrentTime()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QCOMPARE(controller.beerHistory()->count(), 0);
        QVERIFY(controller.startBeerCheck(beerId));
        QCOMPARE(controller.beerHistory()->count(), 0);
        QCOMPARE(controller.beerHistory()->newestText(), QString());

        const qint64 before = QDateTime::currentMSecsSinceEpoch();
        QVERIFY(controller.addBeer());
        QVERIFY(controller.addBeer());
        QVERIFY(controller.addBeer());
        const qint64 after = QDateTime::currentMSecsSinceEpoch();

        const QList<qint64> times = db.beerRecordTimes(controller.checkId());
        QCOMPARE(times.size(), 3);
        QVERIFY(times.first() >= before && times.last() <= after);
        QVERIFY(std::is_sorted(times.cbegin(), times.cend())); // in the order of adding
        QCOMPARE(controller.beerCount(), 3);

        // The model lists them newest first as "yyyy-MM-dd HH:mm"
        const BeerHistoryModel *history = controller.beerHistory();
        QCOMPARE(history->rowCount(), 3);
        QCOMPARE(history->data(history->index(0, 0), BeerHistoryModel::TextRole).toString(),
                 BeerHistoryModel::format(times.last()));
        QCOMPARE(history->data(history->index(2, 0), BeerHistoryModel::TimeRole).toDateTime(),
                 QDateTime::fromMSecsSinceEpoch(times.first()));
        QVERIFY(QRegularExpression(QStringLiteral(R"(^\d{4}-\d{2}-\d{2} \d{2}:\d{2}$)"))
                    .match(history->newestText()).hasMatch());
    }

    void takingABeerBackDeletesTheLastRecord()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        for (int i = 0; i < 3; ++i)
            QVERIFY(controller.addBeer());
        const QList<qint64> times = db.beerRecordTimes(controller.checkId());

        QVERIFY(controller.removeLastBeer());
        QCOMPARE(db.beerRecordTimes(controller.checkId()), times.first(2));
        QCOMPARE(controller.beerHistory()->count(), 2);
        QCOMPARE(controller.beerHistory()->newestText(), BeerHistoryModel::format(times.at(1)));
        QCOMPARE(controller.beerCount(), 2);

        QVERIFY(controller.removeLastBeer());
        QVERIFY(controller.removeLastBeer());
        QVERIFY(db.beerRecordTimes(controller.checkId()).isEmpty());
        QCOMPARE(controller.beerHistory()->count(), 0);
        QVERIFY(!controller.removeLastBeer());
    }

    void theRecordsSurviveARestart()
    {
        QList<qint64> times;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
            QVERIFY(controller.startBeerCheck(beerId));
            QVERIFY(controller.addBeer());
            QVERIFY(controller.addBeer());
            times = db.beerRecordTimes(controller.checkId());
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QCOMPARE(controller.beerHistory()->count(), 2);
        QCOMPARE(controller.beerHistory()->newestText(), BeerHistoryModel::format(times.last()));
        QCOMPARE(db.beerRecordTimes(controller.checkId()), times);
    }

    void aCheckOfPhaseTwoHasNoRecordsAndStillWorks()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        startBeerCheck(db, beerItem(QStringLiteral("Kozel")), 3);
        if (QTest::currentTestFailed())
            return;
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QCOMPARE(controller.beerCount(), 3);
        QCOMPARE(controller.beerHistory()->count(), 0); // an empty history

        QVERIFY(controller.removeLastBeer()); // there is no record to delete
        QCOMPARE(controller.beerCount(), 2);
        QCOMPARE(controller.beerHistory()->count(), 0);
        QVERIFY(controller.addBeer());
        QCOMPARE(controller.beerCount(), 3);
        QCOMPARE(controller.beerHistory()->count(), 1);
    }

    void theRecordsAreDeletedWithTheCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.addBeer());
        const qint64 checkId = controller.checkId();
        const qint64 sessionId = db.currentSession()->id;
        QVERIFY(controller.newSession()); // closed, not deleted
        QCOMPARE(db.beerRecordTimes(checkId).size(), 1);
        QCOMPARE(controller.beerHistory()->count(), 0); // the new session has no beer

        QVERIFY(db.removeSession(sessionId));
        QVERIFY(db.beerRecordTimes(checkId).isEmpty());
    }

    void aFailedRecordChangesNothing()
    {
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.addBeer());

        // The table is gone: the record cannot be written, so the counter must not change either
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QSqlQuery query(raw);
            QVERIFY(query.exec(QStringLiteral("DROP TABLE entry_record")));
            raw.close();
        }
        QSqlDatabase::removeDatabase(connectionName);

        QSignalSpy changed(&controller, &SessionController::changed);
        QVERIFY(!controller.addBeer());
        QVERIFY(!controller.removeLastBeer());
        QCOMPARE(controller.beerCount(), 1);
        QCOMPARE(TestHelpers::primaryEntry(db, db.currentCheck())->count, 1);
        QCOMPARE(controller.beerHistory()->count(), 1);
        QCOMPARE(changed.size(), 0);
    }

    void upgradeFromVersion5GivesTheBeerChecksNoRecords()
    {
        qint64 checkId = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(Database::latestSchemaVersion() >= 6);
            startBeerCheck(db, beerItem(QStringLiteral("Kozel")), 4);
            if (QTest::currentTestFailed())
                return;
            checkId = db.currentCheck()->id;
        }
        // Back to the schema of the previous release: no beer_record table and no sobriety threshold (version 7),
        // version 5
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QSqlQuery query(raw);
            QVERIFY(downgradeBeerChecksToVersion8(raw));
            QVERIFY(query.exec(QStringLiteral("DROP TABLE beer_record")));
            QVERIFY(query.exec(QStringLiteral("ALTER TABLE guest DROP COLUMN sobriety_threshold")));
            // ... and the average of the check of version 8
            QVERIFY(query.exec(QStringLiteral("ALTER TABLE guest_check DROP COLUMN avg_beer_minutes")));
            QVERIFY(query.exec(QStringLiteral("ALTER TABLE guest_check DROP COLUMN avg_edited_at")));
            QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = 5")));
            raw.close();
        }
        QSqlDatabase::removeDatabase(connectionName);

        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());
        QCOMPARE(db.currentCheck()->id, checkId);
        QCOMPARE(TestHelpers::primaryEntry(db, db.currentCheck())->count, 4);
        QVERIFY(db.beerRecordTimes(checkId).isEmpty());
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.addBeer());
        QCOMPARE(controller.beerCount(), 5);
        QCOMPARE(db.beerRecordTimes(checkId).size(), 1);
    }

    // ---- migration 7 -> 8: the average beer consumption time of the check (milestone 35f) ----

    void upgradeFromVersion7GivesTheBeerChecksTheAverageOfTheirGuest()
    {
        qint64 beerCheckId = -1;
        qint64 standardCheckId = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            QVERIFY(Database::latestSchemaVersion() >= 8);
            Guest guest = *TestHelpers::firstGuest();
            guest.avgBeerMinutes = 45;
            guest.avgEditedAt = 1763400000000;
            QVERIFY(TestHelpers::updateGuest(guest));

            // A closed standard check and the running beer check, with a beer and its record
            std::optional<Session> session = db.currentSession();
            QVERIFY(session);
            QVERIFY(session->start(CheckType::Standard, evening));
            QVERIFY(db.updateSession(*session));
            std::optional<Check> standard = db.currentCheck();
            QVERIFY(standard);
            standard->type = CheckType::Standard;
            QVERIFY(db.updateGuestCheck(*standard));
            standardCheckId = standard->id;
            QVERIFY(session->close(evening));
            QVERIFY(db.updateSession(*session));
            QVERIFY(db.ensureCurrentSession());
            startBeerCheck(db, beerItem(QStringLiteral("Kozel")), 1);
            if (QTest::currentTestFailed())
                return;
            beerCheckId = db.currentCheck()->id;
            BeerRecord record;
            record.checkId = beerCheckId;
            record.addedAt = 1763400000000;
            QVERIFY(db.insertBeerRecord(record) > 0);
        }
        // Back to the schema of the previous release: version 7
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
            raw.setDatabaseName(m_path);
            QVERIFY(raw.open());
            QSqlQuery query(raw);
            QVERIFY(downgradeBeerChecksToVersion8(raw));
            QVERIFY(query.exec(QStringLiteral("ALTER TABLE guest_check DROP COLUMN avg_beer_minutes")));
            QVERIFY(query.exec(QStringLiteral("ALTER TABLE guest_check DROP COLUMN avg_edited_at")));
            QVERIFY(query.exec(QStringLiteral("PRAGMA user_version = 7")));
            raw.close();
        }
        QSqlDatabase::removeDatabase(connectionName);

        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        QCOMPARE(db.schemaVersion(), Database::latestSchemaVersion());
        // The beer check has the values its guest has now, and everything else is as it was
        const std::optional<Check> beerCheck = db.guestCheck(beerCheckId);
        QVERIFY(beerCheck);
        QCOMPARE(beerCheck->avgBeerMinutes, 45.0);
        QCOMPARE(beerCheck->avgEditedAt, std::optional<qint64>(1763400000000));
        QCOMPARE(TestHelpers::primaryEntry(db, beerCheck)->count, 1);
        QCOMPARE(db.beerRecordTimes(beerCheckId), QList<qint64>({1763400000000}));
        // A check that is not a beer check has none: it reads as the default
        const std::optional<Check> standardCheck = db.guestCheck(standardCheckId);
        QVERIFY(standardCheck);
        QCOMPARE(standardCheck->avgBeerMinutes, Guest::defaultAvgBeerMinutes);
        QVERIFY(!standardCheck->avgEditedAt);

        // The running check keeps its average, whatever the guest says afterwards
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QCOMPARE(controller.averageBeerMinutes(), 45.0);
        Guest guest = *TestHelpers::firstGuest();
        guest.avgBeerMinutes = 20;
        QVERIFY(TestHelpers::updateGuest(guest));
        controller.refreshAverage();
        QCOMPARE(controller.averageBeerMinutes(), 45.0);
    }

    // ---- the tally marks of all entries (SPEC.MD 3.8 rule 3) ----

    void theTallyHasTheMarksOfAllEntries()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.tallyMarks().isEmpty()); // the new state
        const qint64 beerId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        Item wine = Item::forNewItem(ItemCategory::Wine);
        wine.name = QStringLiteral("Red");
        const qint64 wineId = TestHelpers::addItem(wine);
        QVERIFY(controller.startBeerCheck(beerId));
        QVERIFY(controller.tallyMarks().isEmpty()); // counter 0

        QVERIFY(controller.addBeer());
        QVERIFY(controller.addBeer());
        const qint64 primary = controller.primaryEntryId();
        QCOMPARE(controller.tallyMarks(), (QList<int>{BeerMarks::mark(ItemCategory::Beer, primary, 0),
                                                      BeerMarks::mark(ItemCategory::Beer, primary, 1)}));

        // a wine entry is added through the model: its mark follows those of the primary entry (it is the newest)
        QTest::qWait(5); // the marks are ordered by the time of their addition (milliseconds)
        QVERIFY(model.addMenuItem(wineId));
        const QList<int> marks = controller.tallyMarks();
        QCOMPARE(marks.size(), 3);
        QCOMPARE(marks.at(2) / BeerMarks::kShapeCount, BeerMarks::kVees);
        // the "+" of the check screen adds a mark of the primary entry, which is newer than the wine: it is the last one,
        // and the marks that were there do not change
        QTest::qWait(5);
        QVERIFY(controller.addBeer());
        QCOMPARE(controller.tallyMarks().size(), 4);
        QCOMPARE(controller.tallyMarks().first(3), marks);
        QCOMPARE(controller.tallyMarks().last(), BeerMarks::mark(ItemCategory::Beer, primary, 2));
        QVERIFY(controller.removeLastBeer());
        QCOMPARE(controller.tallyMarks(), marks);
    }

    void aStandardCheckHasNoTallyMarks()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.startStandardCheck());
        QVERIFY(model.addMenuItem(TestHelpers::addItem(beerItem(QStringLiteral("Kozel")))));
        QVERIFY(controller.tallyMarks().isEmpty());
    }

    // ---- the total of the beer check (SPEC.MD 3.17 point 9) ----

    void theTotalIsThePriceTimesTheBeers()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Item item = beerItem(QStringLiteral("Kozel"));
        item.price = 42.5;
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(!controller.hasBeerTotal()); // the new state
        QVERIFY(controller.startBeerCheck(TestHelpers::addItem(item)));
        QVERIFY(!controller.hasBeerTotal()); // 0 beers
        QCOMPARE(controller.beerTotal(), 0.0);

        QSignalSpy changed(&controller, &SessionController::changed);
        QVERIFY(controller.addBeer());
        QCOMPARE(changed.count(), 1);
        QVERIFY(controller.hasBeerTotal());
        QCOMPARE(controller.beerTotal(), 42.5);
        QVERIFY(controller.addBeer());
        QVERIFY(controller.addBeer());
        QCOMPARE(controller.beerTotal(), 127.5);

        QVERIFY(controller.removeLastBeer());
        QCOMPARE(changed.count(), 4); // every beer and every beer taken back
        QCOMPARE(controller.beerTotal(), 85.0);
        QVERIFY(controller.removeLastBeer());
        QVERIFY(controller.removeLastBeer());
        QVERIFY(!controller.hasBeerTotal()); // 0 beers again
        QCOMPARE(controller.beerTotal(), 0.0);
    }

    void thereIsNoTotalWithoutAPositivePrice()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);

        // an empty price
        QVERIFY(controller.startBeerCheck(TestHelpers::addItem(beerItem(QStringLiteral("Kozel")))));
        QVERIFY(controller.addBeer());
        QVERIFY(!controller.hasBeerTotal());
        QCOMPARE(controller.beerTotal(), 0.0);
        QVERIFY(controller.newSession());

        // a price of 0 and a negative price
        for (const double price : { 0.0, -5.0 }) {
            Item item = beerItem(QStringLiteral("Budvar"));
            item.price = price;
            QVERIFY(controller.startBeerCheck(TestHelpers::addItem(item)));
            QVERIFY(controller.addBeer());
            QVERIFY(controller.addBeer());
            QVERIFY(!controller.hasBeerTotal());
            QCOMPARE(controller.beerTotal(), 0.0);
            QVERIFY(controller.newSession());
        }
    }

    void aStandardCheckHasNoTotal()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Item item = beerItem(QStringLiteral("Kozel"));
        item.price = 40;
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.startStandardCheck());
        QVERIFY(model.addMenuItem(TestHelpers::addItem(item)));
        QVERIFY(!controller.hasBeerTotal());
        QCOMPARE(controller.beerTotal(), 0.0);
    }

    void aLaterEditOfThePriceDoesNotChangeTheTotal()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Item item = beerItem(QStringLiteral("Kozel"));
        item.price = 40;
        item.id = TestHelpers::addItem(item);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.startBeerCheck(item.id));
        QVERIFY(controller.addBeer());

        item.price = 99;
        QVERIFY(TestHelpers::updateItem(item)); // the check keeps the snapshot
        QVERIFY(controller.addBeer());
        QCOMPARE(controller.beerTotal(), 80.0);
        QVERIFY(TestHelpers::removeItem(item.id));
        QVERIFY(controller.addBeer());
        QCOMPARE(controller.beerTotal(), 120.0);
    }

    void theTotalSurvivesARestart()
    {
        Item item = beerItem(QStringLiteral("Kozel"));
        item.price = 39.9;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            CheckModel model(&db);
            SessionController controller(&db, &model);
            QVERIFY(controller.startBeerCheck(TestHelpers::addItem(item)));
            for (int i = 0; i < 3; ++i)
                QVERIFY(controller.addBeer());
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.hasBeerTotal());
        QVERIFY(qAbs(controller.beerTotal() - 119.7) < 1e-9);
    }

    // ---- the standard entries of the beer check (SPEC.MD 3.15, 3.17; milestone 35h) ----

    void theTotalIsTheSumOverAllEntries()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Item beer = beerItem(QStringLiteral("Kozel"));
        beer.price = 40;
        Item wine = Item::forNewItem(ItemCategory::Wine);
        wine.name = QStringLiteral("Red wine");
        wine.price = 55;
        Item shot = Item::forNewItem(ItemCategory::Drink);
        shot.name = QStringLiteral("Vodka"); // no price: counts 0
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.startBeerCheck(TestHelpers::addItem(beer)));
        QVERIFY(!controller.hasBeerTotal()); // 0 beers and no other entry

        QSignalSpy changed(&controller, &SessionController::changed);
        QVERIFY(model.addMenuItem(TestHelpers::addItem(wine))); // a standard entry with counter 1
        QVERIFY(changed.count() >= 1);
        QVERIFY(controller.hasBeerTotal()); // the wine alone makes a total
        QCOMPARE(controller.beerTotal(), 55.0);

        QVERIFY(controller.addBeer());
        QVERIFY(controller.addBeer());
        QCOMPARE(controller.beerTotal(), 135.0);

        QVERIFY(model.addMenuItem(TestHelpers::addItem(shot)));
        QCOMPARE(controller.beerTotal(), 135.0); // an entry without a price counts 0
        QVERIFY(model.increment(1)); // the wine row: the primary entry is the first row
        QCOMPARE(controller.beerTotal(), 190.0);
    }

    void theStandardEntriesRaiseTheAlcoholConcentration()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        Item beer = beerItem(QStringLiteral("Kozel"));
        Item shot = Item::forNewItem(ItemCategory::Drink);
        shot.name = QStringLiteral("Vodka");
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.startBeerCheck(TestHelpers::addItem(beer)));
        QCOMPARE(controller.alcoholPromile(), 0.0); // no record at all

        // A shot alone is a record of the check: the elimination starts with it and the shot counts in full at once
        QVERIFY(model.addMenuItem(TestHelpers::addItem(shot)));
        QVERIFY(controller.alcoholPromile() > 0);
        const double oneShot = controller.alcoholPromile();

        QVERIFY(model.increment(1));
        QVERIFY(controller.alcoholPromile() > oneShot);
        QVERIFY(controller.soberAt() > 0);

        // Taking the counter down lowers it again
        QVERIFY(model.decrement(1));
        QVERIFY(std::abs(controller.alcoholPromile() - oneShot) < 1e-3);
    }

    void theStandardEntriesCountAfterARestart()
    {
        qint64 shotId = -1;
        double promile = 0;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            Item shot = Item::forNewItem(ItemCategory::Drink);
            shot.name = QStringLiteral("Vodka");
            shot.price = 60;
            CheckModel model(&db);
            SessionController controller(&db, &model);
            QVERIFY(controller.startBeerCheck(TestHelpers::addItem(beerItem(QStringLiteral("Kozel")))));
            shotId = TestHelpers::addItem(shot);
            QVERIFY(model.addMenuItem(shotId));
            promile = controller.alcoholPromile();
            QVERIFY(promile > 0);
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel model(&db);
        SessionController controller(&db, &model);
        QVERIFY(controller.hasBeerTotal());
        QCOMPARE(controller.beerTotal(), 60.0);
        QVERIFY(std::abs(controller.alcoholPromile() - promile) < 1e-3);
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstSession)
#include "tst_session.moc"

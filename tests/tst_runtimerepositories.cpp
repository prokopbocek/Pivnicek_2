// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"
#include "repositories.h"
#include "testhelpers.h"

#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// The repositories of the runtime data (milestone 35r1, Q54 and Q56) on a temporary database file: the sessions, the checks and
// the entries with their addition times, the rules of the beer check, the notifications and the transactions over several
// repositories. A database written through the repositories is the "database written by the previous build".

namespace {

void expectWarning()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^Database: .*")));
}

Item itemOf(ItemCategory::Value category, const QString &name)
{
    Item item = Item::forNewItem(category);
    item.name = name;
    return item;
}

} // namespace

class TstRuntimeRepositories : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_path = m_dir.filePath(QStringLiteral("test.db"));
        m_db = std::make_unique<Database>(m_path);
        QVERIFY(m_db->open());
        m_repos = std::make_unique<Repositories>();
        m_repos->load(*m_db);
        m_scope = std::make_unique<Repositories::ScopedInstance>(*m_repos); // for TestHelpers
        m_session = *TestHelpers::currentSession();
        m_check = *TestHelpers::guestCheckOf(m_session.id, m_session.guestId);
    }
    void cleanup()
    {
        m_scope.reset();
        m_repos.reset();
        m_db.reset();
        QFile::remove(m_path);
    }

    // ---- loading ----

    void theOpenedDatabaseLoadsItsCurrentSessionAndCheck()
    {
        QCOMPARE(m_repos->sessions().count(), 1);
        QCOMPARE(m_repos->sessions().get(m_session.id)->state, SessionState::New);
        QCOMPARE(m_repos->checks().count(), 1);
        QCOMPARE(m_repos->checks().get(m_check.id)->sessionId, m_session.id);
        QCOMPARE(m_repos->checks().get(m_check.id)->type, CheckType::Unknown);
        QVERIFY(m_repos->entries().isEmpty());
        QCOMPARE(m_db->schemaVersion(), 9);
    }

    void aDatabaseWrittenThroughTheOldAccessIsReadUnchanged()
    {
        // What the previous build wrote: a closed beer session with a primary entry and two more entries with addition times
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        const qint64 wine = TestHelpers::addItem(itemOf(ItemCategory::Wine, QStringLiteral("Veltlin")));
        Check check = m_check;
        check.type = CheckType::Beer;
        check.avgBeerMinutes = 41;
        check.avgEditedAt = 777;
        QVERIFY(TestHelpers::storeBeerCheck(check, *TestHelpers::item(kozel), 3));
        const qint64 secondId = TestHelpers::insertCheckEntry(check.id, Entry::fromItem(*TestHelpers::item(wine), 2));
        QVERIFY(secondId > 0);
        QVERIFY(TestHelpers::insertEntryRecord(check.primaryEntryId, 1000) > 0);
        QVERIFY(TestHelpers::insertEntryRecord(check.primaryEntryId, 2000) > 0);
        QVERIFY(TestHelpers::insertEntryRecord(secondId, 3000) > 0);
        Session session = m_session;
        QVERIFY(session.start(CheckType::Beer, QDateTime(QDate(2026, 5, 1), QTime(18, 0))));
        QVERIFY(session.close(QDateTime(QDate(2026, 5, 1), QTime(23, 0))));
        session.name = QStringLiteral("Hospoda");
        session.address = QStringLiteral("U Kozla");
        QVERIFY(TestHelpers::updateSession(session));

        Database reopened(m_path);
        QVERIFY(reopened.open());
        QCOMPARE(reopened.schemaVersion(), 9);
        Repositories repos;
        repos.load(reopened);

        const auto loadedSession = repos.sessions().get(session.id);
        QVERIFY(loadedSession);
        QCOMPARE(loadedSession->name, QStringLiteral("Hospoda"));
        QCOMPARE(loadedSession->address, QStringLiteral("U Kozla"));
        QCOMPARE(loadedSession->state, SessionState::Closed);
        QCOMPARE(loadedSession->date, QDate(2026, 5, 1));
        QCOMPARE(loadedSession->guestId, session.guestId);

        const auto loadedCheck = repos.checks().get(check.id);
        QVERIFY(loadedCheck);
        QCOMPARE(loadedCheck->type, CheckType::Beer);
        QCOMPARE(loadedCheck->primaryEntryId, check.primaryEntryId);
        QCOMPARE(loadedCheck->avgBeerMinutes, 41.0);
        QCOMPARE(loadedCheck->avgEditedAt, std::optional<qint64>(777));

        const QList<EntryRepository::Pointer> entries = repos.entries().ofCheck(check.id);
        QCOMPARE(entries.size(), 2);
        QCOMPARE(entries.at(0)->id, check.primaryEntryId);
        QCOMPARE(entries.at(0)->count, 3);
        QCOMPARE(entries.at(0)->itemId, kozel);
        QCOMPARE(entries.at(0)->item.name, QStringLiteral("Kozel"));
        QCOMPARE(entries.at(0)->additionTimes, (QList<qint64>{1000, 2000}));
        QCOMPARE(entries.at(1)->id, secondId);
        QCOMPARE(entries.at(1)->itemId, wine);
        QCOMPARE(entries.at(1)->item.category, ItemCategory::Wine);
        QCOMPARE(entries.at(1)->additionTimes, (QList<qint64>{3000}));
        QVERIFY(entries.at(0)->position < entries.at(1)->position);
    }

    // ---- SessionRepository ----

    void sessionsAddGetUpdateRemove()
    {
        SessionRepository &sessions = m_repos->sessions();
        Session session;
        session.guestId = m_session.guestId;
        session.name = QStringLiteral("Pátek");
        session.date = QDate(2026, 6, 5);
        session.address = QStringLiteral("Hospoda");
        session.state = SessionState::Active;
        session.startedAt = QDateTime(QDate(2026, 6, 5), QTime(19, 30));
        const qint64 id = sessions.add(session);
        QVERIFY(id > m_session.id);
        QCOMPARE(sessions.get(id)->id, id);
        QCOMPARE(sessions.count(), 2);
        QCOMPARE(TestHelpers::session(id)->name, QStringLiteral("Pátek"));
        QCOMPARE(TestHelpers::session(id)->startedAt, session.startedAt);

        Session copy = *sessions.get(id);
        QVERIFY(copy.close(QDateTime(QDate(2026, 6, 5), QTime(23, 45))));
        copy.address = QStringLiteral("Zahrádka");
        QVERIFY(sessions.update(copy));
        QCOMPARE(sessions.get(id)->state, SessionState::Closed);
        QCOMPARE(TestHelpers::session(id)->state, SessionState::Closed);
        QCOMPARE(TestHelpers::session(id)->address, QStringLiteral("Zahrádka"));
        QCOMPARE(TestHelpers::session(id)->closedAt, copy.closedAt);

        QVERIFY(sessions.remove(id));
        QVERIFY(!sessions.get(id));
        QVERIFY(!TestHelpers::session(id));
        QCOMPARE(sessions.count(), 1);
    }

    void sessionsAreKeptInIdOrder()
    {
        Session session;
        session.guestId = m_session.guestId;
        const qint64 second = m_repos->sessions().add(session);
        const qint64 third = m_repos->sessions().add(session);
        QList<qint64> ids;
        for (const auto &loaded : m_repos->sessions())
            ids << loaded->id;
        QCOMPARE(ids, (QList<qint64>{m_session.id, second, third}));
    }

    void sessionNotifications()
    {
        SessionRepository &sessions = m_repos->sessions();
        QSignalSpy added(sessions.notifier(), &RepositoryNotifier::added);
        QSignalSpy changed(sessions.notifier(), &RepositoryNotifier::changed);
        QSignalSpy removed(sessions.notifier(), &RepositoryNotifier::removed);
        Session session;
        session.guestId = m_session.guestId;
        const qint64 id = sessions.add(session);
        Session copy = *sessions.get(id);
        copy.name = QStringLiteral("N");
        QVERIFY(sessions.update(copy));
        QVERIFY(sessions.remove(id));
        QCOMPARE(added.count(), 1);
        QCOMPARE(added.at(0).at(0).toLongLong(), id);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(changed.at(0).at(0).toLongLong(), id);
        QCOMPARE(removed.count(), 1);
        QCOMPARE(removed.at(0).at(0).toLongLong(), id);
    }

    void aFailingSessionWriteLeavesTheContentUnchanged()
    {
        SessionRepository &sessions = m_repos->sessions();
        QSignalSpy changed(sessions.notifier(), &RepositoryNotifier::changed);
        QSignalSpy removed(sessions.notifier(), &RepositoryNotifier::removed);
        QSignalSpy added(sessions.notifier(), &RepositoryNotifier::added);

        // A session of a guest that does not exist violates the foreign key
        Session orphan;
        orphan.guestId = 9999;
        expectWarning();
        QCOMPARE(sessions.add(orphan), qint64(-1));
        QCOMPARE(sessions.count(), 1);

        // The row disappears behind the back of the repository: the writes find nothing to write to
        removeRow(QStringLiteral("session"), m_session.id);
        Session copy = *sessions.get(m_session.id);
        copy.name = QStringLiteral("Changed");
        expectWarning();
        QVERIFY(!sessions.update(copy));
        expectWarning();
        QVERIFY(!sessions.remove(m_session.id));
        QVERIFY(sessions.get(m_session.id)->name.isEmpty());
        QCOMPARE(sessions.count(), 1);
        QCOMPARE(added.count(), 0);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(removed.count(), 0);
        QVERIFY(m_repos->checks().get(m_check.id)); // nothing was dropped either
    }

    void removingASessionDropsItsChecksAndEntries()
    {
        const qint64 sessionId = addSession();
        const qint64 checkId = addCheck(sessionId, CheckType::Standard);
        const qint64 entryId = addStandardEntry(checkId, QStringLiteral("Utopenec"), 1);
        const qint64 otherEntry = addStandardEntry(m_check.id, QStringLiteral("Guláš"), 1);
        QSignalSpy checksRemoved(m_repos->checks().notifier(), &RepositoryNotifier::removed);
        QSignalSpy entriesRemoved(m_repos->entries().notifier(), &RepositoryNotifier::removed);

        QVERIFY(m_repos->sessions().remove(sessionId));
        QVERIFY(!m_repos->checks().get(checkId));
        QVERIFY(!m_repos->entries().get(entryId));
        QCOMPARE(checksRemoved.count(), 1);
        QCOMPARE(entriesRemoved.count(), 1);
        // The other session is not touched
        QVERIFY(m_repos->checks().get(m_check.id));
        QVERIFY(m_repos->entries().get(otherEntry));
        // and the memory is what the database holds
        QCOMPARE(stored()->checks().count(), m_repos->checks().count());
        QCOMPARE(stored()->entries().count(), m_repos->entries().count());
    }

    void aRepositoryWithoutADatabaseCannotWrite()
    {
        SessionRepository sessions;
        CheckRepository checks;
        EntryRepository entries;
        QCOMPARE(sessions.add(Session()), qint64(-1));
        QCOMPARE(checks.add(Check()), qint64(-1));
        QCOMPARE(entries.add(Entry()), qint64(-1));
        QVERIFY(sessions.isEmpty() && checks.isEmpty() && entries.isEmpty());
    }

    // ---- CheckRepository ----

    void checksAddGetUpdateRemove()
    {
        CheckRepository &checks = m_repos->checks();
        Check check;
        check.sessionId = m_session.id;
        check.guestId = m_session.guestId;
        check.type = CheckType::Standard;
        check.avgBeerMinutes = 35;
        check.avgEditedAt = 4242;
        const qint64 id = checks.add(check);
        QVERIFY(id > m_check.id);
        QCOMPARE(checks.get(id)->primaryEntryId, qint64(-1));
        QCOMPARE(TestHelpers::guestCheck(id)->type, CheckType::Standard);
        QCOMPARE(TestHelpers::guestCheck(id)->avgBeerMinutes, 35.0);
        QCOMPARE(TestHelpers::guestCheck(id)->avgEditedAt, std::optional<qint64>(4242));

        Check copy = *checks.get(id);
        copy.type = CheckType::Beer;
        copy.avgBeerMinutes = 50;
        copy.avgEditedAt = std::nullopt;
        QVERIFY(checks.update(copy));
        QCOMPARE(checks.get(id)->type, CheckType::Beer);
        QCOMPARE(TestHelpers::guestCheck(id)->type, CheckType::Beer);
        QCOMPARE(TestHelpers::guestCheck(id)->avgBeerMinutes, 50.0);
        QVERIFY(!TestHelpers::guestCheck(id)->avgEditedAt);

        QVERIFY(checks.remove(id));
        QVERIFY(!checks.get(id));
        QVERIFY(!TestHelpers::guestCheck(id));
    }

    void aNewCheckHasNoPrimaryEntryWhateverTheCallerPassed()
    {
        Check check;
        check.sessionId = m_session.id;
        check.guestId = m_session.guestId;
        check.primaryEntryId = 12345;
        const qint64 id = m_repos->checks().add(check);
        QVERIFY(id > 0);
        QCOMPARE(m_repos->checks().get(id)->primaryEntryId, qint64(-1));
    }

    void checksOfASessionAreFoundInIdOrder()
    {
        const qint64 sessionId = addSession();
        const qint64 first = addCheck(sessionId, CheckType::Standard);
        const qint64 second = addCheck(sessionId, CheckType::Beer);
        const QList<CheckRepository::Pointer> found = m_repos->checks().ofSession(sessionId);
        QCOMPARE(found.size(), 2);
        QCOMPARE(found.at(0)->id, first);
        QCOMPARE(found.at(1)->id, second);
        QCOMPARE(m_repos->checks().ofSession(m_session.id).size(), 1);
    }

    void aPrimaryEntryOfABeerCheckCanBeChanged()
    {
        const qint64 checkId = beerCheck();
        const qint64 first = addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        const qint64 second = addBeerEntry(checkId, itemOf(ItemCategory::Wine, QStringLiteral("B")));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);

        QSignalSpy changed(m_repos->checks().notifier(), &RepositoryNotifier::changed);
        Check copy = *m_repos->checks().get(checkId);
        copy.primaryEntryId = second;
        QVERIFY(m_repos->checks().update(copy));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, second);
        QCOMPARE(TestHelpers::guestCheck(checkId)->primaryEntryId, second);
        QCOMPARE(changed.count(), 1);
    }

    void aPrimaryEntryOfAnotherCheckOrATypeThatHasNoneIsRefused()
    {
        const qint64 beer = beerCheck();
        const qint64 own = addBeerEntry(beer, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        const qint64 standard = addCheck(m_session.id, CheckType::Standard);
        const qint64 foreign = addStandardEntry(standard, QStringLiteral("X"), 1);
        QSignalSpy changed(m_repos->checks().notifier(), &RepositoryNotifier::changed);

        Check copy = *m_repos->checks().get(beer);
        copy.primaryEntryId = foreign; // an entry of another check
        expectWarning();
        QVERIFY(!m_repos->checks().update(copy));
        QCOMPARE(m_repos->checks().get(beer)->primaryEntryId, own);

        Check standardCopy = *m_repos->checks().get(standard);
        standardCopy.primaryEntryId = foreign; // a check that is not a beer check
        expectWarning();
        QVERIFY(!m_repos->checks().update(standardCopy));
        QCOMPARE(m_repos->checks().get(standard)->primaryEntryId, qint64(-1));
        QCOMPARE(changed.count(), 0);
    }

    void aFailingCheckWriteLeavesTheContentUnchanged()
    {
        CheckRepository &checks = m_repos->checks();
        QSignalSpy changed(checks.notifier(), &RepositoryNotifier::changed);
        QSignalSpy removed(checks.notifier(), &RepositoryNotifier::removed);

        Check orphan;
        orphan.sessionId = 9999; // a session that does not exist
        orphan.guestId = m_session.guestId;
        expectWarning();
        QCOMPARE(checks.add(orphan), qint64(-1));
        QCOMPARE(checks.count(), 1);

        removeRow(QStringLiteral("guest_check"), m_check.id);
        Check copy = *checks.get(m_check.id);
        copy.type = CheckType::Standard;
        expectWarning();
        QVERIFY(!checks.update(copy));
        expectWarning();
        QVERIFY(!checks.remove(m_check.id));
        QCOMPARE(checks.get(m_check.id)->type, CheckType::Unknown);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(removed.count(), 0);
    }

    void removingACheckDropsItsEntries()
    {
        const qint64 checkId = addCheck(m_session.id, CheckType::Standard);
        const qint64 entryId = addStandardEntry(checkId, QStringLiteral("Utopenec"), 1);
        const qint64 other = addStandardEntry(m_check.id, QStringLiteral("Guláš"), 1);
        QVERIFY(m_repos->checks().remove(checkId));
        QVERIFY(!m_repos->entries().get(entryId));
        QVERIFY(m_repos->entries().get(other));
        QCOMPARE(stored()->entries().count(), 1);
    }

    // ---- EntryRepository: a standard check ----

    void entriesAddGetUpdateRemove()
    {
        const qint64 checkId = standardCheck();
        EntryRepository &entries = m_repos->entries();
        const qint64 id = addStandardEntry(checkId, QStringLiteral("Utopenec"), 2);
        QVERIFY(id > 0);
        QCOMPARE(entries.get(id)->checkId, checkId);
        QCOMPARE(entries.get(id)->count, 2);
        QCOMPARE(entries.get(id)->item.name, QStringLiteral("Utopenec"));
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 1);
        QCOMPARE(TestHelpers::checkEntries(checkId).at(0).count, 2);

        Entry copy = *entries.get(id);
        copy.count = 5;
        copy.item.name = QStringLiteral("Utopenec velký");
        copy.item.price = 99.0;
        QVERIFY(entries.update(copy));
        QCOMPARE(entries.get(id)->count, 5);
        QCOMPARE(TestHelpers::checkEntries(checkId).at(0).count, 5);
        QCOMPARE(TestHelpers::checkEntries(checkId).at(0).item.name, QStringLiteral("Utopenec velký"));
        QCOMPARE(TestHelpers::checkEntries(checkId).at(0).item.price, std::optional<double>(99.0));

        QVERIFY(entries.remove(id));
        QVERIFY(!entries.get(id));
        QVERIFY(TestHelpers::checkEntries(checkId).isEmpty());
    }

    void theRowsOfACheckKeepTheirOrder()
    {
        const qint64 checkId = standardCheck();
        const qint64 a = addStandardEntry(checkId, QStringLiteral("A"), 1);
        const qint64 b = addStandardEntry(checkId, QStringLiteral("B"), 1);
        const qint64 c = addStandardEntry(checkId, QStringLiteral("C"), 1);
        addStandardEntry(addCheck(m_session.id, CheckType::Standard), QStringLiteral("Other"), 1);
        QVERIFY(m_repos->entries().remove(b));
        const qint64 d = addStandardEntry(checkId, QStringLiteral("D"), 1);

        QList<qint64> ids;
        for (const auto &entry : m_repos->entries().ofCheck(checkId))
            ids << entry->id;
        QCOMPARE(ids, (QList<qint64>{a, c, d}));
        QVERIFY(m_repos->entries().get(c)->position < m_repos->entries().get(d)->position);
        // The positions of the memory are those of the database
        const QList<Entry> rows = TestHelpers::checkEntries(checkId);
        QCOMPARE(rows.size(), 3);
        for (const Entry &row : rows)
            QCOMPARE(m_repos->entries().get(row.id)->position, row.position);
    }

    void entriesAreKeptInIdOrderAcrossChecks()
    {
        const qint64 checkId = addCheck(m_session.id, CheckType::Standard);
        const qint64 a = addStandardEntry(m_check.id, QStringLiteral("A"), 1);
        const qint64 b = addStandardEntry(checkId, QStringLiteral("B"), 1);
        QList<qint64> ids;
        for (const auto &entry : m_repos->entries())
            ids << entry->id;
        QCOMPARE(ids, (QList<qint64>{a, b}));
    }

    // ---- EntryRepository: the addition times (Q54) ----

    void theAdditionTimesAreWrittenWithTheEntry()
    {
        const qint64 checkId = standardCheck();
        Entry entry = Entry::fromItem(itemOf(ItemCategory::Food, QStringLiteral("F")), 3);
        entry.checkId = checkId;
        entry.additionTimes = {100, 200, 300};
        const qint64 id = m_repos->entries().add(entry);
        QVERIFY(id > 0);
        QCOMPARE(m_repos->entries().get(id)->additionTimes, (QList<qint64>{100, 200, 300}));
        QCOMPARE(TestHelpers::entryRecordTimes(id), (QList<qint64>{100, 200, 300}));
        QCOMPARE(TestHelpers::checkEntries(checkId).at(0).additionTimes, (QList<qint64>{100, 200, 300}));
    }

    void aNewTailIsInsertedAndARemovedTailDeleted()
    {
        const qint64 checkId = standardCheck();
        Entry entry = Entry::fromItem(itemOf(ItemCategory::Food, QStringLiteral("F")), 1);
        entry.checkId = checkId;
        entry.additionTimes = {100};
        const qint64 id = m_repos->entries().add(entry);

        Entry copy = *m_repos->entries().get(id);
        copy.additionTimes = {100, 200, 300}; // two "+"
        copy.count = 3;
        QVERIFY(m_repos->entries().update(copy));
        QCOMPARE(TestHelpers::entryRecordTimes(id), (QList<qint64>{100, 200, 300}));
        QCOMPARE(m_repos->entries().get(id)->additionTimes, (QList<qint64>{100, 200, 300}));

        copy = *m_repos->entries().get(id);
        copy.additionTimes = {100, 200}; // one "-"
        copy.count = 2;
        QVERIFY(m_repos->entries().update(copy));
        QCOMPARE(TestHelpers::entryRecordTimes(id), (QList<qint64>{100, 200}));

        copy = *m_repos->entries().get(id);
        copy.additionTimes = {}; // all of them removed
        copy.count = 0;
        QVERIFY(m_repos->entries().update(copy));
        QVERIFY(TestHelpers::entryRecordTimes(id).isEmpty());
        QVERIFY(m_repos->entries().get(id)->additionTimes.isEmpty());

        // The same through a stored copy of the database
        QCOMPARE(stored()->entries().get(id)->count, 0);
    }

    void removingAnEntryDeletesItsAdditionTimes()
    {
        const qint64 checkId = standardCheck();
        Entry entry = Entry::fromItem(itemOf(ItemCategory::Food, QStringLiteral("F")), 2);
        entry.checkId = checkId;
        entry.additionTimes = {1, 2};
        const qint64 id = m_repos->entries().add(entry);
        QVERIFY(m_repos->entries().remove(id));
        QVERIFY(TestHelpers::entryRecordTimes(id).isEmpty());
    }

    void anEntryWithoutAdditionTimesKeepsAnEmptyList()
    {
        const qint64 id = addStandardEntry(standardCheck(), QStringLiteral("Old"), 4);
        QVERIFY(m_repos->entries().get(id)->additionTimes.isEmpty());
        QVERIFY(stored()->entries().get(id)->additionTimes.isEmpty());
    }

    // ---- EntryRepository: the rules of the beer check (SPEC 3.8) ----

    void aBeerCheckAcceptsOnlyBeerWineAndDrink()
    {
        const qint64 checkId = beerCheck();
        EntryRepository &entries = m_repos->entries();
        QVERIFY(addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("Beer"))) > 0);
        QVERIFY(addBeerEntry(checkId, itemOf(ItemCategory::Wine, QStringLiteral("Wine"))) > 0);
        QVERIFY(addBeerEntry(checkId, itemOf(ItemCategory::Drink, QStringLiteral("Drink"))) > 0);

        QSignalSpy added(entries.notifier(), &RepositoryNotifier::added);
        Entry food = Entry::fromItem(itemOf(ItemCategory::Food, QStringLiteral("Food")), 1);
        food.checkId = checkId;
        expectWarning();
        QCOMPARE(entries.add(food), qint64(-1));
        QCOMPARE(entries.ofCheck(checkId).size(), 3);
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 3);
        QCOMPARE(added.count(), 0);
    }

    void aBeerCheckHasOneEntryPerItem()
    {
        const qint64 checkId = beerCheck();
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        Entry entry = Entry::fromItem(*TestHelpers::item(kozel), 1);
        entry.checkId = checkId;
        QVERIFY(m_repos->entries().add(entry) > 0);
        expectWarning();
        QCOMPARE(m_repos->entries().add(entry), qint64(-1));
        QCOMPARE(m_repos->entries().ofCheck(checkId).size(), 1);
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 1);

        // A standard check takes the same item again
        const qint64 standard = standardCheck();
        Entry again = Entry::fromItem(*TestHelpers::item(kozel), 1);
        again.checkId = standard;
        QVERIFY(m_repos->entries().add(again) > 0);
        QVERIFY(m_repos->entries().add(again) > 0);
    }

    void aDeletedItemDoesNotBlockTheBeerCheck()
    {
        const qint64 checkId = beerCheck();
        // Two entries made from items that were deleted have no id to compare
        QVERIFY(addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("Gone 1"))) > 0);
        QVERIFY(addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("Gone 2"))) > 0);
        QCOMPARE(m_repos->entries().ofCheck(checkId).size(), 2);
    }

    void theFirstEntryOfABeerCheckIsThePrimaryEntry()
    {
        const qint64 checkId = beerCheck();
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, qint64(-1));
        QSignalSpy changed(m_repos->checks().notifier(), &RepositoryNotifier::changed);

        const qint64 first = addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);
        QCOMPARE(TestHelpers::guestCheck(checkId)->primaryEntryId, first);
        QCOMPARE(changed.count(), 1);

        const qint64 second = addBeerEntry(checkId, itemOf(ItemCategory::Wine, QStringLiteral("B")));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);
        QVERIFY(second > first);
        QCOMPARE(changed.count(), 1); // the primary entry did not change
    }

    void aStandardCheckHasNoPrimaryEntry()
    {
        const qint64 checkId = standardCheck();
        addStandardEntry(checkId, QStringLiteral("A"), 1);
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, qint64(-1));
    }

    void removingThePrimaryEntryMakesTheFirstEntryPrimary()
    {
        const qint64 checkId = beerCheck();
        const qint64 first = addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        const qint64 second = addBeerEntry(checkId, itemOf(ItemCategory::Wine, QStringLiteral("B")));
        const qint64 third = addBeerEntry(checkId, itemOf(ItemCategory::Drink, QStringLiteral("C")));
        Check copy = *m_repos->checks().get(checkId);
        copy.primaryEntryId = third;
        QVERIFY(m_repos->checks().update(copy));

        QSignalSpy checkChanged(m_repos->checks().notifier(), &RepositoryNotifier::changed);
        QVERIFY(m_repos->entries().remove(third));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);
        QCOMPARE(TestHelpers::guestCheck(checkId)->primaryEntryId, first);
        QCOMPARE(checkChanged.count(), 1);

        // Removing an entry that is not the primary one leaves the primary entry alone
        QVERIFY(m_repos->entries().remove(second));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, first);
        QCOMPARE(checkChanged.count(), 1);

        // and the first of the remaining entries takes over when the primary entry goes
        const qint64 fourth = addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("D")));
        QVERIFY(m_repos->entries().remove(first));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, fourth);
    }

    void theLastEntryOfABeerCheckCannotBeRemoved()
    {
        const qint64 checkId = beerCheck();
        const qint64 only = addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        QSignalSpy removed(m_repos->entries().notifier(), &RepositoryNotifier::removed);
        expectWarning();
        QVERIFY(!m_repos->entries().remove(only));
        QVERIFY(m_repos->entries().get(only));
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, only);
        QCOMPARE(removed.count(), 0);
        QCOMPARE(TestHelpers::checkEntries(checkId).size(), 1);
    }

    void aStandardCheckLetsTheLastEntryGo()
    {
        const qint64 id = addStandardEntry(standardCheck(), QStringLiteral("A"), 1);
        QVERIFY(m_repos->entries().remove(id));
    }

    void anEntryCannotTakeAnItemThatIsOnTheBeerCheckAlready()
    {
        const qint64 checkId = beerCheck();
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        const qint64 pilsner = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Pilsner")));
        Entry a = Entry::fromItem(*TestHelpers::item(kozel), 1);
        a.checkId = checkId;
        Entry b = Entry::fromItem(*TestHelpers::item(pilsner), 1);
        b.checkId = checkId;
        const qint64 first = m_repos->entries().add(a);
        const qint64 second = m_repos->entries().add(b);
        QVERIFY(first > 0 && second > 0);

        Entry copy = *m_repos->entries().get(second);
        copy.itemId = kozel;
        copy.item = *TestHelpers::item(kozel);
        expectWarning();
        QVERIFY(!m_repos->entries().update(copy));
        QCOMPARE(m_repos->entries().get(second)->itemId, pilsner);
        QCOMPARE(TestHelpers::checkEntries(checkId).at(1).itemId, pilsner);

        // The reference to the item can be cut, then the same item can be added again (the check editing dialog)
        Entry forgotten = *m_repos->entries().get(first);
        forgotten.itemId = -1;
        QVERIFY(m_repos->entries().update(forgotten));
        QCOMPARE(m_repos->entries().get(first)->itemId, qint64(-1));
        QCOMPARE(m_repos->entries().get(first)->item.name, QStringLiteral("Kozel"));
        QVERIFY(m_repos->entries().add(a) > 0);
    }

    void anEntryOfABeerCheckKeepsItsCategoryRules()
    {
        const qint64 checkId = beerCheck();
        const qint64 id = addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        Entry copy = *m_repos->entries().get(id);
        copy.item.category = ItemCategory::Food;
        expectWarning();
        QVERIFY(!m_repos->entries().update(copy));
        QCOMPARE(m_repos->entries().get(id)->item.category, ItemCategory::Beer);
    }

    void anEntryCannotMoveToAnotherCheckOrGetANegativeCounter()
    {
        const qint64 checkId = addCheck(m_session.id, CheckType::Standard);
        const qint64 id = addStandardEntry(checkId, QStringLiteral("A"), 1);
        Entry copy = *m_repos->entries().get(id);
        copy.checkId = m_check.id;
        expectWarning();
        QVERIFY(!m_repos->entries().update(copy));
        copy = *m_repos->entries().get(id);
        copy.count = -1;
        expectWarning();
        QVERIFY(!m_repos->entries().update(copy));
        QCOMPARE(m_repos->entries().get(id)->checkId, checkId);
        QCOMPARE(m_repos->entries().get(id)->count, 1);
    }

    // ---- EntryRepository: notifications and failing writes ----

    void entryNotifications()
    {
        const qint64 checkId = standardCheck();
        EntryRepository &entries = m_repos->entries();
        QSignalSpy added(entries.notifier(), &RepositoryNotifier::added);
        QSignalSpy changed(entries.notifier(), &RepositoryNotifier::changed);
        QSignalSpy removed(entries.notifier(), &RepositoryNotifier::removed);
        const qint64 id = addStandardEntry(checkId, QStringLiteral("N"), 1);
        Entry copy = *entries.get(id);
        copy.count = 2;
        QVERIFY(entries.update(copy));
        QVERIFY(entries.remove(id));
        QCOMPARE(added.count(), 1);
        QCOMPARE(added.at(0).at(0).toLongLong(), id);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(changed.at(0).at(0).toLongLong(), id);
        QCOMPARE(removed.count(), 1);
        QCOMPARE(removed.at(0).at(0).toLongLong(), id);
    }

    void anEntryIsAddedBeforeTheNotificationAndTheCheckIsUpToDate()
    {
        const qint64 checkId = beerCheck();
        qint64 primaryWhenNotified = -2;
        bool knownWhenNotified = false;
        connect(m_repos->checks().notifier(), &RepositoryNotifier::changed, this, [&](qint64 id) {
            primaryWhenNotified = m_repos->checks().get(id)->primaryEntryId;
            knownWhenNotified = m_repos->entries().contains(primaryWhenNotified);
        });
        const qint64 first = addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
        QCOMPARE(primaryWhenNotified, first);
        QVERIFY(knownWhenNotified); // the entry is in the repository when the check tells about it
    }

    void aFailingEntryWriteLeavesTheContentUnchanged()
    {
        const qint64 checkId = standardCheck();
        EntryRepository &entries = m_repos->entries();
        const qint64 id = addStandardEntry(checkId, QStringLiteral("Keep"), 1);
        QSignalSpy changed(entries.notifier(), &RepositoryNotifier::changed);
        QSignalSpy removed(entries.notifier(), &RepositoryNotifier::removed);

        Entry orphan = Entry::fromItem(itemOf(ItemCategory::Food, QStringLiteral("X")), 1);
        orphan.checkId = 9999; // a check that does not exist
        expectWarning();
        QCOMPARE(entries.add(orphan), qint64(-1));
        Entry unattached = orphan;
        unattached.checkId = -1;
        expectWarning();
        QCOMPARE(entries.add(unattached), qint64(-1));

        removeRow(QStringLiteral("check_entry"), id);
        Entry copy = *entries.get(id);
        copy.count = 7;
        expectWarning();
        QVERIFY(!entries.update(copy));
        expectWarning();
        QVERIFY(!entries.remove(id));
        QCOMPARE(entries.get(id)->count, 1);
        QCOMPARE(entries.count(), 1);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(removed.count(), 0);
    }

    void aRefusedUpdateWritesNoAdditionTimes()
    {
        const qint64 checkId = standardCheck();
        Entry entry = Entry::fromItem(itemOf(ItemCategory::Food, QStringLiteral("F")), 1);
        entry.checkId = checkId;
        entry.additionTimes = {10};
        const qint64 id = m_repos->entries().add(entry);

        // The counter is refused: nothing of the update is written, neither the times
        Entry copy = *m_repos->entries().get(id);
        copy.additionTimes = {10, 20};
        copy.count = -5;
        expectWarning();
        QVERIFY(!m_repos->entries().update(copy));
        QCOMPARE(TestHelpers::entryRecordTimes(id), (QList<qint64>{10}));
        QCOMPARE(m_repos->entries().get(id)->additionTimes, (QList<qint64>{10}));
    }

    void deletingAnItemClearsTheReferenceOfItsEntries()
    {
        const qint64 checkId = standardCheck();
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        const qint64 other = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Other")));
        Entry a = Entry::fromItem(*TestHelpers::item(kozel), 2);
        a.checkId = checkId;
        Entry b = Entry::fromItem(*TestHelpers::item(other), 1);
        b.checkId = checkId;
        const qint64 first = m_repos->entries().add(a);
        const qint64 second = m_repos->entries().add(b);

        QSignalSpy changed(m_repos->entries().notifier(), &RepositoryNotifier::changed);
        QVERIFY(TestHelpers::removeItem(kozel));
        QCOMPARE(m_repos->entries().get(first)->itemId, qint64(-1));
        QCOMPARE(m_repos->entries().get(first)->item.name, QStringLiteral("Kozel")); // the values stay
        QCOMPARE(m_repos->entries().get(second)->itemId, other);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(stored()->entries().get(first)->itemId, qint64(-1));
    }

    // ---- transactions over several repositories ----

    void aCommittedTransactionKeepsTheWritesOfSeveralRepositories()
    {
        qint64 checkId = -1;
        qint64 entryId = -1;
        {
            Repositories::Transaction transaction = m_repos->transaction();
            QVERIFY(transaction.isActive());
            Check check;
            check.sessionId = m_session.id;
            check.guestId = m_session.guestId;
            check.type = CheckType::Standard;
            checkId = m_repos->checks().add(check);
            QVERIFY(checkId > 0);
            entryId = addStandardEntry(checkId, QStringLiteral("T"), 1);
            QVERIFY(entryId > 0);
            QVERIFY(transaction.commit());
        }
        QVERIFY(!m_db->inTransaction());

        Database reopened(m_path);
        QVERIFY(reopened.open());
        Repositories repos;
        repos.load(reopened);
        QVERIFY(repos.checks().get(checkId));
        QCOMPARE(repos.entries().get(entryId)->item.name, QStringLiteral("T"));
    }

    void aRolledBackTransactionRestoresAllTheRuntimeRepositories()
    {
        const qint64 keepCheck = standardCheck();
        const qint64 keepEntry = addStandardEntry(keepCheck, QStringLiteral("Keep"), 1);
        QSignalSpy sessionsReset(m_repos->sessions().notifier(), &RepositoryNotifier::reset);
        QSignalSpy checksReset(m_repos->checks().notifier(), &RepositoryNotifier::reset);
        QSignalSpy entriesReset(m_repos->entries().notifier(), &RepositoryNotifier::reset);
        {
            Repositories::Transaction transaction = m_repos->transaction();
            QVERIFY(transaction.isActive());
            QVERIFY(addSession() > 0);
            QVERIFY(addCheck(m_session.id, CheckType::Standard) > 0);
            QVERIFY(addStandardEntry(keepCheck, QStringLiteral("Gone"), 1) > 0);
            QVERIFY(m_repos->entries().remove(keepEntry));
            // the scope ends without commit()
        }
        QVERIFY(!m_repos->inTransaction());
        QCOMPARE(m_repos->sessions().count(), 1);
        QCOMPARE(m_repos->checks().count(), 1);
        QCOMPARE(m_repos->entries().count(), 1);
        QCOMPARE(m_repos->entries().get(keepEntry)->item.name, QStringLiteral("Keep"));
        QCOMPARE(stored()->entries().count(), 1);
        QCOMPARE(sessionsReset.count(), 1);
        QCOMPARE(checksReset.count(), 1);
        QCOMPARE(entriesReset.count(), 1);
    }

    void anEntryWriteInsideATransactionIsOneWithTheTransaction()
    {
        const qint64 checkId = beerCheck();
        {
            Repositories::Transaction transaction = m_repos->transaction();
            addBeerEntry(checkId, itemOf(ItemCategory::Beer, QStringLiteral("A")));
            // inside a transaction the entry writes do not commit on their own
            QVERIFY(m_db->inTransaction());
        }
        QVERIFY(m_repos->entries().ofCheck(checkId).isEmpty());
        QCOMPARE(m_repos->checks().get(checkId)->primaryEntryId, qint64(-1));
        QVERIFY(TestHelpers::checkEntries(checkId).isEmpty());
    }

    void aFailedEntryWriteOutsideATransactionLeavesNoTrace()
    {
        const qint64 checkId = standardCheck();
        Entry entry = Entry::fromItem(itemOf(ItemCategory::Food, QStringLiteral("F")), 1);
        entry.checkId = checkId;
        entry.itemId = 9999; // an item that does not exist: the foreign key refuses the row
        entry.additionTimes = {1, 2};
        expectWarning();
        QCOMPARE(m_repos->entries().add(entry), qint64(-1));
        QVERIFY(!m_db->inTransaction());
        QVERIFY(TestHelpers::checkEntries(checkId).isEmpty());
    }

    // ---- the current session, the closed sessions and the first session of a database (milestone 35r2) ----

    void openingTheDatabaseCreatesNoSessionTheRepositoriesDo()
    {
        Database fresh(Database::memoryPath());
        QVERIFY(fresh.open());
        const auto rows = [&fresh](const QString &table) {
            QSqlQuery query = fresh.prepare(QStringLiteral("SELECT COUNT(*) FROM %1").arg(table));
            return fresh.run(query) && query.next() ? query.value(0).toInt() : -1;
        };
        QCOMPARE(rows(QStringLiteral("session")), 0);
        QCOMPARE(rows(QStringLiteral("guest_check")), 0);
        QCOMPARE(rows(QStringLiteral("guest")), 0);

        Repositories repositories;
        repositories.load(fresh);
        QCOMPARE(rows(QStringLiteral("session")), 1);
        QCOMPARE(rows(QStringLiteral("guest_check")), 1);
        QCOMPARE(rows(QStringLiteral("guest")), 1);
        const auto session = repositories.currentSession();
        QVERIFY(session);
        QCOMPARE(session->state, SessionState::New);
        QCOMPARE(session->guestId, repositories.guests().first()->id);
        const auto check = repositories.currentCheck();
        QVERIFY(check);
        QCOMPARE(check->sessionId, session->id);
        QCOMPARE(check->guestId, session->guestId);
        QCOMPARE(check->type, CheckType::Unknown);
        QCOMPARE(repositories.guests().first()->name, repositories.defaultGuestName());
    }

    void anExistingSessionAndGuestAreKeptByLoading()
    {
        Repositories again;
        again.load(*m_db);
        QCOMPARE(again.sessions().count(), 1);
        QCOMPARE(again.checks().count(), 1);
        QCOMPARE(again.guests().count(), 1);
        QCOMPARE(again.currentSession()->id, m_session.id);
    }

    void aClosedSessionIsFollowedByANewOne()
    {
        Session session = m_session;
        QVERIFY(session.start(CheckType::Standard, QDateTime(QDate(2026, 5, 1), QTime(18, 0))));
        QVERIFY(session.close(QDateTime(QDate(2026, 5, 1), QTime(23, 0))));
        QVERIFY(m_repos->sessions().update(session));
        QVERIFY(!m_repos->currentSession());
        QVERIFY(!m_repos->currentCheck());

        QSignalSpy added(m_repos->sessions().notifier(), &RepositoryNotifier::added);
        QVERIFY(m_repos->ensureCurrentSession());
        QCOMPARE(added.count(), 1);
        QCOMPARE(m_repos->sessions().count(), 2);
        QCOMPARE(m_repos->guests().count(), 1); // the guest is kept
        const auto current = m_repos->currentSession();
        QVERIFY(current);
        QVERIFY(current->id != m_session.id);
        QCOMPARE(current->state, SessionState::New);
        QCOMPARE(current->guestId, m_session.guestId);
        QCOMPARE(m_repos->currentCheck()->sessionId, current->id);
        QCOMPARE(m_repos->currentCheck()->type, CheckType::Unknown);

        // With an open session there is nothing to do
        QVERIFY(m_repos->ensureCurrentSession());
        QCOMPARE(added.count(), 1);
        QCOMPARE(m_repos->sessions().count(), 2);
    }

    void ensuringTheCurrentSessionJoinsTheTransactionOfTheCaller()
    {
        Session session = m_session;
        QVERIFY(session.start(CheckType::Standard, QDateTime(QDate(2026, 5, 1), QTime(18, 0))));
        QVERIFY(session.close(QDateTime(QDate(2026, 5, 1), QTime(23, 0))));
        {
            Repositories::Transaction transaction = m_repos->transaction();
            QVERIFY(m_repos->sessions().update(session));
            QVERIFY(m_repos->ensureCurrentSession());
            QVERIFY(m_db->inTransaction()); // it did not commit on its own
            QCOMPARE(m_repos->sessions().count(), 2);
        }
        // Rolled back: the closed session and the next one are gone
        QCOMPARE(m_repos->sessions().count(), 1);
        QCOMPARE(m_repos->currentSession()->id, m_session.id);
        QCOMPARE(m_repos->currentSession()->state, SessionState::New);
        QCOMPARE(stored()->sessions().count(), 1);

        {
            Repositories::Transaction transaction = m_repos->transaction();
            QVERIFY(m_repos->sessions().update(session));
            QVERIFY(m_repos->ensureCurrentSession());
            QVERIFY(transaction.commit());
        }
        QCOMPARE(stored()->sessions().count(), 2);
        QCOMPARE(stored()->currentSession()->state, SessionState::New);
    }

    void theClosedSessionsAreNewestFirst()
    {
        const auto closedSession = [this](const QDate &date, const QString &name) {
            Session session;
            session.guestId = m_session.guestId;
            session.name = name;
            session.date = date;
            session.state = SessionState::Closed;
            return m_repos->sessions().add(session);
        };
        const qint64 older = closedSession(QDate(2026, 5, 1), QStringLiteral("older"));
        const qint64 firstOfDay = closedSession(QDate(2026, 5, 3), QStringLiteral("first"));
        const qint64 secondOfDay = closedSession(QDate(2026, 5, 3), QStringLiteral("second"));
        QVERIFY(older > 0 && firstOfDay > 0 && secondOfDay > 0);

        QList<qint64> ids;
        for (const auto &session : m_repos->sessions().closed())
            ids << session->id;
        // By date, then by id, both descending; the open session is not listed
        QCOMPARE(ids, (QList<qint64>{secondOfDay, firstOfDay, older}));
        QCOMPARE(m_repos->currentSession()->id, m_session.id);
    }

    void theCheckOfAGuestInASessionIsFound()
    {
        const qint64 other = addSession();
        const qint64 otherCheck = addCheck(other, CheckType::Standard);
        QCOMPARE(m_repos->checks().of(m_session.id, m_session.guestId)->id, m_check.id);
        QCOMPARE(m_repos->checks().of(other, m_session.guestId)->id, otherCheck);
        QVERIFY(!m_repos->checks().of(other, m_session.guestId + 1));
        QVERIFY(!m_repos->checks().of(other + 1, m_session.guestId));
    }

    void theLastBeerItemIsThatOfTheLastBeerCheckOfTheGuest()
    {
        const qint64 guestId = m_session.guestId;
        QVERIFY(!m_repos->lastBeerItemId(guestId)); // the check of the new session has no primary entry
        const qint64 kozel = TestHelpers::addItem(itemOf(ItemCategory::Beer, QStringLiteral("Kozel")));
        const qint64 wine = TestHelpers::addItem(itemOf(ItemCategory::Wine, QStringLiteral("Veltlin")));

        // A standard check is not a beer check
        const qint64 standard = addCheck(addSession(), CheckType::Standard);
        QVERIFY(standard > 0);
        QVERIFY(!m_repos->lastBeerItemId(guestId));

        Check first = m_check;
        first.type = CheckType::Beer;
        QVERIFY(TestHelpers::storeBeerCheck(first, *TestHelpers::item(kozel), 1));
        QCOMPARE(m_repos->lastBeerItemId(guestId), std::optional<qint64>(kozel));
        QVERIFY(!m_repos->lastBeerItemId(guestId + 1)); // another guest

        // The check with the highest id wins
        const qint64 secondCheck = addCheck(addSession(), CheckType::Beer);
        Check second = *TestHelpers::guestCheck(secondCheck);
        QVERIFY(TestHelpers::storeBeerCheck(second, *TestHelpers::item(wine), 1));
        QCOMPARE(m_repos->lastBeerItemId(guestId), std::optional<qint64>(wine));

        // The reference is cleared when the item is deleted: there is no item to offer (not the one before)
        QVERIFY(TestHelpers::removeItem(wine));
        QVERIFY(!m_repos->lastBeerItemId(guestId));
    }

private:
    // What the database holds now: the repositories loaded from it again
    std::unique_ptr<Repositories> stored() const
    {
        auto repositories = std::make_unique<Repositories>();
        repositories->load(*m_db);
        return repositories;
    }
    // Deletes a row behind the back of the repositories
    void removeRow(const QString &table, qint64 id) const
    {
        QSqlQuery query = m_db->prepare(QStringLiteral("DELETE FROM %1 WHERE id = ?").arg(table));
        query.addBindValue(id);
        QVERIFY(m_db->run(query));
    }

    qint64 addSession()
    {
        Session session;
        session.guestId = m_session.guestId;
        return m_repos->sessions().add(session);
    }
    qint64 addCheck(qint64 sessionId, CheckType type)
    {
        Check check;
        check.sessionId = sessionId;
        check.guestId = m_session.guestId;
        check.type = type;
        return m_repos->checks().add(check);
    }
    // The check of the current session, made a standard / beer check
    qint64 standardCheck() { return changeType(CheckType::Standard); }
    qint64 beerCheck() { return changeType(CheckType::Beer); }
    qint64 changeType(CheckType type)
    {
        Check copy = *m_repos->checks().get(m_check.id);
        copy.type = type;
        return m_repos->checks().update(copy) ? m_check.id : -1;
    }
    qint64 addStandardEntry(qint64 checkId, const QString &name, int count)
    {
        Entry entry = Entry::fromItem(itemOf(ItemCategory::Food, name), count);
        entry.checkId = checkId;
        return m_repos->entries().add(entry);
    }
    qint64 addBeerEntry(qint64 checkId, const Item &item)
    {
        Entry entry = Entry::fromItem(item, 1);
        entry.checkId = checkId;
        return m_repos->entries().add(entry);
    }

    QTemporaryDir m_dir;
    QString m_path;
    std::unique_ptr<Database> m_db;
    std::unique_ptr<Repositories> m_repos;
    std::unique_ptr<Repositories::ScopedInstance> m_scope;
    Session m_session;
    Check m_check;
};

QTEST_GUILESS_MAIN(TstRuntimeRepositories)
#include "tst_runtimerepositories.moc"

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "checkmodel.h"
#include "database.h"
#include "testhelpers.h"
#include "sessioncontroller.h"
#include "sessionmodel.h"

#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

namespace {

const QDateTime evening(QDate(2026, 11, 15), QTime(20, 30));

Item beerItem(const QString &name)
{
    Item item = Item::defaults();
    item.name = name;
    return item;
}

// Adds a closed session of the implicit guest with a check of the given type and returns the id of the session
qint64 addClosedSession(Database &db, const QString &name, const QDate &date, CheckType type)
{
    Session session;
    session.guestId = TestHelpers::firstGuest()->id;
    session.state = SessionState::New;
    session.name = name;
    session.date = date;
    if (!session.start(type, QDateTime(date, QTime(19, 0))) || !session.close(QDateTime(date, QTime(23, 0))))
        return -1;
    session.name = name;
    session.date = date;
    session.id = TestHelpers::insertSession(session);

    Check check;
    check.sessionId = session.id;
    check.guestId = session.guestId;
    check.type = type;
    if (TestHelpers::insertGuestCheck(check) < 0)
        return -1;
    return session.id;
}

Entry entry(const QString &name, int count)
{
    Entry data;
    TestHelpers::setItem(data, beerItem(name));
    data.count = count;
    return data;
}

QStringList names(const SessionModel &model)
{
    QStringList result;
    for (int row = 0; row < model.rowCount(); ++row)
        result << model.data(model.index(row), SessionModel::NameRole).toString();
    return result;
}

} // namespace

class TstSessionModel : public QObject
{
    Q_OBJECT

private slots:
    void init() { QVERIFY(m_dir.isValid()); m_path = m_dir.filePath(QStringLiteral("test.db")); }
    void cleanup() { QFile::remove(m_path); }

    void emptyAtStart()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        SessionModel model;
        QCOMPARE(model.rowCount(), 0);
        QCOMPARE(model.property("count").toInt(), 0);
    }

    void aNewAndAnActiveSessionAreNotListed()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        SessionModel model;
        QCOMPARE(model.rowCount(), 0); // the new session

        Session current = *TestHelpers::currentSession();
        QVERIFY(current.start(CheckType::Standard, evening));
        QVERIFY(TestHelpers::updateSession(current));
        model.reload();
        QCOMPARE(model.rowCount(), 0); // the active session

        QVERIFY(addClosedSession(db, QStringLiteral("Closed"), QDate(2026, 11, 1), CheckType::Standard) > 0);
        model.reload();
        QCOMPARE(names(model), QStringList{QStringLiteral("Closed")});
    }

    void newestFirst()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        addClosedSession(db, QStringLiteral("B"), QDate(2026, 3, 10), CheckType::Standard);
        addClosedSession(db, QStringLiteral("A"), QDate(2026, 1, 5), CheckType::Standard);
        addClosedSession(db, QStringLiteral("D"), QDate(2026, 11, 2), CheckType::Standard);
        addClosedSession(db, QStringLiteral("C"), QDate(2026, 3, 10), CheckType::Standard); // same date, created later

        SessionModel model;
        QCOMPARE(names(model), (QStringList{QStringLiteral("D"), QStringLiteral("C"), QStringLiteral("B"),
                                            QStringLiteral("A")}));
    }

    void summaryOfABeerCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = addClosedSession(db, QStringLiteral("Beers"), QDate(2026, 5, 1), CheckType::Beer);
        Check check = *TestHelpers::guestCheckOf(id, TestHelpers::firstGuest()->id);
        Item pilsner = beerItem(QStringLiteral("Pilsner Urquell Velký"));
        pilsner.volumeMl = 500;
        pilsner.alcohol = 4.7;
        QVERIFY(TestHelpers::storeBeerCheck(check, pilsner, 12));

        SessionModel model;
        QCOMPARE(model.rowCount(), 1);
        const QModelIndex index = model.index(0);
        QCOMPARE(model.data(index, SessionModel::BeerCheckRole).toBool(), true);
        QCOMPARE(model.data(index, SessionModel::CountRole).toInt(), 12);
        QCOMPARE(model.data(index, SessionModel::BeerNameRole).toString(), QStringLiteral("Pilsner Urquell Velký"));
        QCOMPARE(model.data(index, SessionModel::BeerVolumeMlRole).toInt(), 500);
        QCOMPARE(model.data(index, SessionModel::BeerAlcoholRole).toDouble(), 4.7);
        // the summary has the entries of a beer check too: here the primary entry with its counter
        const QVariantList entries = model.entries(id);
        QCOMPARE(entries.size(), 1);
        QCOMPARE(entries.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Pilsner Urquell Velký"));
        QCOMPARE(entries.at(0).toMap().value(QStringLiteral("count")).toInt(), 12);
    }

    void theSummaryEntriesHaveTheCommonRolesOfAnEntry()
    {
        // The keys EntryDisplay reads (milestone 35u1, Q60)
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = addClosedSession(db, QStringLiteral("Beers"), QDate(2026, 5, 1), CheckType::Beer);
        Check check = *TestHelpers::guestCheckOf(id, TestHelpers::firstGuest()->id);
        QVERIFY(TestHelpers::storeBeerCheck(check, beerItem(QStringLiteral("Pilsner Urquell Velký")), 2));

        SessionModel model;
        const QVariantList entries = model.entries(id);
        QCOMPARE(entries.size(), 1);
        const QVariantMap entry = entries.at(0).toMap();
        QCOMPARE(QStringList(entry.keys()),
                 (QStringList{QStringLiteral("alcohol"), QStringLiteral("category"), QStringLiteral("count"),
                              QStringLiteral("entryId"), QStringLiteral("name"), QStringLiteral("primary"),
                              QStringLiteral("volumeMl")}));
        QCOMPARE(entry.value(QStringLiteral("entryId")).toLongLong(), TestHelpers::guestCheckOf(id, TestHelpers::firstGuest()->id)->primaryEntryId);
        QCOMPARE(entry.value(QStringLiteral("primary")).toBool(), true);
        QCOMPARE(entry.value(QStringLiteral("count")).toInt(), 2);
    }

    void aBeerCheckCountsItsStandardEntriesBesideThePrimaryOne()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = addClosedSession(db, QStringLiteral("Beers"), QDate(2026, 5, 1), CheckType::Beer);
        Check check = *TestHelpers::guestCheckOf(id, TestHelpers::firstGuest()->id);
        Item pilsner = beerItem(QStringLiteral("Pilsner Urquell Velký"));
        pilsner.category = ItemCategory::Wine;
        QVERIFY(TestHelpers::storeBeerCheck(check, pilsner, 2));

        SessionModel model;
        QCOMPARE(model.data(model.index(0), SessionModel::MoreEntriesRole).toInt(), 0); // the primary entry only
        QCOMPARE(model.data(model.index(0), SessionModel::BeerCategoryRole).toInt(), int(ItemCategory::Wine));

        Entry more;
        TestHelpers::setItem(more, beerItem(QStringLiteral("Kozel")));
        QVERIFY(TestHelpers::insertCheckEntry(check.id, more) > 0);
        TestHelpers::setItem(more, beerItem(QStringLiteral("Budvar")));
        QVERIFY(TestHelpers::insertCheckEntry(check.id, more) > 0);
        model.reload();
        QCOMPARE(model.data(model.index(0), SessionModel::MoreEntriesRole).toInt(), 2);
        QCOMPARE(model.data(model.index(0), SessionModel::CountRole).toInt(), 2); // the counter of the primary entry
        QCOMPARE(model.data(model.index(0), SessionModel::BeerNameRole).toString(), QStringLiteral("Pilsner Urquell Velký"));
    }

    void summaryOfABeerCheckWithoutABeer()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        addClosedSession(db, QStringLiteral("No beer"), QDate(2026, 5, 1), CheckType::Beer);

        SessionModel model;
        const QModelIndex index = model.index(0);
        QCOMPARE(model.data(index, SessionModel::BeerNameRole).toString(), QString());
        QVERIFY(model.data(index, SessionModel::BeerVolumeMlRole).isNull());
        QCOMPARE(model.data(index, SessionModel::CountRole).toInt(), 0);
    }

    void aDeletedBeerStaysInTheSummary()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 itemId = TestHelpers::addItem(beerItem(QStringLiteral("Kozel")));
        const qint64 id = addClosedSession(db, QStringLiteral("Beers"), QDate(2026, 5, 1), CheckType::Beer);
        Check check = *TestHelpers::guestCheckOf(id, TestHelpers::firstGuest()->id);
        QVERIFY(TestHelpers::storeBeerCheck(check, *TestHelpers::item(itemId), 3));
        QVERIFY(TestHelpers::removeItem(itemId));

        SessionModel model;
        QCOMPARE(model.data(model.index(0), SessionModel::BeerNameRole).toString(), QStringLiteral("Kozel"));
        QCOMPARE(model.data(model.index(0), SessionModel::CountRole).toInt(), 3);
    }

    void summaryOfAStandardCheck()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 withEntries = addClosedSession(db, QStringLiteral("Entries"), QDate(2026, 5, 2), CheckType::Standard);
        const qint64 empty = addClosedSession(db, QStringLiteral("Empty"), QDate(2026, 5, 1), CheckType::Standard);
        const qint64 checkId = TestHelpers::guestCheckOf(withEntries, TestHelpers::firstGuest()->id)->id;
        QVERIFY(TestHelpers::insertCheckEntry(checkId, entry(QStringLiteral("Kozel"), 4)) > 0);
        QVERIFY(TestHelpers::insertCheckEntry(checkId, entry(QStringLiteral("Budvar"), 0)) > 0);
        QVERIFY(TestHelpers::insertCheckEntry(checkId, entry(QStringLiteral("Gambrinus"), 1)) > 0);

        SessionModel model;
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.data(model.index(model.indexOfId(withEntries)), SessionModel::BeerCheckRole).toBool(), false);
        // The number of entries (rows), not the sum of their counters
        QCOMPARE(model.data(model.index(model.indexOfId(withEntries)), SessionModel::CountRole).toInt(), 3);
        QCOMPARE(model.data(model.index(model.indexOfId(empty)), SessionModel::CountRole).toInt(), 0);
        QCOMPARE(model.data(model.index(model.indexOfId(withEntries)), SessionModel::MoreEntriesRole).toInt(), 0);

        const QVariantList entries = model.entries(withEntries);
        // The entry with the counter 0 is not in the summary
        QCOMPARE(entries.size(), 2);
        QCOMPARE(entries.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Kozel"));
        QCOMPARE(entries.at(0).toMap().value(QStringLiteral("count")).toInt(), 4);
        QCOMPARE(entries.at(1).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Gambrinus"));
        QCOMPARE(entries.at(1).toMap().value(QStringLiteral("count")).toInt(), 1);
        QVERIFY(model.entries(empty).isEmpty());
        QVERIFY(model.entries(12345).isEmpty());
    }

    void theSummaryTotalAddsPriceTimesCountOfTheCountedEntries()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = addClosedSession(db, QStringLiteral("Priced"), QDate(2026, 5, 2), CheckType::Standard);
        const qint64 checkId = TestHelpers::guestCheckOf(id, TestHelpers::firstGuest()->id)->id;
        Entry kozel = entry(QStringLiteral("Kozel"), 3);
        kozel.item.price = 45;
        Entry budvar = entry(QStringLiteral("Budvar"), 0); // not counted
        budvar.item.price = 50;
        const Entry free = entry(QStringLiteral("Free"), 2); // no price
        QVERIFY(TestHelpers::insertCheckEntry(checkId, kozel) > 0);
        QVERIFY(TestHelpers::insertCheckEntry(checkId, budvar) > 0);
        QVERIFY(TestHelpers::insertCheckEntry(checkId, free) > 0);

        SessionModel model;
        QCOMPARE(model.total(id), 135.0);
        QCOMPARE(model.total(12345), 0.0);
    }

    void validate_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("date");
        QTest::addColumn<int>("expected");

        QTest::newRow("valid") << "Friday" << "2026-11-15" << 0;
        QTest::newRow("surrounding spaces") << "  Friday " << " 2026-11-15 " << 0;
        QTest::newRow("empty name") << "" << "2026-11-15" << int(SessionModel::NameInvalid);
        QTest::newRow("blank name") << "   " << "2026-11-15" << int(SessionModel::NameInvalid);
        QTest::newRow("empty date") << "Friday" << "" << int(SessionModel::DateInvalid);
        QTest::newRow("date text") << "Friday" << "yesterday" << int(SessionModel::DateInvalid);
        QTest::newRow("no such day") << "Friday" << "2026-02-30" << int(SessionModel::DateInvalid);
        QTest::newRow("both wrong") << "" << "x"
                                    << int(SessionModel::NameInvalid | SessionModel::DateInvalid);
    }

    void validate()
    {
        QFETCH(QString, name);
        QFETCH(QString, date);
        QFETCH(int, expected);

        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        SessionModel model;
        QCOMPARE(model.validate(name, date), expected);
    }

    void editIsStored()
    {
        qint64 id = -1;
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            id = addClosedSession(db, QStringLiteral("Old"), QDate(2026, 5, 1), CheckType::Standard);
            SessionModel model;
            QVERIFY(model.updateSession(id, QStringLiteral("  New name "), QStringLiteral("2026-06-02"),
                                        QStringLiteral(" U Fleků, Praha ")));
            QCOMPARE(model.data(model.index(0), SessionModel::NameRole).toString(), QStringLiteral("New name"));
            QCOMPARE(model.data(model.index(0), SessionModel::DateRole).toDate(), QDate(2026, 6, 2));
            QCOMPARE(model.data(model.index(0), SessionModel::LocationRole).toString(), QStringLiteral("U Fleků, Praha"));
        }
        // After a restart
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        SessionModel model;
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.data(model.index(0), SessionModel::NameRole).toString(), QStringLiteral("New name"));
        QCOMPARE(model.data(model.index(0), SessionModel::DateRole).toDate(), QDate(2026, 6, 2));
        QCOMPARE(model.data(model.index(0), SessionModel::LocationRole).toString(), QStringLiteral("U Fleků, Praha"));
        QCOMPARE(TestHelpers::session(id)->state, SessionState::Closed); // the state and the check are not touched
        QVERIFY(TestHelpers::guestCheckOf(id, TestHelpers::firstGuest()->id).has_value());
    }

    void anEmptyAddressIsAllowed()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = addClosedSession(db, QStringLiteral("S"), QDate(2026, 5, 1), CheckType::Standard);
        SessionModel model;
        QVERIFY(model.updateSession(id, QStringLiteral("S"), QStringLiteral("2026-05-01"), QStringLiteral("Pub")));
        QVERIFY(model.updateSession(id, QStringLiteral("S"), QStringLiteral("2026-05-01"), QStringLiteral("  ")));
        QCOMPARE(model.data(model.index(0), SessionModel::LocationRole).toString(), QString());
        QCOMPARE(TestHelpers::session(id)->address, QString());
    }

    void editingTheDateReorders()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 a = addClosedSession(db, QStringLiteral("A"), QDate(2026, 1, 1), CheckType::Standard);
        addClosedSession(db, QStringLiteral("B"), QDate(2026, 2, 1), CheckType::Standard);
        SessionModel model;
        QCOMPARE(names(model), (QStringList{QStringLiteral("B"), QStringLiteral("A")}));

        QVERIFY(model.updateSession(a, QStringLiteral("A"), QStringLiteral("2026-03-01"), QString()));
        QCOMPARE(names(model), (QStringList{QStringLiteral("A"), QStringLiteral("B")}));
        QCOMPARE(model.indexOfId(a), 0);
    }

    void invalidEditsAreRejected()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = addClosedSession(db, QStringLiteral("S"), QDate(2026, 5, 1), CheckType::Standard);
        const qint64 currentId = TestHelpers::currentSession()->id;
        SessionModel model;

        QVERIFY(!model.updateSession(id, QStringLiteral(" "), QStringLiteral("2026-05-01"), QString()));
        QVERIFY(!model.updateSession(id, QStringLiteral("S"), QStringLiteral("2026-13-01"), QString()));
        QVERIFY(!model.updateSession(12345, QStringLiteral("S"), QStringLiteral("2026-05-01"), QString()));
        // The session that is not closed cannot be edited here
        QVERIFY(!model.updateSession(currentId, QStringLiteral("S"), QStringLiteral("2026-05-01"), QString()));
        QVERIFY(!TestHelpers::currentSession()->date.isValid());
        QCOMPARE(TestHelpers::session(id)->name, QStringLiteral("S"));
        QCOMPARE(TestHelpers::session(id)->date, QDate(2026, 5, 1));
    }

    void deleteRemovesTheDataWithTheSession()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 keep = addClosedSession(db, QStringLiteral("Keep"), QDate(2026, 5, 2), CheckType::Standard);
        const qint64 gone = addClosedSession(db, QStringLiteral("Gone"), QDate(2026, 5, 1), CheckType::Standard);
        const qint64 keepCheck = TestHelpers::guestCheckOf(keep, TestHelpers::firstGuest()->id)->id;
        const qint64 goneCheck = TestHelpers::guestCheckOf(gone, TestHelpers::firstGuest()->id)->id;
        QVERIFY(TestHelpers::insertCheckEntry(keepCheck, entry(QStringLiteral("Kozel"), 1)) > 0);
        QVERIFY(TestHelpers::insertCheckEntry(goneCheck, entry(QStringLiteral("Budvar"), 2)) > 0);
        QVERIFY(TestHelpers::insertCheckEntry(goneCheck, entry(QStringLiteral("Gambrinus"), 3)) > 0);

        SessionModel model;
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
        QSignalSpy countChanged(&model, &SessionModel::countChanged);
        QVERIFY(model.removeSession(gone));
        QCOMPARE(removed.size(), 1);
        QCOMPARE(countChanged.size(), 1);
        QCOMPARE(names(model), QStringList{QStringLiteral("Keep")});

        QVERIFY(!TestHelpers::session(gone).has_value());
        QVERIFY(!TestHelpers::guestCheck(goneCheck).has_value());
        QVERIFY(TestHelpers::checkEntries(goneCheck).isEmpty());
        QCOMPARE(TestHelpers::checkEntryCount(goneCheck), 0);
        // The other session, the guest and the current session are untouched
        QCOMPARE(TestHelpers::checkEntryCount(keepCheck), 1);
        QVERIFY(TestHelpers::firstGuest().has_value());
        QVERIFY(TestHelpers::currentSession().has_value());

        QVERIFY(!model.removeSession(gone)); // already gone
        QVERIFY(!model.removeSession(TestHelpers::currentSession()->id)); // not a closed session
        QVERIFY(TestHelpers::currentSession().has_value());
    }

    void deleteIsStored()
    {
        {
            Database db(m_path);
            QVERIFY(db.open());
            TestHelpers::RepositoriesScope repos(db);
            const qint64 id = addClosedSession(db, QStringLiteral("Gone"), QDate(2026, 5, 1), CheckType::Standard);
            SessionModel model;
            QVERIFY(model.removeSession(id));
        }
        Database db(m_path);
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        SessionModel model;
        QCOMPARE(model.rowCount(), 0);
    }

    // Milestone 22: the selection of the selection mode (SPEC.MD 3.11.3)
    void nothingIsSelectedAtStart()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        addClosedSession(db, QStringLiteral("A"), QDate(2026, 5, 1), CheckType::Standard);
        SessionModel model;
        QCOMPARE(model.selectedCount(), 0);
        QVERIFY(!model.allSelected());
        QVERIFY(!model.data(model.index(0), SessionModel::SelectedRole).toBool());
        QCOMPARE(model.roleNames().value(SessionModel::SelectedRole), QByteArray("selected"));
        QCOMPARE(model.get(0).value(QStringLiteral("selected")).toBool(), false);
    }

    void toggleSelectsAndDeselectsARow()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        addClosedSession(db, QStringLiteral("A"), QDate(2026, 5, 2), CheckType::Standard);
        addClosedSession(db, QStringLiteral("B"), QDate(2026, 5, 1), CheckType::Beer);
        SessionModel model;
        QSignalSpy selection(&model, &SessionModel::selectionChanged);
        QSignalSpy data(&model, &QAbstractItemModel::dataChanged);

        model.toggle(1); // the long press: the pressed row is selected
        QCOMPARE(model.selectedCount(), 1);
        QVERIFY(!model.data(model.index(0), SessionModel::SelectedRole).toBool());
        QVERIFY(model.data(model.index(1), SessionModel::SelectedRole).toBool());
        QVERIFY(!model.allSelected());
        QCOMPARE(selection.size(), 1);
        QCOMPARE(data.size(), 1);
        QCOMPARE(data.at(0).at(0).toModelIndex().row(), 1);

        model.toggle(0);
        QCOMPARE(model.selectedCount(), 2);
        QVERIFY(model.allSelected());

        model.toggle(1);
        QCOMPARE(model.selectedCount(), 1);
        QVERIFY(!model.allSelected());

        // Rows out of range are ignored
        model.toggle(-1);
        model.toggle(2);
        QCOMPARE(model.selectedCount(), 1);
        QCOMPARE(selection.size(), 3);
    }

    void selectAllSelectsAndThenDeselectsAll()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        for (int i = 0; i < 4; ++i)
            addClosedSession(db, QStringLiteral("S%1").arg(i), QDate(2026, 5, 1 + i), CheckType::Standard);
        SessionModel model;

        model.toggle(2);
        model.selectAll(); // some are selected: select all
        QCOMPARE(model.selectedCount(), 4);
        QVERIFY(model.allSelected());
        for (int row = 0; row < 4; ++row)
            QVERIFY(model.data(model.index(row), SessionModel::SelectedRole).toBool());

        model.selectAll(); // all are selected: deselect all
        QCOMPARE(model.selectedCount(), 0);
        QVERIFY(!model.allSelected());

        model.selectAll(); // none are selected: select all
        QCOMPARE(model.selectedCount(), 4);

        QSignalSpy selection(&model, &SessionModel::selectionChanged);
        model.clearSelection();
        QCOMPARE(model.selectedCount(), 0);
        QCOMPARE(selection.size(), 1);
        model.clearSelection(); // nothing changes: no signal
        QCOMPARE(selection.size(), 1);
    }

    void selectAllOfAnEmptyListSelectsNothing()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        SessionModel model;
        model.selectAll();
        QCOMPARE(model.selectedCount(), 0);
        QVERIFY(!model.allSelected());
        QVERIFY(!model.removeSelected());
        QVERIFY(!model.removeAll());
    }

    void theSelectionSurvivesReSorting()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 older = addClosedSession(db, QStringLiteral("Older"), QDate(2026, 5, 1), CheckType::Standard);
        addClosedSession(db, QStringLiteral("Newer"), QDate(2026, 5, 2), CheckType::Standard);
        SessionModel model;
        model.toggle(model.indexOfId(older));
        QVERIFY(model.updateSession(older, QStringLiteral("Older"), QStringLiteral("2026-06-01"), QString()));
        QCOMPARE(model.indexOfId(older), 0);
        QVERIFY(model.data(model.index(0), SessionModel::SelectedRole).toBool());
        QCOMPARE(model.selectedCount(), 1);
    }

    void removeSelectedDeletesTheSelectedSessionsWithTheirData()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 keep = addClosedSession(db, QStringLiteral("Keep"), QDate(2026, 5, 4), CheckType::Standard);
        const qint64 goneA = addClosedSession(db, QStringLiteral("GoneA"), QDate(2026, 5, 3), CheckType::Standard);
        const qint64 goneB = addClosedSession(db, QStringLiteral("GoneB"), QDate(2026, 5, 2), CheckType::Beer);
        const qint64 keepToo = addClosedSession(db, QStringLiteral("KeepToo"), QDate(2026, 5, 1), CheckType::Standard);
        const qint64 goneACheck = TestHelpers::guestCheckOf(goneA, TestHelpers::firstGuest()->id)->id;
        QVERIFY(TestHelpers::insertCheckEntry(goneACheck, entry(QStringLiteral("Budvar"), 2)) > 0);
        const qint64 keepCheck = TestHelpers::guestCheckOf(keep, TestHelpers::firstGuest()->id)->id;
        QVERIFY(TestHelpers::insertCheckEntry(keepCheck, entry(QStringLiteral("Kozel"), 1)) > 0);

        SessionModel model;
        model.toggle(model.indexOfId(goneA));
        model.toggle(model.indexOfId(goneB));
        QSignalSpy count(&model, &SessionModel::countChanged);
        QVERIFY(model.removeSelected());
        QCOMPARE(names(model), (QStringList{QStringLiteral("Keep"), QStringLiteral("KeepToo")}));
        QVERIFY(count.size() >= 1);
        QCOMPARE(model.selectedCount(), 0); // the selection is cleared by the deletion
        QVERIFY(!model.data(model.index(0), SessionModel::SelectedRole).toBool());

        // Cascade: the sessions, their checks and entries are gone, the others and the current session are not
        QVERIFY(!TestHelpers::session(goneA).has_value());
        QVERIFY(!TestHelpers::session(goneB).has_value());
        QVERIFY(!TestHelpers::guestCheck(goneACheck).has_value());
        QVERIFY(TestHelpers::checkEntries(goneACheck).isEmpty());
        QVERIFY(TestHelpers::session(keep).has_value());
        QVERIFY(TestHelpers::session(keepToo).has_value());
        QCOMPARE(TestHelpers::checkEntryCount(keepCheck), 1);
        QVERIFY(TestHelpers::currentSession().has_value());

        // Nothing is selected any more: nothing happens
        QVERIFY(!model.removeSelected());
        QCOMPARE(model.rowCount(), 2);

        // The deletion is stored
        SessionModel reopened;
        QCOMPARE(names(reopened), (QStringList{QStringLiteral("Keep"), QStringLiteral("KeepToo")}));
    }

    void removeAllDeletesEveryClosedSession()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 first = addClosedSession(db, QStringLiteral("A"), QDate(2026, 5, 2), CheckType::Standard);
        addClosedSession(db, QStringLiteral("B"), QDate(2026, 5, 1), CheckType::Beer);
        const qint64 check = TestHelpers::guestCheckOf(first, TestHelpers::firstGuest()->id)->id;
        QVERIFY(TestHelpers::insertCheckEntry(check, entry(QStringLiteral("Kozel"), 1)) > 0);
        const qint64 current = TestHelpers::currentSession()->id;

        SessionModel model;
        QSignalSpy count(&model, &SessionModel::countChanged);
        QVERIFY(model.removeAll());
        QCOMPARE(model.rowCount(), 0);
        QCOMPARE(model.selectedCount(), 0);
        QVERIFY(count.size() >= 1);
        QVERIFY(TestHelpers::closedSessions().isEmpty());
        QVERIFY(TestHelpers::checkEntries(check).isEmpty());
        // The current session and the guest are untouched
        QCOMPARE(TestHelpers::currentSession()->id, current);
        QVERIFY(TestHelpers::firstGuest().has_value());

        SessionModel reopened;
        QCOMPARE(reopened.rowCount(), 0);
    }

    void aDeletedSessionLeavesTheSelection()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 a = addClosedSession(db, QStringLiteral("A"), QDate(2026, 5, 2), CheckType::Standard);
        addClosedSession(db, QStringLiteral("B"), QDate(2026, 5, 1), CheckType::Standard);
        SessionModel model;
        model.selectAll();
        QVERIFY(model.removeSession(a));
        QCOMPARE(model.selectedCount(), 1);
        QVERIFY(model.allSelected());
    }

    void reloadKeepsOnlyListedSessionsSelected()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = addClosedSession(db, QStringLiteral("A"), QDate(2026, 5, 1), CheckType::Standard);
        SessionModel model;
        model.toggle(0);
        model.reload();
        QCOMPARE(model.selectedCount(), 1);
        QVERIFY(TestHelpers::removeSession(id));
        model.reload();
        QCOMPARE(model.selectedCount(), 0);
        QVERIFY(!model.allSelected());
    }

    void selectingAndDeletingAmongTwoHundredSessions()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const int sessions = 200;
        for (int i = 0; i < sessions; ++i) {
            const CheckType type = i % 2 == 0 ? CheckType::Beer : CheckType::Standard;
            QVERIFY(addClosedSession(db, QStringLiteral("Session %1").arg(i), QDate(2026, 1, 1).addDays(i), type) > 0);
        }
        SessionModel model;

        QElapsedTimer timer;
        timer.start();
        model.selectAll();
        QCOMPARE(model.selectedCount(), sessions);
        QVERIFY(model.allSelected());
        model.selectAll();
        QCOMPARE(model.selectedCount(), 0);
        for (int row = 0; row < sessions; row += 2)
            model.toggle(row);
        QCOMPARE(model.selectedCount(), sessions / 2);
        QVERIFY(model.removeSelected());
        QCOMPARE(model.rowCount(), sessions / 2);
        QVERIFY(model.removeAll());
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(TestHelpers::closedSessions().isEmpty());
        qInfo() << "200 sessions: selecting and deleting took" << timer.elapsed() << "ms";
        QVERIFY2(timer.elapsed() < 5000, "selecting and deleting 200 sessions is too slow");
    }

    void closingTheCurrentSessionAddsItToTheList()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        CheckModel check;
        SessionController controller(&check);
        SessionModel model;
        QCOMPARE(model.rowCount(), 0);

        QVERIFY(controller.startStandardCheck());
        QVERIFY(check.addMenuItem(TestHelpers::addItem(beerItem(QStringLiteral("Kozel")))));
        QVERIFY(check.addMenuItem(TestHelpers::items().first().id));
        QCOMPARE(model.rowCount(), 0); // started, not closed

        const QString title = controller.name();
        QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
        QVERIFY(controller.newSession());
        QCOMPARE(reset.size(), 1);
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.data(model.index(0), SessionModel::NameRole).toString(), title);
        QCOMPARE(model.data(model.index(0), SessionModel::CountRole).toInt(), 2);

        // An empty session is deleted, not closed: the list does not change
        QVERIFY(controller.startStandardCheck());
        reset.clear();
        QVERIFY(controller.newSession());
        QCOMPARE(reset.size(), 0);
        QCOMPARE(model.rowCount(), 1);

        // A second cycle with an entry: the new session is first
        QVERIFY(controller.startStandardCheck());
        QVERIFY(check.addMenuItem(TestHelpers::items().first().id));
        QVERIFY(controller.newSession());
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.data(model.index(0), SessionModel::CountRole).toInt(), 1);
        QCOMPARE(model.data(model.index(1), SessionModel::CountRole).toInt(), 2);
    }

    void getReturnsTheRoles()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const qint64 id = addClosedSession(db, QStringLiteral("S"), QDate(2026, 5, 1), CheckType::Standard);
        SessionModel model;
        const QVariantMap map = model.get(0);
        QCOMPARE(map.value(QStringLiteral("sessionId")).toLongLong(), id);
        QCOMPARE(map.value(QStringLiteral("name")).toString(), QStringLiteral("S"));
        QCOMPARE(map.value(QStringLiteral("sessionDate")).toDate(), QDate(2026, 5, 1));
        QVERIFY(model.get(5).isEmpty());
        QVERIFY(model.get(-1).isEmpty());
        QCOMPARE(model.indexOfId(id), 0);
        QCOMPARE(model.indexOfId(999), -1);
    }

    // Milestone 19: the list with 200 closed sessions (half of them beer checks) loads and reloads quickly
    void twoHundredClosedSessionsLoadQuickly()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        const int sessions = 200;
        for (int i = 0; i < sessions; ++i) {
            const QDate date = QDate(2026, 1, 1).addDays(i);
            const CheckType type = i % 2 == 0 ? CheckType::Beer : CheckType::Standard;
            QVERIFY(addClosedSession(db, QStringLiteral("Session %1").arg(i), date, type) > 0);
        }

        QElapsedTimer timer;
        timer.start();
        SessionModel model;
        const qint64 loadMs = timer.elapsed();
        QCOMPARE(model.rowCount(), sessions);
        QCOMPARE(model.data(model.index(0), SessionModel::NameRole).toString(), QStringLiteral("Session 199"));
        QCOMPARE(model.data(model.index(sessions - 1), SessionModel::NameRole).toString(), QStringLiteral("Session 0"));

        timer.restart();
        model.reload();
        for (int row = 0; row < model.rowCount(); ++row) {
            const QModelIndex index = model.index(row);
            model.data(index, SessionModel::DateRole);
            model.data(index, SessionModel::CountRole);
            model.data(index, SessionModel::BeerNameRole);
        }
        const qint64 reloadMs = timer.elapsed();
        qInfo() << "200 sessions: first load" << loadMs << "ms, reload and reading every row" << reloadMs << "ms";
        // Generous: a slow CI machine must not fail this; a quadratic loader would take many seconds
        QVERIFY2(loadMs < 2000, "loading 200 sessions is too slow");
        QVERIFY2(reloadMs < 2000, "reloading 200 sessions is too slow");
    }

    void theListFollowsTheSessionRepository()
    {
        Database db(Database::memoryPath());
        QVERIFY(db.open());
        TestHelpers::RepositoriesScope repos(db);
        SessionModel model;
        SessionRepository &sessions = repos.repositories().sessions();
        QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
        QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);

        // A session that is not closed is not listed; closing it lists it at once
        Session current = *TestHelpers::currentSession();
        QVERIFY(current.start(CheckType::Standard, evening));
        QVERIFY(sessions.update(current));
        QCOMPARE(reset.count(), 0);
        QCOMPARE(model.rowCount(), 0);
        QVERIFY(current.close(evening));
        QVERIFY(sessions.update(current));
        QCOMPARE(reset.count(), 1);
        QCOMPARE(names(model), QStringList{current.name});

        // A change of the listed session shows
        current.name = QStringLiteral("Renamed");
        QVERIFY(sessions.update(current));
        QCOMPARE(names(model), QStringList{QStringLiteral("Renamed")});

        // So does a removal, without a reset
        QVERIFY(sessions.remove(current.id));
        QCOMPARE(removed.count(), 1);
        QCOMPARE(model.rowCount(), 0);
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
};

QTEST_GUILESS_MAIN(TstSessionModel)
#include "tst_sessionmodel.moc"

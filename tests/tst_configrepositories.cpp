// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "database.h"
#include "repositories.h"

#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// The repositories of the configuration (milestone 35q2, Q51, Q52, Q56 and Q57) on a temporary database file: the menu, the
// categories, the options, the guests and the locations, and the transactions of Repositories over the real database.

namespace {

void expectWarning()
{
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("^Database: .*")));
}

Item beer(const QString &name)
{
    Item item = Item::forNewItem(ItemCategory::Beer);
    item.name = name;
    return item;
}

Guest guest(const QString &name)
{
    Guest g;
    g.name = name;
    return g;
}

Location location(const QString &name)
{
    Location l;
    l.name = name;
    return l;
}

} // namespace

class TstConfigRepositories : public QObject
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
    }
    void cleanup()
    {
        m_repos.reset();
        m_db.reset();
        QFile::remove(m_path);
    }

    // ---- ItemRepository ----

    void itemsAddGetUpdateRemove()
    {
        ItemRepository &items = m_repos->items();
        const qint64 id = items.add(beer(QStringLiteral("Kozel")));
        QVERIFY(id > 0);
        QCOMPARE(items.get(id)->id, id);
        QCOMPARE(m_db->menuItem(id)->name, QStringLiteral("Kozel"));

        Item copy = *items.get(id);
        copy.name = QStringLiteral("Kozel 11");
        copy.price = 45;
        QVERIFY(items.update(copy));
        QCOMPARE(items.get(id)->name, QStringLiteral("Kozel 11"));
        QCOMPARE(m_db->menuItem(id)->name, QStringLiteral("Kozel 11"));
        QCOMPARE(m_db->menuItem(id)->price, std::optional<double>(45));

        QVERIFY(items.remove(id));
        QVERIFY(!items.get(id));
        QVERIFY(!m_db->menuItem(id));
    }

    void itemsAreLoadedFromAnExistingDatabaseInIdOrder()
    {
        const qint64 first = m_db->insertMenuItem(beer(QStringLiteral("B")));
        const qint64 second = m_db->insertMenuItem(beer(QStringLiteral("A")));
        QVERIFY(first > 0 && second > first);

        Database reopened(m_path);
        QVERIFY(reopened.open());
        QCOMPARE(reopened.schemaVersion(), 9);
        Repositories repos;
        repos.load(reopened);
        QList<qint64> ids;
        for (const auto &item : repos.items())
            ids << item->id;
        QCOMPARE(ids, (QList<qint64>{first, second}));
        QCOMPARE(repos.items().get(second)->name, QStringLiteral("A"));
    }

    void itemNotifications()
    {
        ItemRepository &items = m_repos->items();
        QSignalSpy added(items.notifier(), &RepositoryNotifier::added);
        QSignalSpy changed(items.notifier(), &RepositoryNotifier::changed);
        QSignalSpy removed(items.notifier(), &RepositoryNotifier::removed);
        const qint64 id = items.add(beer(QStringLiteral("N")));
        Item copy = *items.get(id);
        copy.name = QStringLiteral("M");
        QVERIFY(items.update(copy));
        QVERIFY(items.remove(id));
        QCOMPARE(added.count(), 1);
        QCOMPARE(added.at(0).at(0).toLongLong(), id);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(removed.count(), 1);
    }

    void aFailingItemWriteLeavesTheContentUnchanged()
    {
        ItemRepository &items = m_repos->items();
        const qint64 id = items.add(beer(QStringLiteral("Keep")));
        QSignalSpy changed(items.notifier(), &RepositoryNotifier::changed);
        QSignalSpy removed(items.notifier(), &RepositoryNotifier::removed);

        // The row disappears behind the back of the repository: the writes find nothing to write to
        QVERIFY(m_db->removeMenuItem(id));
        Item copy = *items.get(id);
        copy.name = QStringLiteral("Changed");
        expectWarning();
        QVERIFY(!items.update(copy));
        expectWarning();
        QVERIFY(!items.remove(id));
        QCOMPARE(items.get(id)->name, QStringLiteral("Keep"));
        QCOMPARE(items.count(), 1);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(removed.count(), 0);
    }

    void aRepositoryWithoutADatabaseCannotWrite()
    {
        ItemRepository items;
        QCOMPARE(items.add(beer(QStringLiteral("X"))), qint64(-1));
        QVERIFY(items.isEmpty());
    }

    // ---- CategoryRepository ----

    void categoriesAreFilledInCodeAndReadOnly()
    {
        CategoryRepository &categories = m_repos->categories();
        QCOMPARE(categories.count(), 4);
        QList<qint64> ids;
        for (const auto &category : categories)
            ids << category->id;
        QCOMPARE(ids, (QList<qint64>{ItemCategory::Beer, ItemCategory::Drink, ItemCategory::Food, ItemCategory::Wine}));
        QCOMPARE(categories.of(ItemCategory::Beer)->rank, 0);
        QCOMPARE(categories.of(ItemCategory::Drink)->rank, 1);
        QCOMPARE(categories.of(ItemCategory::Wine)->rank, 2);
        QCOMPARE(categories.of(ItemCategory::Food)->rank, 3);

        QSignalSpy changed(categories.notifier(), &RepositoryNotifier::changed);
        Category copy = *categories.of(ItemCategory::Beer);
        copy.rank = 9;
        QVERIFY(!categories.update(copy));
        QVERIFY(!categories.remove(ItemCategory::Beer));
        QCOMPARE(categories.add(Category::of(ItemCategory::Beer)), qint64(-1));
        QCOMPARE(categories.of(ItemCategory::Beer)->rank, 0);
        QCOMPARE(categories.count(), 4);
        QCOMPARE(changed.count(), 0);
    }

    // ---- OptionsRepository ----

    void optionsAreTheDefaultsOnAFreshDatabase()
    {
        OptionsRepository &options = m_repos->options();
        QCOMPARE(options.count(), 1);
        const Options current = options.current();
        QCOMPARE(current.id, Options::constantId);
        QCOMPARE(current.theme, QStringLiteral("system"));
        QCOMPARE(current.language, QStringLiteral("system"));
        QCOMPARE(current.alcoholMetering, QStringLiteral("continuous"));
        QVERIFY(current.notifications);
        QCOMPARE(current.lastLocationId, qint64(-1));
        QCOMPARE(current.lastBeerItemId, qint64(-1));
        QVERIFY(!current.menuSeeded);
        QVERIFY(!current.wineSeeded);
    }

    void optionsWriteTheSettingRowsAsDatabaseDoes()
    {
        OptionsRepository &options = m_repos->options();
        Options copy = options.current();
        copy.theme = QStringLiteral("dark");
        copy.language = QStringLiteral("cs");
        copy.alcoholMetering = QStringLiteral("immediate");
        copy.notifications = false;
        copy.lastLocationId = 3;
        copy.lastBeerItemId = 7;
        copy.menuSeeded = true;
        copy.wineSeeded = true;
        QSignalSpy changed(options.notifier(), &RepositoryNotifier::changed);
        QVERIFY(options.update(copy));
        QCOMPARE(changed.count(), 1);

        QCOMPARE(m_db->setting(QStringLiteral("theme")), std::optional<QString>(QStringLiteral("dark")));
        QCOMPARE(m_db->setting(QStringLiteral("language")), std::optional<QString>(QStringLiteral("cs")));
        QCOMPARE(m_db->setting(QStringLiteral("alcoholMetering")), std::optional<QString>(QStringLiteral("immediate")));
        QCOMPARE(m_db->setting(QStringLiteral("notifications")), std::optional<QString>(QStringLiteral("off")));
        QCOMPARE(m_db->setting(QStringLiteral("last_location")), std::optional<QString>(QStringLiteral("3")));
        QCOMPARE(m_db->setting(QStringLiteral("last_beer")), std::optional<QString>(QStringLiteral("7")));
        QVERIFY(m_db->setting(QStringLiteral("menu_seeded")));
        QVERIFY(m_db->setting(QStringLiteral("wine_seeded")));

        // A flag that is not set and an id that is not set have no row
        copy.menuSeeded = false;
        copy.lastLocationId = -1;
        QVERIFY(options.update(copy));
        QVERIFY(!m_db->setting(QStringLiteral("menu_seeded")));
        QVERIFY(!m_db->setting(QStringLiteral("last_location")));
        QVERIFY(m_db->setting(QStringLiteral("wine_seeded")));
    }

    void optionsReadTheSettingRowsOfAnExistingDatabase()
    {
        QVERIFY(m_db->setSetting(QStringLiteral("theme"), QStringLiteral("light")));
        QVERIFY(m_db->setSetting(QStringLiteral("notifications"), QStringLiteral("off")));
        QVERIFY(m_db->setSetting(QStringLiteral("last_location"), QStringLiteral("5")));
        QVERIFY(m_db->setSetting(QStringLiteral("last_beer"), QStringLiteral("9")));
        QVERIFY(m_db->setSetting(QStringLiteral("menu_seeded"), QStringLiteral("1")));

        Database reopened(m_path);
        QVERIFY(reopened.open());
        Repositories repos;
        repos.load(reopened);
        const Options options = repos.options().current();
        QCOMPARE(options.theme, QStringLiteral("light"));
        QCOMPARE(options.language, QStringLiteral("system"));
        QVERIFY(!options.notifications);
        QCOMPARE(options.lastLocationId, qint64(5));
        QCOMPARE(options.lastBeerItemId, qint64(9));
        QVERIFY(options.menuSeeded);
        QVERIFY(!options.wineSeeded);
    }

    void optionsCannotBeAddedAgainOrRemoved()
    {
        OptionsRepository &options = m_repos->options();
        QCOMPARE(options.add(Options()), qint64(-1));
        QVERIFY(!options.remove(Options::constantId));
        QCOMPARE(options.count(), 1);
    }

    // ---- GuestRepository ----

    void guestsAddGetUpdateRemove()
    {
        GuestRepository &guests = m_repos->guests();
        QCOMPARE(guests.count(), 1); // the implicit guest of open()
        const qint64 id = guests.add(guest(QStringLiteral("Petr")));
        QVERIFY(id > 0);
        QCOMPARE(guests.count(), 2);
        QCOMPARE(m_db->guest(id)->name, QStringLiteral("Petr"));

        Guest copy = *guests.get(id);
        copy.name = QStringLiteral("Pavel");
        copy.weightKg = 90;
        copy.avgEditedAt = 12345;
        QVERIFY(guests.update(copy));
        QCOMPARE(guests.get(id)->name, QStringLiteral("Pavel"));
        QCOMPARE(m_db->guest(id)->weightKg, 90.0);
        QCOMPARE(m_db->guest(id)->avgEditedAt, std::optional<qint64>(12345));

        QVERIFY(guests.remove(id));
        QVERIFY(!guests.get(id));
        QVERIFY(!m_db->guest(id));
    }

    void guestsAreLoadedFromAnExistingDatabase()
    {
        const qint64 id = m_db->insertGuest(guest(QStringLiteral("Jana")));
        Database reopened(m_path);
        QVERIFY(reopened.open());
        Repositories repos;
        repos.load(reopened);
        QCOMPARE(repos.guests().count(), 2);
        QCOMPARE(repos.guests().get(id)->name, QStringLiteral("Jana"));
        QCOMPARE((*repos.guests().begin())->id, reopened.firstGuest()->id);
    }

    void aGuestOfASessionCannotBeRemoved()
    {
        GuestRepository &guests = m_repos->guests();
        const qint64 id = m_db->currentSession()->guestId;
        QSignalSpy removed(guests.notifier(), &RepositoryNotifier::removed);
        expectWarning();
        QVERIFY(!guests.remove(id));
        QVERIFY(guests.get(id));
        QVERIFY(m_db->guest(id));
        QCOMPARE(removed.count(), 0);
    }

    // ---- LocationRepository ----

    void locationsAddGetUpdateRemove()
    {
        LocationRepository &locations = m_repos->locations();
        QVERIFY(locations.isEmpty());
        QSignalSpy added(locations.notifier(), &RepositoryNotifier::added);
        const qint64 id = locations.add(location(QStringLiteral("Hospoda")));
        QVERIFY(id > 0);
        QCOMPARE(added.count(), 1);
        QCOMPARE(locations.get(id)->name, QStringLiteral("Hospoda"));
        QCOMPARE(m_db->locations().size(), 1);

        Location copy = *locations.get(id);
        copy.name = QStringLiteral("Zahradka");
        QVERIFY(locations.update(copy));
        QCOMPARE(m_db->locations().first().name, QStringLiteral("Zahradka"));

        QVERIFY(locations.remove(id));
        QVERIFY(locations.isEmpty());
        QVERIFY(m_db->locations().isEmpty());
    }

    void locationsAreLoadedFromAnExistingDatabase()
    {
        m_db->insertLocation(QStringLiteral("B"));
        m_db->insertLocation(QStringLiteral("A"));
        Database reopened(m_path);
        QVERIFY(reopened.open());
        Repositories repos;
        repos.load(reopened);
        QStringList names;
        for (const auto &loaded : repos.locations())
            names << loaded->name;
        QCOMPARE(names, (QStringList{QStringLiteral("B"), QStringLiteral("A")}));
    }

    void aFailingLocationWriteLeavesTheContentUnchanged()
    {
        LocationRepository &locations = m_repos->locations();
        const qint64 id = locations.add(location(QStringLiteral("Keep")));
        QVERIFY(m_db->removeLocation(id));
        Location copy = *locations.get(id);
        copy.name = QStringLiteral("Changed");
        expectWarning();
        QVERIFY(!locations.update(copy));
        QCOMPARE(locations.get(id)->name, QStringLiteral("Keep"));
    }

    // ---- Repositories over the real database ----

    void theSchemaStaysAtVersion9()
    {
        QCOMPARE(m_db->schemaVersion(), 9);
        QCOMPARE(Database::latestSchemaVersion(), 9);
    }

    void aCommittedTransactionKeepsTheWritesOfSeveralRepositories()
    {
        {
            Repositories::Transaction transaction = m_repos->transaction();
            QVERIFY(transaction.isActive());
            QVERIFY(m_repos->items().add(beer(QStringLiteral("T"))) > 0);
            QVERIFY(m_repos->guests().add(guest(QStringLiteral("G"))) > 0);
            QVERIFY(transaction.commit());
        }
        QVERIFY(!m_repos->inTransaction());

        Database reopened(m_path);
        QVERIFY(reopened.open());
        QCOMPARE(reopened.menuItems().size(), 1);
        QCOMPARE(reopened.guests().size(), 2);
    }

    void aRolledBackTransactionRestoresTheDatabaseAndTheRepositories()
    {
        const qint64 keep = m_repos->items().add(beer(QStringLiteral("Keep")));
        QSignalSpy reset(m_repos->items().notifier(), &RepositoryNotifier::reset);
        {
            Repositories::Transaction transaction = m_repos->transaction();
            QVERIFY(transaction.isActive());
            QVERIFY(m_repos->items().add(beer(QStringLiteral("Gone"))) > 0);
            QVERIFY(m_repos->items().remove(keep));
            QVERIFY(m_repos->guests().add(guest(QStringLiteral("G"))) > 0);
            // the scope ends without commit()
        }
        QVERIFY(!m_repos->inTransaction());
        QCOMPARE(m_db->menuItems().size(), 1);
        QCOMPARE(m_db->guests().size(), 1);
        QCOMPARE(m_repos->items().count(), 1);
        QCOMPARE(m_repos->items().get(keep)->name, QStringLiteral("Keep"));
        QCOMPARE(m_repos->guests().count(), 1);
        QCOMPARE(reset.count(), 1);
    }

    void transactionsDoNotNest()
    {
        Repositories::Transaction outer = m_repos->transaction();
        QVERIFY(outer.isActive());
        Repositories::Transaction inner = m_repos->transaction();
        QVERIFY(!inner.isActive());
        QVERIFY(m_repos->inTransaction());
        QVERIFY(outer.commit());
        QVERIFY(!m_repos->inTransaction());
    }

    void theGlobalInstanceIsTheOneInstalled()
    {
        Repositories::ScopedInstance scope(*m_repos);
        QCOMPARE(&Repositories::instance(), m_repos.get());
        QCOMPARE(Repositories::instance().guests().count(), 1);
    }

private:
    QTemporaryDir m_dir;
    QString m_path;
    std::unique_ptr<Database> m_db;
    std::unique_ptr<Repositories> m_repos;
};

QTEST_GUILESS_MAIN(TstConfigRepositories)
#include "tst_configrepositories.moc"

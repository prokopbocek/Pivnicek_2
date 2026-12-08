// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "irepository.h"
#include "repositories.h"

#include <QSignalSpy>
#include <QtTest>

#include <vector>

// The core of the repositories (milestone 35q1, Q56 and Q57): the generic IRepository<T> on a fake storage (no database) and
// the Repositories holder with its global instance and its transaction scope.

namespace {

struct Thing
{
    qint64 id = -1;
    QString name;
};

// A repository on a fake storage: a list of the writes, the ids come from a counter and a write can be made to fail
class FakeRepository : public IRepository<Thing>
{
public:
    QStringList writes;
    bool failing = false;
    qint64 nextId = 1;

    void load(const std::vector<Thing> &things) { setContent(things); }

protected:
    qint64 storeInsert(const Thing &entity) override
    {
        if (failing)
            return -1;
        writes << QStringLiteral("insert %1").arg(entity.name);
        return nextId++;
    }
    bool storeUpdate(const Thing &entity) override
    {
        if (failing)
            return false;
        writes << QStringLiteral("update %1 %2").arg(entity.id).arg(entity.name);
        return true;
    }
    bool storeRemove(qint64 id) override
    {
        if (failing)
            return false;
        writes << QStringLiteral("remove %1").arg(id);
        return true;
    }
};

struct FakeHook : RepositoryTransactionHook
{
    QStringList calls;
    bool beginFails = false;
    bool commitFails = false;

    bool begin() override
    {
        calls << QStringLiteral("begin");
        return !beginFails;
    }
    bool commit() override
    {
        calls << QStringLiteral("commit");
        return !commitFails;
    }
    void rollback() override { calls << QStringLiteral("rollback"); }
};

Thing thing(const QString &name)
{
    Thing t;
    t.name = name;
    return t;
}

} // namespace

class TstRepositories : public QObject
{
    Q_OBJECT

private slots:
    // ---- IRepository<T> ----

    void startsEmpty()
    {
        FakeRepository repo;
        QVERIFY(repo.isEmpty());
        QCOMPARE(repo.count(), 0);
        QVERIFY(!repo.get(1));
        QVERIFY(repo.begin() == repo.end());
    }

    void addWritesFirstAndReturnsTheNewId()
    {
        FakeRepository repo;
        const qint64 id = repo.add(thing(QStringLiteral("Kozel")));
        QCOMPARE(id, 1);
        QCOMPARE(repo.writes, QStringList{QStringLiteral("insert Kozel")});
        QVERIFY(repo.contains(id));
        const auto stored = repo.get(id);
        QVERIFY(stored);
        QCOMPARE(stored->id, id);
        QCOMPARE(stored->name, QStringLiteral("Kozel"));
        QCOMPARE(repo.count(), 1);
    }

    void addIgnoresTheIdOfTheGivenEntity()
    {
        FakeRepository repo;
        Thing t = thing(QStringLiteral("A"));
        t.id = 42;
        const qint64 id = repo.add(t);
        QCOMPARE(id, 1);
        QVERIFY(!repo.get(42));
        QVERIFY(repo.get(1));
    }

    void updateWithACopyReplacesThePointerAndKeepsTheOldOneUnchanged()
    {
        FakeRepository repo;
        const qint64 id = repo.add(thing(QStringLiteral("Old")));
        const auto before = repo.get(id);

        Thing copy = *before;
        copy.name = QStringLiteral("New");
        QVERIFY(repo.update(copy));

        QCOMPARE(repo.writes.last(), QStringLiteral("update 1 New"));
        QCOMPARE(repo.get(id)->name, QStringLiteral("New"));
        QVERIFY(repo.get(id) != before);
        QCOMPARE(before->name, QStringLiteral("Old")); // what a reader holds does not change under it
        QCOMPARE(repo.count(), 1);
    }

    void updateOfAMissingEntityFailsWithoutAWrite()
    {
        FakeRepository repo;
        Thing t = thing(QStringLiteral("X"));
        t.id = 5;
        QVERIFY(!repo.update(t));
        QVERIFY(repo.writes.isEmpty());
        QVERIFY(repo.isEmpty());
    }

    void removeDeletes()
    {
        FakeRepository repo;
        const qint64 a = repo.add(thing(QStringLiteral("A")));
        const qint64 b = repo.add(thing(QStringLiteral("B")));
        QVERIFY(repo.remove(a));
        QCOMPARE(repo.writes.last(), QStringLiteral("remove 1"));
        QVERIFY(!repo.get(a));
        QVERIFY(repo.get(b));
        QCOMPARE(repo.count(), 1);
    }

    void removeOfAMissingEntityFailsWithoutAWrite()
    {
        FakeRepository repo;
        QVERIFY(!repo.remove(7));
        QVERIFY(repo.writes.isEmpty());
    }

    void iterationFollowsTheIdOrder()
    {
        FakeRepository repo;
        repo.load({{30, QStringLiteral("c")}, {10, QStringLiteral("a")}, {20, QStringLiteral("b")}});
        QStringList names;
        QList<qint64> ids;
        for (const auto &entity : repo) {
            names << entity->name;
            ids << entity->id;
        }
        QCOMPARE(names, (QStringList{QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")}));
        QCOMPARE(ids, (QList<qint64>{10, 20, 30}));
        QCOMPARE(repo.count(), 3);
    }

    void loadingNeitherWritesNorNotifies()
    {
        FakeRepository repo;
        QSignalSpy added(repo.notifier(), &RepositoryNotifier::added);
        repo.load({{1, QStringLiteral("a")}});
        QVERIFY(repo.writes.isEmpty());
        QCOMPARE(added.count(), 0);
        QCOMPARE(repo.get(1)->name, QStringLiteral("a"));
    }

    void aFailingWriteLeavesTheContentUnchanged()
    {
        FakeRepository repo;
        const qint64 id = repo.add(thing(QStringLiteral("Keep")));
        const auto before = repo.get(id);
        repo.failing = true;

        QCOMPARE(repo.add(thing(QStringLiteral("New"))), -1);
        Thing copy = *before;
        copy.name = QStringLiteral("Changed");
        QVERIFY(!repo.update(copy));
        QVERIFY(!repo.remove(id));

        QCOMPARE(repo.count(), 1);
        QCOMPARE(repo.get(id), before); // the very same pointer
        QCOMPARE(repo.get(id)->name, QStringLiteral("Keep"));
        QCOMPARE(repo.writes.size(), 1);
    }

    void aFailingWriteDoesNotNotify()
    {
        FakeRepository repo;
        const qint64 id = repo.add(thing(QStringLiteral("A")));
        repo.failing = true;
        QSignalSpy added(repo.notifier(), &RepositoryNotifier::added);
        QSignalSpy changed(repo.notifier(), &RepositoryNotifier::changed);
        QSignalSpy removed(repo.notifier(), &RepositoryNotifier::removed);

        repo.add(thing(QStringLiteral("B")));
        repo.update(*repo.get(id));
        repo.remove(id);

        QCOMPARE(added.count(), 0);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(removed.count(), 0);
    }

    void notificationsCarryTheIdAndComeAfterTheChange()
    {
        FakeRepository repo;
        QSignalSpy added(repo.notifier(), &RepositoryNotifier::added);
        QSignalSpy changed(repo.notifier(), &RepositoryNotifier::changed);
        QSignalSpy removed(repo.notifier(), &RepositoryNotifier::removed);

        // The content a listener sees at the moment of the signal
        bool seenInAdded = false;
        bool goneInRemoved = false;
        connect(repo.notifier(), &RepositoryNotifier::added, this, [&](qint64 id) { seenInAdded = repo.contains(id); });
        connect(repo.notifier(), &RepositoryNotifier::removed, this, [&](qint64 id) { goneInRemoved = !repo.contains(id); });

        const qint64 id = repo.add(thing(QStringLiteral("A")));
        QCOMPARE(added.count(), 1);
        QCOMPARE(added.first().first().toLongLong(), id);
        QVERIFY(seenInAdded);

        Thing copy = *repo.get(id);
        copy.name = QStringLiteral("B");
        QVERIFY(repo.update(copy));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(changed.first().first().toLongLong(), id);

        QVERIFY(repo.remove(id));
        QCOMPARE(removed.count(), 1);
        QCOMPARE(removed.first().first().toLongLong(), id);
        QVERIFY(goneInRemoved);
    }

    // ---- Repositories: the global instance (Q57) ----

    void instanceIsTheSameObjectEveryTime()
    {
        QCOMPARE(&Repositories::instance(), &Repositories::instance());
    }

    void setInstanceInstallsAndRemoves()
    {
        Repositories &fallback = Repositories::instance();
        Repositories own;
        Repositories::setInstance(&own);
        QCOMPARE(&Repositories::instance(), &own);
        Repositories::setInstance(nullptr);
        QCOMPARE(&Repositories::instance(), &fallback);
    }

    void scopedInstanceRestoresThePreviousOne()
    {
        Repositories &fallback = Repositories::instance();
        Repositories outer;
        Repositories inner;
        {
            Repositories::ScopedInstance scopeOuter(outer);
            QCOMPARE(&Repositories::instance(), &outer);
            {
                Repositories::ScopedInstance scopeInner(inner);
                QCOMPARE(&Repositories::instance(), &inner);
            }
            QCOMPARE(&Repositories::instance(), &outer);
        }
        QCOMPARE(&Repositories::instance(), &fallback);
    }

    // ---- Repositories::transaction() ----

    void transactionCommits()
    {
        FakeHook hook;
        Repositories repos(&hook);
        {
            Repositories::Transaction tx = repos.transaction();
            QVERIFY(tx.isActive());
            QVERIFY(repos.inTransaction());
            QVERIFY(tx.commit());
            QVERIFY(!tx.isActive());
            QVERIFY(!repos.inTransaction());
        }
        QCOMPARE(hook.calls, (QStringList{QStringLiteral("begin"), QStringLiteral("commit")}));
    }

    void transactionWithoutCommitRollsBack()
    {
        FakeHook hook;
        Repositories repos(&hook);
        {
            Repositories::Transaction tx = repos.transaction();
            QVERIFY(tx.isActive());
        }
        QVERIFY(!repos.inTransaction());
        QCOMPARE(hook.calls, (QStringList{QStringLiteral("begin"), QStringLiteral("rollback")}));
    }

    void explicitRollbackHappensOnce()
    {
        FakeHook hook;
        Repositories repos(&hook);
        {
            Repositories::Transaction tx = repos.transaction();
            tx.rollback();
            QVERIFY(!tx.isActive());
            QVERIFY(!tx.commit());
        }
        QCOMPARE(hook.calls, (QStringList{QStringLiteral("begin"), QStringLiteral("rollback")}));
    }

    void aFailedCommitEndsTheTransaction()
    {
        FakeHook hook;
        hook.commitFails = true;
        Repositories repos(&hook);
        {
            Repositories::Transaction tx = repos.transaction();
            QVERIFY(!tx.commit());
            QVERIFY(!tx.isActive());
            QVERIFY(!repos.inTransaction());
        }
        QCOMPARE(hook.calls, (QStringList{QStringLiteral("begin"), QStringLiteral("commit")})); // no rollback afterwards
    }

    void transactionsDoNotNest()
    {
        FakeHook hook;
        Repositories repos(&hook);
        {
            Repositories::Transaction outer = repos.transaction();
            QVERIFY(outer.isActive());
            {
                Repositories::Transaction inner = repos.transaction();
                QVERIFY(!inner.isActive());
                QVERIFY(!inner.commit());
            } // an inactive scope does nothing
            QVERIFY(outer.isActive());
            QVERIFY(repos.inTransaction());
            QVERIFY(outer.commit());
        }
        QCOMPARE(hook.calls, (QStringList{QStringLiteral("begin"), QStringLiteral("commit")}));

        // After the end of the first one a new one can begin
        Repositories::Transaction again = repos.transaction();
        QVERIFY(again.isActive());
    }

    void aFailedBeginGivesAnInactiveScope()
    {
        FakeHook hook;
        hook.beginFails = true;
        Repositories repos(&hook);
        Repositories::Transaction tx = repos.transaction();
        QVERIFY(!tx.isActive());
        QVERIFY(!repos.inTransaction());
        QCOMPARE(hook.calls, QStringList{QStringLiteral("begin")});
    }

    void withoutAHookThereIsNoTransaction()
    {
        Repositories repos;
        QVERIFY(!repos.transaction().isActive());
    }

    void aMovedTransactionRollsBackOnce()
    {
        FakeHook hook;
        Repositories repos(&hook);
        {
            Repositories::Transaction first = repos.transaction();
            Repositories::Transaction second = std::move(first);
            QVERIFY(!first.isActive());
            QVERIFY(second.isActive());
        }
        QCOMPARE(hook.calls, (QStringList{QStringLiteral("begin"), QStringLiteral("rollback")}));
    }

    void aTransactionGroupsTheWritesOfSeveralRepositories()
    {
        FakeHook hook;
        Repositories repos(&hook);
        FakeRepository a;
        FakeRepository b;
        {
            Repositories::Transaction tx = repos.transaction();
            a.add(thing(QStringLiteral("A")));
            b.add(thing(QStringLiteral("B")));
            QVERIFY(tx.commit());
        }
        QCOMPARE(a.count(), 1);
        QCOMPARE(b.count(), 1);
        QCOMPARE(hook.calls, (QStringList{QStringLiteral("begin"), QStringLiteral("commit")}));
    }
};

QTEST_GUILESS_MAIN(TstRepositories)
#include "tst_repositories.moc"

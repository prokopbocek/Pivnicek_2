// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "categoryrepository.h"
#include "checkrepository.h"
#include "entryrepository.h"
#include "guestrepository.h"
#include "itemrepository.h"
#include "locationrepository.h"
#include "optionsrepository.h"
#include "sessionrepository.h"

#include <QString>

#include <memory>
#include <optional>

class Database;

// The transaction of the storage the repositories write to. The production implementation delegates to Database (installed
// by load()); the tests of the repositories use a fake.
class RepositoryTransactionHook
{
public:
    virtual ~RepositoryTransactionHook() = default;

    virtual bool begin() = 0;
    virtual bool commit() = 0;
    virtual void rollback() = 0;
};

// The holder of the repositories and their global instance (Q57). The production code uses instance(); a test installs its
// own Repositories with a ScopedInstance (or setInstance) and removes it afterwards. C++ only: QML reaches the data through
// the models and the controllers. It owns the repositories of the configuration and of the runtime data (sessions, checks and
// entries) and loads them eagerly from the database (Q56). It also keeps them in step where the database changes more than the
// repository was asked to: removing a session drops its checks and their entries, removing a check drops its entries, removing
// an item clears the reference of the entries made from it.
class Repositories
{
public:
    // The scope of one atomic change over several repositories (RAII): the writes made while it is active are committed by
    // commit() and rolled back when the scope ends without it. Transactions do not nest: while one is active, transaction()
    // returns an inactive scope that does nothing.
    class Transaction
    {
    public:
        Transaction() = default;
        Transaction(Transaction &&other) noexcept;
        Transaction &operator=(Transaction &&other) noexcept;
        Transaction(const Transaction &) = delete;
        Transaction &operator=(const Transaction &) = delete;
        ~Transaction();

        // True from the beginning of the transaction until commit() or rollback()
        bool isActive() const { return m_owner != nullptr; }
        // Writes the changes; false when there is no active transaction or the commit failed (the transaction is over either way)
        bool commit();
        void rollback();

    private:
        friend class Repositories;
        explicit Transaction(Repositories *owner) : m_owner(owner) {}

        Repositories *m_owner = nullptr;
    };

    // Installs a global instance for the lifetime of the object and restores the previous one afterwards
    class ScopedInstance
    {
    public:
        explicit ScopedInstance(Repositories &instance);
        ~ScopedInstance();
        ScopedInstance(const ScopedInstance &) = delete;
        ScopedInstance &operator=(const ScopedInstance &) = delete;

    private:
        Repositories *m_previous;
    };

    explicit Repositories(RepositoryTransactionHook *hook = nullptr);
    Repositories(const Repositories &) = delete;
    Repositories &operator=(const Repositories &) = delete;

    // The global instance: the installed one, otherwise the default one that lives until the end of the program
    static Repositories &instance();
    // Installs `instance` as the global one (not owned); nullptr returns to the default one
    static void setInstance(Repositories *instance);

    // The hook is not owned; without one a transaction cannot begin
    void setTransactionHook(RepositoryTransactionHook *hook) { m_hook = hook; }
    // Connects the repositories to the database (not owned, it must outlive them), loads all of them and makes
    // transaction() work on the transactions of the database. Replaces a hook that was set before. Creates the guest and the
    // session of a new database (ensureCurrentSession()).
    void load(Database &database);

    ItemRepository &items() { return m_items; }
    CategoryRepository &categories() { return m_categories; }
    OptionsRepository &options() { return m_options; }
    GuestRepository &guests() { return m_guests; }
    LocationRepository &locations() { return m_locations; }
    SessionRepository &sessions() { return m_sessions; }
    CheckRepository &checks() { return m_checks; }
    EntryRepository &entries() { return m_entries; }

    // The default name of a guest in the language of the application (the stored language option, else the system language)
    QString defaultGuestName() const;

    // The session that is not closed and its check (the check of the guest of the session); null when there is none. There is
    // exactly one open session after load().
    std::shared_ptr<const Session> currentSession() const { return m_sessions.current(); }
    std::shared_ptr<const Check> currentCheck() const;
    // The id of the configured item of the primary entry of the last beer check of the guest (the one with the highest id that
    // has a primary entry), or nothing when the guest never had one or that item was deleted
    std::optional<qint64> lastBeerItemId(qint64 guestId) const;
    // Creates the guest (if there is none) and a session in the New state with one check of type Unknown when no session is
    // open. Joins the transaction that is active, otherwise it makes its own. False when a write failed.
    bool ensureCurrentSession();

    // Begins a transaction; the result is inactive when one is already active, there is no hook or the begin failed
    Transaction transaction();
    bool inTransaction() const { return m_inTransaction; }

private:
    // Reads the content of the repositories from the database again (after a transaction that did not commit, the content
    // would otherwise show writes the database does not have); the repositories notify reset()
    void reload();

    RepositoryTransactionHook *m_hook = nullptr;
    std::unique_ptr<RepositoryTransactionHook> m_databaseHook; // the production hook of load()
    Database *m_database = nullptr;
    bool m_inTransaction = false;

    ItemRepository m_items;
    CategoryRepository m_categories;
    OptionsRepository m_options;
    GuestRepository m_guests;
    LocationRepository m_locations;
    SessionRepository m_sessions;
    CheckRepository m_checks;
    EntryRepository m_entries;
};

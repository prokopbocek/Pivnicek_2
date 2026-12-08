// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

// The transaction of the storage the repositories write to. The production implementation delegates to Database (installed
// by a later milestone); the tests of the repositories use a fake.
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
// the models and the controllers. The concrete repositories are added by later milestones.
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

    explicit Repositories(RepositoryTransactionHook *hook = nullptr) : m_hook(hook) {}
    Repositories(const Repositories &) = delete;
    Repositories &operator=(const Repositories &) = delete;

    // The global instance: the installed one, otherwise the default one that lives until the end of the program
    static Repositories &instance();
    // Installs `instance` as the global one (not owned); nullptr returns to the default one
    static void setInstance(Repositories *instance);

    // The hook is not owned; without one a transaction cannot begin
    void setTransactionHook(RepositoryTransactionHook *hook) { m_hook = hook; }
    // Begins a transaction; the result is inactive when one is already active, there is no hook or the begin failed
    Transaction transaction();
    bool inTransaction() const { return m_inTransaction; }

private:
    RepositoryTransactionHook *m_hook = nullptr;
    bool m_inTransaction = false;
};

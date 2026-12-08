// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "repositories.h"

#include <utility>

namespace {

Repositories *installedInstance = nullptr;

} // namespace

Repositories::Transaction::Transaction(Transaction &&other) noexcept
    : m_owner(std::exchange(other.m_owner, nullptr))
{
}

Repositories::Transaction &Repositories::Transaction::operator=(Transaction &&other) noexcept
{
    if (this != &other) {
        rollback();
        m_owner = std::exchange(other.m_owner, nullptr);
    }
    return *this;
}

Repositories::Transaction::~Transaction()
{
    rollback();
}

bool Repositories::Transaction::commit()
{
    if (!m_owner)
        return false;
    Repositories *owner = std::exchange(m_owner, nullptr);
    owner->m_inTransaction = false;
    return owner->m_hook->commit();
}

void Repositories::Transaction::rollback()
{
    if (!m_owner)
        return;
    Repositories *owner = std::exchange(m_owner, nullptr);
    owner->m_inTransaction = false;
    owner->m_hook->rollback();
}

Repositories::ScopedInstance::ScopedInstance(Repositories &instance)
    : m_previous(installedInstance)
{
    installedInstance = &instance;
}

Repositories::ScopedInstance::~ScopedInstance()
{
    installedInstance = m_previous;
}

Repositories &Repositories::instance()
{
    if (installedInstance)
        return *installedInstance;
    static Repositories defaultInstance;
    return defaultInstance;
}

void Repositories::setInstance(Repositories *instance)
{
    installedInstance = instance;
}

Repositories::Transaction Repositories::transaction()
{
    if (m_inTransaction || !m_hook || !m_hook->begin())
        return Transaction();
    m_inTransaction = true;
    return Transaction(this);
}

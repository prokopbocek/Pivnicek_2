// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "repositorynotifier.h"

#include <QtTypes>

#include <cstddef>
#include <iterator>
#include <map>
#include <memory>

// The generic repository of one entity type (Q56): the entities live in memory, ordered by id, and are handed out as shared
// pointers to const. An entity is changed by taking a copy, changing the copy and calling update().
//
// Every add / update / remove writes to the storage first and changes the content only when the write succeeded; a failed
// write returns the failure value and leaves the content (and the notifications) untouched. The storage is the three
// protected virtual hooks, implemented per entity, so the template knows no SQL. T needs a copyable `qint64 id` member
// (-1 = not stored yet).
template<typename T>
class IRepository
{
public:
    using Pointer = std::shared_ptr<const T>;

    // Iterates the entities in id order
    class const_iterator
    {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = Pointer;
        using difference_type = std::ptrdiff_t;
        using pointer = const Pointer *;
        using reference = const Pointer &;

        const_iterator() = default;

        reference operator*() const { return m_it->second; }
        pointer operator->() const { return &m_it->second; }
        const_iterator &operator++() { ++m_it; return *this; }
        const_iterator operator++(int) { const_iterator copy = *this; ++m_it; return copy; }
        const_iterator &operator--() { --m_it; return *this; }
        const_iterator operator--(int) { const_iterator copy = *this; --m_it; return copy; }
        friend bool operator==(const const_iterator &a, const const_iterator &b) { return a.m_it == b.m_it; }
        friend bool operator!=(const const_iterator &a, const const_iterator &b) { return a.m_it != b.m_it; }

    private:
        friend class IRepository;
        explicit const_iterator(typename std::map<qint64, Pointer>::const_iterator it) : m_it(it) {}

        typename std::map<qint64, Pointer>::const_iterator m_it;
    };

    IRepository() = default;
    virtual ~IRepository() = default;
    IRepository(const IRepository &) = delete;
    IRepository &operator=(const IRepository &) = delete;

    // The entity of the id; null when there is none
    Pointer get(qint64 id) const
    {
        const auto it = m_entities.find(id);
        return it == m_entities.end() ? Pointer() : it->second;
    }

    bool contains(qint64 id) const { return m_entities.find(id) != m_entities.end(); }
    qint64 count() const { return static_cast<qint64>(m_entities.size()); }
    bool isEmpty() const { return m_entities.empty(); }
    const_iterator begin() const { return const_iterator(m_entities.cbegin()); }
    const_iterator end() const { return const_iterator(m_entities.cend()); }

    // Stores a new entity (its id is ignored) and returns the id it got; -1 when the write failed
    qint64 add(const T &entity)
    {
        const qint64 id = storeInsert(entity);
        if (id < 0)
            return -1;
        T stored = entity;
        stored.id = id;
        m_entities[id] = std::make_shared<const T>(std::move(stored));
        emit m_notifier.added(id);
        return id;
    }

    // Replaces the entity of entity.id; false when there is no such entity or the write failed
    bool update(const T &entity)
    {
        if (!contains(entity.id) || !storeUpdate(entity))
            return false;
        m_entities[entity.id] = std::make_shared<const T>(entity);
        emit m_notifier.changed(entity.id);
        return true;
    }

    // Deletes the entity; false when there is no such entity or the write failed
    bool remove(qint64 id)
    {
        if (!contains(id) || !storeRemove(id))
            return false;
        m_entities.erase(id);
        emit m_notifier.removed(id);
        return true;
    }

    // The models connect to its signals
    RepositoryNotifier *notifier() { return &m_notifier; }

protected:
    // The storage. They are called before the content changes; a failure returns -1 / false.
    virtual qint64 storeInsert(const T &entity) = 0; // returns the id of the new entity
    virtual bool storeUpdate(const T &entity) = 0;
    virtual bool storeRemove(qint64 id) = 0;

    // For loading the stored content at the start (no write, no notification): replaces the whole content
    template<typename Container>
    void setContent(const Container &entities)
    {
        m_entities.clear();
        for (const T &entity : entities)
            m_entities[entity.id] = std::make_shared<const T>(entity);
    }

private:
    std::map<qint64, Pointer> m_entities;
    RepositoryNotifier m_notifier;
};

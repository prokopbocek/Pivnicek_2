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
        prepareStored(stored);
        const Pointer added = std::make_shared<const T>(std::move(stored));
        m_entities[id] = added;
        afterChange(*added);
        emit m_notifier.added(id);
        return id;
    }

    // Replaces the entity of entity.id; false when there is no such entity or the write failed
    bool update(const T &entity)
    {
        if (!contains(entity.id) || !storeUpdate(entity))
            return false;
        T stored = entity;
        prepareUpdated(stored);
        const Pointer changed = std::make_shared<const T>(std::move(stored));
        m_entities[entity.id] = changed;
        afterChange(*changed);
        emit m_notifier.changed(entity.id);
        return true;
    }

    // Deletes the entity; false when there is no such entity or the write failed
    bool remove(qint64 id)
    {
        if (!contains(id) || !storeRemove(id))
            return false;
        const Pointer removed = m_entities[id];
        m_entities.erase(id);
        afterChange(*removed);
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

    // Completes a new entity with what the storage assigned to it (its id is set already, e.g. the position of a row); called by
    // add() before the entity is kept
    virtual void prepareStored(T &) {}
    // The same for a changed entity, called by update() after the write succeeded and before the entity is kept
    virtual void prepareUpdated(T &) {}
    // Called by add(), update() and remove() after the content changed and before the notification (for remove() with the
    // entity that is gone): the place to keep another repository in step
    virtual void afterChange(const T &) {}

    // For loading the stored content at the start (no write, no notification): replaces the whole content
    template<typename Container>
    void setContent(const Container &entities)
    {
        m_entities.clear();
        for (const T &entity : entities)
            m_entities[entity.id] = std::make_shared<const T>(entity);
    }

    // For keeping the content in step with a change that the storage made by itself (a cascade, a reference that was cleared):
    // no write; the entity of that id is replaced (nothing happens when there is none) and `changed` is notified
    void refresh(const T &entity)
    {
        if (!contains(entity.id))
            return;
        m_entities[entity.id] = std::make_shared<const T>(entity);
        emit m_notifier.changed(entity.id);
    }
    // The same for an entity that the storage deleted by itself: no write; `removed` is notified
    void discard(qint64 id)
    {
        if (m_entities.erase(id) != 0)
            emit m_notifier.removed(id);
    }

private:
    std::map<qint64, Pointer> m_entities;
    RepositoryNotifier m_notifier;
};

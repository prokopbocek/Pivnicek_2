// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "item.h"

#include <QAbstractListModel>
#include <QCollator>
#include <QList>
#include <QtQmlIntegration/qqmlintegration.h>

// The configured items, sorted by category and then by name. It shows the content of the item repository (Repositories::instance())
// and follows its notifications; every change is made by writing to the repository.
class MenuItemModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        CategoryRole,
        NameRole,
        PriceRole,
        VolumeMlRole,
        AlcoholRole,
    };
    Q_ENUM(Role)

    // Bit flags returned by validate()
    enum InvalidField {
        CategoryInvalid = 1,
        NameInvalid = 2,
        PriceInvalid = 4,
        VolumeInvalid = 8,
        AlcoholInvalid = 16,
    };
    Q_ENUM(InvalidField)

    explicit MenuItemModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Checks the values of the item form. Returns 0 when they are valid, otherwise the InvalidField flags of the
    // wrong values. Price, volumeMl and alcohol are numbers or text ("4,7" and "4.7" are both accepted); an empty
    // price is valid. Beer and drinks need a volume and an alcohol percentage, food ignores them.
    Q_INVOKABLE int validate(int category, const QString &name, const QVariant &price,
                             const QVariant &volumeMl, const QVariant &alcohol) const;

    // Same parameters as validate(). Returns the id of the new item, or -1 when the values are not valid or the
    // write failed.
    Q_INVOKABLE qint64 addItem(int category, const QString &name, const QVariant &price,
                               const QVariant &volumeMl, const QVariant &alcohol);
    Q_INVOKABLE bool updateItem(qint64 id, int category, const QString &name, const QVariant &price,
                                const QVariant &volumeMl, const QVariant &alcohol);
    Q_INVOKABLE bool removeItem(qint64 id);

    // The item at the given row as a map with the role names as keys (empty when out of range)
    Q_INVOKABLE QVariantMap get(int row) const;
    // The values offered for a new item of the given category (an empty name, the volume and alcohol of the category)
    Q_INVOKABLE QVariantMap itemDefaults(int category) const;
    Q_INVOKABLE int indexOfId(qint64 id) const;

    // Reads everything from the repository again
    void reload();

signals:
    void countChanged();
    // Emitted after the item was deleted, so that dependants can forget their references to it
    void itemRemoved(qint64 id);

private:
    // The reactions to the notifications of the repository
    void itemAdded(qint64 id);
    void itemChanged(qint64 id);
    void itemDeleted(qint64 id);
    bool lessThan(const Item &a, const Item &b) const;
    // Row where the item belongs in the sorted list, not counting the row "ignoredRow"
    int sortedRow(const Item &item, int ignoredRow = -1) const;
    bool makeItem(Item &item, int category, const QString &name, const QVariant &price,
                  const QVariant &volumeMl, const QVariant &alcohol) const;
    // Parses the form values into the item and returns the InvalidField flags
    static int parseItem(Item &item, int category, const QString &name, const QVariant &price,
                         const QVariant &volumeMl, const QVariant &alcohol);

    QCollator m_collator;
    QList<Item> m_items;
};

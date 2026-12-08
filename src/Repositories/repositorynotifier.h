// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QObject>
#include <QtTypes>

// The change notification of a repository. IRepository<T> is a template and cannot be a QObject, so every repository owns
// one of these; the models connect to its signals and refresh themselves. The signals are emitted after the content of the
// repository has changed.
class RepositoryNotifier : public QObject
{
    Q_OBJECT

public:
    explicit RepositoryNotifier(QObject *parent = nullptr);

signals:
    void added(qint64 id);
    void changed(qint64 id);
    void removed(qint64 id);
    // The whole content was replaced (loaded, or reloaded after a rolled back transaction): the models read everything again
    void reset();
};

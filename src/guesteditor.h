// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "guest.h"

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

class Database;

// Reads, validates and saves the guest of the current session for the guest dialog (SPEC.MD 3.9). The rules:
// the name is required; the age is a whole number of years 1-120 and may be empty; the weight is 1-500 kg and may
// be empty ("70,5" and "70.5" are both accepted); the gender is one of the Guest::Gender values.
class GuestEditor : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")

public:
    // Bit flags returned by validate()
    enum InvalidField {
        NameInvalid = 1,
        AgeInvalid = 2,
        GenderInvalid = 4,
        WeightInvalid = 8,
    };
    Q_ENUM(InvalidField)

    // The gender values of the dialog (the numbers of Guest::Gender)
    enum Gender {
        NotSpecified = static_cast<int>(Guest::Gender::NotSpecified),
        Male = static_cast<int>(Guest::Gender::Male),
        Female = static_cast<int>(Guest::Gender::Female),
        Other = static_cast<int>(Guest::Gender::Other),
    };
    Q_ENUM(Gender)

    static constexpr int minAge = 1;
    static constexpr int maxAge = 120;
    static constexpr double minWeightKg = 1;
    static constexpr double maxWeightKg = 500;

    explicit GuestEditor(Database *database, QObject *parent = nullptr);

    // The guest of the current session as {name, age, gender, weightKg}; age and weightKg are null when not set
    Q_INVOKABLE QVariantMap guest() const;

    // Checks the values of the dialog. Returns 0 when they are valid, otherwise the InvalidField flags of the wrong
    // values. Age and weight are numbers or text; an empty one is valid.
    Q_INVOKABLE int validate(const QString &name, const QVariant &age, int gender, const QVariant &weightKg) const;

    // Same parameters as validate(). Stores the values in the guest of the current session. Returns false when they
    // are not valid or the database write failed.
    Q_INVOKABLE bool save(const QString &name, const QVariant &age, int gender, const QVariant &weightKg);

    // Parses the values of the dialog into the guest (its id is left as it is) and returns the InvalidField flags
    static int parse(Guest &guest, const QString &name, const QVariant &age, int gender, const QVariant &weightKg);

signals:
    void guestChanged();

private:
    Database *m_database;
};

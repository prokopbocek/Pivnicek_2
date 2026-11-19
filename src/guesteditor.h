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

// Reads, validates and saves the guest of the current session for the guest dialog (SPEC.MD 3.13, 3.19). The rules:
// the name is required; the age is a whole number of years 18-100; the weight is 40-400 kg ("70,5" and "70.5" are
// both accepted); the height is a whole number of cm 140-220; the beer grace period is a whole number of minutes
// 0-1000; the average beer consumption time is a whole number of minutes 1-1000; the sobriety threshold is 0-1 per
// mille (decimal); the gender is male or female.
// Nothing may be empty: a value that does not pass is replaced by its default when saving.
class GuestEditor : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created in C++")

public:
    // Bit flags returned by validate() and save()
    enum InvalidField {
        NameInvalid = 1,
        AgeInvalid = 2,
        GenderInvalid = 4,
        WeightInvalid = 8,
        HeightInvalid = 16,
        BeerGraceInvalid = 32,
        AvgBeerInvalid = 64,
        SobrietyInvalid = 128,
    };
    Q_ENUM(InvalidField)

    // The gender values of the dialog (the numbers of Guest::Gender)
    enum Gender {
        Male = static_cast<int>(Guest::Gender::Male),
        Female = static_cast<int>(Guest::Gender::Female),
    };
    Q_ENUM(Gender)

    // Returned by save() when nothing could be saved
    static constexpr int SaveFailed = -1;

    static constexpr int minAge = 18;
    static constexpr int maxAge = 100;
    static constexpr double minWeightKg = 40;
    static constexpr double maxWeightKg = 400;
    static constexpr int minHeightCm = 140;
    static constexpr int maxHeightCm = 220;
    static constexpr int minBeerGraceMinutes = 0;
    static constexpr int maxBeerGraceMinutes = 1000;
    static constexpr int minAvgBeerMinutes = 1;
    static constexpr int maxAvgBeerMinutes = 1000;
    static constexpr double minSobrietyThreshold = 0;
    static constexpr double maxSobrietyThreshold = 1;

    explicit GuestEditor(Database *database, QObject *parent = nullptr);

    // The guest of the current session as {name, age, gender, weightKg, heightCm, beerGraceMinutes, avgBeerMinutes,
    // sobrietyThreshold}.
    // avgBeerMinutes is the CURRENT average beer consumption time calculated from the beer records of the current check
    // (SPEC.MD 3.14), rounded to whole minutes.
    Q_INVOKABLE QVariantMap guest() const;

    // Checks the values of the dialog (the numbers are numbers or text). Returns 0 when they are valid, otherwise the
    // InvalidField flags of the values that are wrong; an empty number is wrong.
    Q_INVOKABLE int validate(const QString &name, const QVariant &age, int gender, const QVariant &weightKg,
                             const QVariant &heightCm, const QVariant &beerGraceMinutes,
                             const QVariant &avgBeerMinutes, const QVariant &sobrietyThreshold) const;

    // Same parameters as validate(). Stores the values in the guest of the current session; every value that is not
    // valid is replaced by its default (SPEC.MD 3.13). An average beer consumption time equal to the one guest() showed
    // is not stored (it is calculated and rounded); a different one becomes the configured value and its edit time
    // (SPEC.MD 3.14). Returns the InvalidField flags of the replaced values (0 = all
    // stored as entered), or SaveFailed when there is no session or the database write failed.
    Q_INVOKABLE int save(const QString &name, const QVariant &age, int gender, const QVariant &weightKg,
                         const QVariant &heightCm, const QVariant &beerGraceMinutes, const QVariant &avgBeerMinutes,
                         const QVariant &sobrietyThreshold);

    // Parses the values of the dialog into the guest (its id and avgEditedAt are left as they are); every value that
    // is not valid is replaced by its default. Returns the InvalidField flags of the replaced values.
    static int parse(Guest &guest, const QString &defaultName, const QString &name, const QVariant &age, int gender,
                     const QVariant &weightKg, const QVariant &heightCm, const QVariant &beerGraceMinutes,
                     const QVariant &avgBeerMinutes, const QVariant &sobrietyThreshold);

signals:
    void guestChanged();

private:
    Database *m_database;
};

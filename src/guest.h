// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QString>

#include <optional>

// A guest: the owner of a check (a configuration entity, SPEC.MD 2.4). One guest exists implicitly.
struct Guest
{
    enum class Gender {
        Male = 1,
        Female = 2,
    };

    // The defaults of the values (SPEC.MD 3.13); a value that is missing or out of its range becomes the default
    static constexpr int defaultAge = 35;
    static constexpr double defaultWeightKg = 75;
    static constexpr int defaultHeightCm = 180;
    static constexpr int defaultBeerGraceMinutes = 10;
    static constexpr double defaultAvgBeerMinutes = 30;
    static constexpr double defaultSobrietyThreshold = 0.3;

    qint64 id = -1; // -1 = not stored yet
    QString name;
    int age = defaultAge; // years
    Gender gender = Gender::Male;
    double weightKg = defaultWeightKg;
    int heightCm = defaultHeightCm;
    int beerGraceMinutes = defaultBeerGraceMinutes;
    // The average beer consumption time as configured in the guest dialog: the starting value of the calculation
    // from the beer records (SPEC.MD 3.14)
    double avgBeerMinutes = defaultAvgBeerMinutes;
    // When avgBeerMinutes was last edited (milliseconds since the epoch, UTC); empty = never
    std::optional<qint64> avgEditedAt;
    // The alcohol concentration (per mille) the guest counts as sober: the sober time estimate counts toward it
    // (SPEC.MD 3.19)
    double sobrietyThreshold = defaultSobrietyThreshold;

    // The name of the implicit guest: "Host" for the language "cs", "Guest" otherwise (the name is data, created once)
    static QString defaultName(const QString &language);
    // The stored number of a gender, or Male for an unknown number
    static Gender genderFromInt(int value);
};

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QString>

#include <optional>

// A guest: the owner of a check (a configuration entity, SPEC.MD 2.4). One guest exists implicitly.
struct Guest
{
    enum class Gender {
        NotSpecified = 0,
        Male = 1,
        Female = 2,
        Other = 3,
    };

    qint64 id = -1; // -1 = not stored yet
    QString name;
    std::optional<int> age;        // years; empty = not set
    Gender gender = Gender::NotSpecified;
    std::optional<double> weightKg; // empty = not set

    // The name of the implicit guest: "Host" for the language "cs", "Guest" otherwise (the name is data, created once)
    static QString defaultName(const QString &language);
    // The stored number of a gender, or NotSpecified for an unknown number
    static Gender genderFromInt(int value);
};

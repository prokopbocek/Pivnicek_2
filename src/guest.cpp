// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "guest.h"

QString Guest::defaultName(const QString &language)
{
    return language == QLatin1String("cs") ? QStringLiteral("Host") : QStringLiteral("Guest");
}

Guest::Gender Guest::genderFromInt(int value)
{
    switch (static_cast<Gender>(value)) {
    case Gender::Male:
    case Gender::Female:
    case Gender::Other:
        return static_cast<Gender>(value);
    case Gender::NotSpecified:
        break;
    }
    return Gender::NotSpecified;
}

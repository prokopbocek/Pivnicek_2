// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "guestcheck.h"

CheckType GuestCheck::typeFromInt(int value)
{
    switch (static_cast<CheckType>(value)) {
    case CheckType::Standard:
    case CheckType::Beer:
        return static_cast<CheckType>(value);
    case CheckType::Unknown:
        break;
    }
    return CheckType::Unknown;
}

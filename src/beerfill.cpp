// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "beerfill.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr double millisecondsPerMinute = 60.0 * 1000.0;

}

BeerFill::BeerFill(QObject *parent)
    : QObject(parent)
{
}

int BeerFill::state(qint64 elapsedMs, double averageMinutes)
{
    const double averageMs = averageMinutes * millisecondsPerMinute;
    if (!(averageMs > 0)) // no usable average: nothing to wait for
        return 0;
    if (elapsedMs <= 0)
        return maxState;
    const double consumed = std::min(static_cast<double>(elapsedMs) / averageMs, 1.0);
    return std::clamp(static_cast<int>(std::lround(maxState * (1.0 - consumed))), 0, maxState);
}

qint64 BeerFill::msToNextChange(qint64 elapsedMs, double averageMinutes)
{
    const double averageMs = averageMinutes * millisecondsPerMinute;
    const int current = state(elapsedMs, averageMinutes);
    if (current == 0)
        return -1;
    // State s turns into s - 1 when 19 * (1 - t / average) falls below s - 1/2
    const double changeAt = averageMs * (maxState - current + 0.5) / maxState;
    const double wait = std::floor(changeAt - static_cast<double>(elapsedMs)) + 1;
    return static_cast<qint64>(std::clamp(wait, 1.0, std::ceil(averageMs / maxState)));
}

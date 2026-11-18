// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "alcoholcalculator.h"

#include <algorithm>

namespace {

constexpr double millisecondsPerMinute = 60.0 * 1000.0;
constexpr double millisecondsPerHour = 60.0 * millisecondsPerMinute;
constexpr double ethanolDensity = 0.8; // g/ml

}

AlcoholCalculator::Result AlcoholCalculator::calculate(Gender gender, int age, double weightKg, double heightCm,
                                                       double volumeMl, double alcoholPercent, double hoursSinceStart)
{
    Result result;
    result.alcoholGrams = volumeMl * (alcoholPercent / 100.0) * ethanolDensity;
    if (!(weightKg > 0))
        return result; // nothing to divide by

    const bool male = gender == Gender::Male;
    double r = male ? 0.70 : 0.60;
    const double beta = male ? 0.15 : 0.12; // per mille per hour

    // With the height known the factor is refined by the Watson total body water (litres)
    if (heightCm > 0) {
        const double totalBodyWater = male ? 2.447 - 0.09156 * age + 0.1074 * heightCm + 0.3362 * weightKg
                                           : -2.097 + 0.1069 * heightCm + 0.2466 * weightKg;
        if (totalBodyWater > 0)
            r = totalBodyWater / weightKg;
    }

    result.concentration = std::max(0.0, result.alcoholGrams / (weightKg * r) - beta * hoursSinceStart);
    result.hoursToSober = result.concentration > 0 ? result.concentration / beta : 0.0;
    return result;
}

double AlcoholCalculator::consumedFraction(qint64 addedAtMs, qint64 nowMs, double averageMinutes)
{
    const double averageMs = averageMinutes * millisecondsPerMinute;
    if (!(averageMs > 0))
        return 1.0;
    return std::clamp(static_cast<double>(nowMs - addedAtMs) / averageMs, 0.0, 1.0);
}

// include full volume of all except for most present beer
// most present beer is a fraction it was added less than averageMinutes ago
double AlcoholCalculator::consumedVolumeMl(const QList<qint64> &recordTimes, double beerVolumeMl,
                                           double averageMinutes, qint64 nowMs)
{
    double volume = 0;
    size_t counter = 0;
    size_t numRecords = recordTimes.size();
    for (const qint64 addedAt : recordTimes)    // sorted by oldest first
    {
        if (counter < numRecords - 1)
        {
            volume += beerVolumeMl;     
        }
        else
        {
			volume += beerVolumeMl * consumedFraction(addedAt, nowMs, averageMinutes);
        }
        ++counter;
    }
    return volume;
}

AlcoholCalculator::Result AlcoholCalculator::estimate(const Guest &guest, double beerVolumeMl,
                                                      double beerAlcoholPercent, const QList<qint64> &recordTimes,
                                                      double averageMinutes, qint64 nowMs)
{
    if (recordTimes.isEmpty())
        return {};

    const qint64 first = *std::min_element(recordTimes.cbegin(), recordTimes.cend());
    const double hoursSinceStart = std::max(0.0, static_cast<double>(nowMs - first) / millisecondsPerHour);
    const double volume = consumedVolumeMl(recordTimes, beerVolumeMl, averageMinutes, nowMs);
    //TODO: if alcoholMetering == "immediate" { volume = recordTimes.size() *  beerVolumeMl } 
    return calculate(fromGuestGender(guest.gender), guest.age, guest.weightKg, guest.heightCm, volume,
                     beerAlcoholPercent, hoursSinceStart);
}

AlcoholCalculator::Gender AlcoholCalculator::fromGuestGender(Guest::Gender gender)
{
    return gender == Guest::Gender::Female ? Gender::Female : Gender::Male;
}

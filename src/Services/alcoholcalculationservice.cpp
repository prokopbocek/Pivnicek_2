// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "alcoholcalculationservice.h"

#include <algorithm>
#include <optional>

namespace {

constexpr double millisecondsPerMinute = 60.0 * 1000.0;
constexpr double millisecondsPerHour = 60.0 * millisecondsPerMinute;
constexpr double ethanolDensity = 0.8; // g/ml

}

double AlcoholCalculationService::alcoholGramsOf(double volumeMl, double alcoholPercent)
{
    return volumeMl * (alcoholPercent / 100.0) * ethanolDensity;
}

AlcoholCalculationService::Result AlcoholCalculationService::calculate(Gender gender, int age, double weightKg, double heightCm,
                                                       double volumeMl, double alcoholPercent, double hoursSinceStart,
                                                       double soberThreshold)
{
    return calculateFromGrams(gender, age, weightKg, heightCm, alcoholGramsOf(volumeMl, alcoholPercent), hoursSinceStart,
                              soberThreshold);
}

AlcoholCalculationService::Result AlcoholCalculationService::calculateFromGrams(Gender gender, int age, double weightKg, double heightCm,
                                                                double alcoholGrams, double hoursSinceStart,
                                                                double soberThreshold)
{
    Result result;
    result.alcoholGrams = alcoholGrams;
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
    // Sober = at (or below) the sobriety threshold, not necessarily at 0 (SPEC.MD 3.19)
    result.hoursToSober = std::max(0.0, (result.concentration - soberThreshold) / beta);
    return result;
}

double AlcoholCalculationService::consumedFraction(qint64 addedAtMs, qint64 nowMs, double averageMinutes)
{
    const double averageMs = averageMinutes * millisecondsPerMinute;
    if (!(averageMs > 0))
        return 1.0;
    return std::clamp(static_cast<double>(nowMs - addedAtMs) / averageMs, 0.0, 1.0);
}

double AlcoholCalculationService::consumedVolumeMl(const QList<qint64> &recordTimes, double beerVolumeMl,
                                           double averageMinutes, qint64 nowMs)
{
    if (recordTimes.isEmpty())
        return 0.0;

    // Only the newest beer can still be being consumed: every older one counts in full
    const qint64 newest = *std::max_element(recordTimes.cbegin(), recordTimes.cend());
    const qsizetype olderBeers = recordTimes.size() - 1;
    return olderBeers * beerVolumeMl + beerVolumeMl * consumedFraction(newest, nowMs, averageMinutes);
}

AlcoholCalculationService::Result AlcoholCalculationService::estimate(const Guest &guest,
                                                                      const std::optional<Entry> &primary,
                                                                      const QList<Entry> &otherEntries,
                                                                      double averageMinutes, qint64 nowMs,
                                                                      AlcoholMetering metering)
{
    const QList<qint64> recordTimes = primary ? primary->additionTimes : QList<qint64>();
    // The elimination starts at the first addition of any entry
    std::optional<qint64> first;
    if (!recordTimes.isEmpty())
        first = *std::min_element(recordTimes.cbegin(), recordTimes.cend());
    for (const Entry &entry : otherEntries) {
        if (!entry.additionTimes.isEmpty()) {
            const qint64 entryFirst = *std::min_element(entry.additionTimes.cbegin(), entry.additionTimes.cend());
            first = first ? std::min(*first, entryFirst) : entryFirst;
        }
    }
    if (!first)
        return {};

    const double beerVolumeMl = primary ? primary->item.volumeMl.value_or(0) : 0.0;
    const double beerAlcoholPercent = primary ? primary->item.alcohol.value_or(0.0) : 0.0;
    const double hoursSinceStart = std::max(0.0, static_cast<double>(nowMs - *first) / millisecondsPerHour);
    // Immediate: every beer counts in full at once
    const double volume = metering == AlcoholMetering::Immediate
        ? static_cast<double>(recordTimes.size()) * beerVolumeMl
        : consumedVolumeMl(recordTimes, beerVolumeMl, averageMinutes, nowMs);
    double grams = alcoholGramsOf(volume, beerAlcoholPercent);
    for (const Entry &entry : otherEntries) {
        if (entry.count > 0)
            grams += alcoholGramsOf(static_cast<double>(entry.count) * entry.item.volumeMl.value_or(0),
                                    entry.item.alcohol.value_or(0.0));
    }
    return calculateFromGrams(fromGuestGender(guest.gender), guest.age, guest.weightKg, guest.heightCm, grams,
                              hoursSinceStart, guest.sobrietyThreshold);
}

AlcoholCalculationService::Gender AlcoholCalculationService::fromGuestGender(Guest::Gender gender)
{
    return gender == Guest::Gender::Female ? Gender::Female : Gender::Male;
}

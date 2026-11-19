// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include "guest.h"

#include <QList>
#include <QtTypes>

// The alcohol concentration and the sober time estimate (SPEC.MD 3.15). The arithmetic and the constants are those of
// the formula of the author (Docs/3.0_Pivnicek_phase_3.txt): the Widmark equation with the Watson total body water.
// A rough calculation, not a measurement.
class AlcoholCalculator
{
public:
    // How the volume of the drunk beer is metered (the setting `alcoholMetering`, SPEC.MD 3.17 point 1)
    enum class AlcoholMetering {
        Continuous, // the newest beer counts with the fraction consumed so far (3.15)
        Immediate,  // every beer counts in full at the moment it is added
    };

    enum class Gender {
        Male,
        Female,
    };

    struct Result
    {
        double alcoholGrams = 0;     // pure ethanol of the drunk volume
        double concentration = 0;    // per mille, never below 0
        double hoursToSober = 0;     // from now until the concentration falls to the sobriety threshold, else 0
    };

    // The formula of the document. `heightCm` <= 0 (or `weightKg` <= 0) selects the plain Widmark factor of the gender.
    // `hoursSinceStart` is the time since the start of drinking; the drink is taken as drunk evenly over it.
    // `soberThreshold` is the concentration (per mille) that counts as sober (SPEC.MD 3.19): the time to sober is the
    // time until the concentration falls to it, 0 when the concentration is at or below it already.
    static Result calculate(Gender gender, int age, double weightKg, double heightCm, double volumeMl,
                            double alcoholPercent, double hoursSinceStart, double soberThreshold = 0);

    // The share (0 ... 1) of a beer added at `addedAtMs` that is consumed at `nowMs` when a beer is consumed evenly over
    // `averageMinutes`: 1 for an average of 0 or less, 0 for a beer from the future (the clock was set back).
    static double consumedFraction(qint64 addedAtMs, qint64 nowMs, double averageMinutes);

    // The volume that is consumed at `nowMs`: every beer of `beerVolumeMl` counts in full except the newest one, which
    // counts with its consumed fraction (the older ones are consumed already). The records may be in any order.
    static double consumedVolumeMl(const QList<qint64> &recordTimes, double beerVolumeMl, double averageMinutes,
                                   qint64 nowMs);

    // The estimate for a guest at `nowMs`: the consumed volume of the beer records (any order) of a beer with
    // `beerVolumeMl` and `beerAlcoholPercent`, and the time since the first record. Without records everything is 0.
    // With `Immediate` metering the volume is `records * beerVolumeMl`. The time to sober counts toward the
    // sobriety threshold of the guest (SPEC.MD 3.19); the concentration is not affected by it.
    static Result estimate(const Guest &guest, double beerVolumeMl, double beerAlcoholPercent,
                           const QList<qint64> &recordTimes, double averageMinutes, qint64 nowMs,
                           AlcoholMetering metering = AlcoholMetering::Continuous);

    static Gender fromGuestGender(Guest::Gender gender);
};

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "guesteditor.h"

#include "database.h"
#include "repositories.h"
#include "variantconversion.h"
#include "item.h"

namespace {

// Parses a whole number in [min, max] into value; returns false (and leaves value alone) when it does not pass
bool parseInt(const QVariant &text, int min, int max, int &value)
{
    bool ok = false;
    const std::optional<int> number = VariantConversion::toOptionalInt(text, &ok);
    if (!ok || !number || *number < min || *number > max)
        return false;
    value = *number;
    return true;
}

bool parseDouble(const QVariant &text, double min, double max, double &value)
{
    bool ok = false;
    const std::optional<double> number = VariantConversion::toOptionalDouble(text, &ok);
    if (!ok || !number || *number < min || *number > max)
        return false;
    value = *number;
    return true;
}

} // namespace

GuestEditor::GuestEditor(Database *database, QObject *parent)
    : QObject(parent)
    , m_database(database)
{
}

QVariantMap GuestEditor::guest() const
{
    Repositories &repositories = Repositories::instance();
    Guest guest;
    guest.name = repositories.defaultGuestName();
    if (const std::optional<Session> session = m_database->currentSession()) {
        if (const std::shared_ptr<const Guest> stored = repositories.guests().get(session->guestId))
            guest = *stored;
    }
    return {
        {QStringLiteral("name"), guest.name},
        {QStringLiteral("age"), guest.age},
        {QStringLiteral("gender"), static_cast<int>(guest.gender)},
        {QStringLiteral("weightKg"), guest.weightKg},
        {QStringLiteral("heightCm"), guest.heightCm},
        {QStringLiteral("beerGraceMinutes"), guest.beerGraceMinutes},
        {QStringLiteral("avgBeerMinutes"), guest.avgBeerMinutes},
        {QStringLiteral("sobrietyThreshold"), guest.sobrietyThreshold},
    };
}

int GuestEditor::validate(const QString &name, const QVariant &age, int gender, const QVariant &weightKg,
                          const QVariant &heightCm, const QVariant &beerGraceMinutes,
                          const QVariant &avgBeerMinutes, const QVariant &sobrietyThreshold) const
{
    Guest guest;
    return parse(guest, QString(), name, age, gender, weightKg, heightCm, beerGraceMinutes, avgBeerMinutes,
                 sobrietyThreshold);
}

int GuestEditor::save(const QString &name, const QVariant &age, int gender, const QVariant &weightKg,
                      const QVariant &heightCm, const QVariant &beerGraceMinutes, const QVariant &avgBeerMinutes,
                      const QVariant &sobrietyThreshold)
{
    const std::optional<Session> session = m_database->currentSession();
    if (!session)
        return SaveFailed;
    Repositories &repositories = Repositories::instance();
    const std::shared_ptr<const Guest> stored = repositories.guests().get(session->guestId);
    if (!stored)
        return SaveFailed;
    Guest guest = *stored;
    const int replaced = parse(guest, repositories.defaultGuestName(), name, age, gender, weightKg, heightCm,
                               beerGraceMinutes, avgBeerMinutes, sobrietyThreshold);
    // The average is only the default for the next beer checks: a beer check keeps the value it was started with, so
    // there is nothing to override here (SPEC.MD 3.13, 3.14)
    if (!repositories.guests().update(guest)) {
        qWarning("Cannot save the guest: %s", qPrintable(m_database->lastError()));
        return SaveFailed;
    }
    emit guestChanged();
    return replaced;
}

int GuestEditor::parse(Guest &guest, const QString &defaultName, const QString &name, const QVariant &age, int gender,
                       const QVariant &weightKg, const QVariant &heightCm, const QVariant &beerGraceMinutes,
                       const QVariant &avgBeerMinutes, const QVariant &sobrietyThreshold)
{
    int replaced = 0;

    guest.name = name.trimmed();
    if (guest.name.isEmpty()) {
        guest.name = defaultName;
        replaced |= NameInvalid;
    }

    if (!parseInt(age, minAge, maxAge, guest.age)) {
        guest.age = Guest::defaultAge;
        replaced |= AgeInvalid;
    }

    if (gender == Male || gender == Female) {
        guest.gender = Guest::genderFromInt(gender);
    } else {
        guest.gender = Guest::Gender::Male;
        replaced |= GenderInvalid;
    }

    if (!parseDouble(weightKg, minWeightKg, maxWeightKg, guest.weightKg)) {
        guest.weightKg = Guest::defaultWeightKg;
        replaced |= WeightInvalid;
    }

    if (!parseInt(heightCm, minHeightCm, maxHeightCm, guest.heightCm)) {
        guest.heightCm = Guest::defaultHeightCm;
        replaced |= HeightInvalid;
    }

    if (!parseInt(beerGraceMinutes, minBeerGraceMinutes, maxBeerGraceMinutes, guest.beerGraceMinutes)) {
        guest.beerGraceMinutes = Guest::defaultBeerGraceMinutes;
        replaced |= BeerGraceInvalid;
    }

    int avgMinutes = 0;
    if (parseInt(avgBeerMinutes, minAvgBeerMinutes, maxAvgBeerMinutes, avgMinutes)) {
        guest.avgBeerMinutes = avgMinutes;
    } else {
        guest.avgBeerMinutes = Guest::defaultAvgBeerMinutes;
        replaced |= AvgBeerInvalid;
    }

    if (!parseDouble(sobrietyThreshold, minSobrietyThreshold, maxSobrietyThreshold, guest.sobrietyThreshold)) {
        guest.sobrietyThreshold = Guest::defaultSobrietyThreshold;
        replaced |= SobrietyInvalid;
    }

    return replaced;
}

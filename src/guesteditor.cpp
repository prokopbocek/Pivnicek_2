// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "guesteditor.h"

#include "database.h"
#include "item.h"

namespace {

// Parses a whole number in [min, max] into value; returns false (and leaves value alone) when it does not pass
bool parseInt(const QVariant &text, int min, int max, int &value)
{
    bool ok = false;
    const std::optional<int> number = ItemData::toOptionalInt(text, &ok);
    if (!ok || !number || *number < min || *number > max)
        return false;
    value = *number;
    return true;
}

bool parseDouble(const QVariant &text, double min, double max, double &value)
{
    bool ok = false;
    const std::optional<double> number = ItemData::toOptionalDouble(text, &ok);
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
    Guest guest;
    guest.name = m_database->defaultGuestName();
    if (const std::optional<Session> session = m_database->currentSession()) {
        if (const std::optional<Guest> stored = m_database->guest(session->guestId))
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
    };
}

int GuestEditor::validate(const QString &name, const QVariant &age, int gender, const QVariant &weightKg,
                          const QVariant &heightCm, const QVariant &beerGraceMinutes,
                          const QVariant &avgBeerMinutes) const
{
    Guest guest;
    return parse(guest, QString(), name, age, gender, weightKg, heightCm, beerGraceMinutes, avgBeerMinutes);
}

int GuestEditor::save(const QString &name, const QVariant &age, int gender, const QVariant &weightKg,
                      const QVariant &heightCm, const QVariant &beerGraceMinutes, const QVariant &avgBeerMinutes)
{
    const std::optional<Session> session = m_database->currentSession();
    if (!session)
        return SaveFailed;
    std::optional<Guest> guest = m_database->guest(session->guestId);
    if (!guest)
        return SaveFailed;
    const int replaced = parse(*guest, m_database->defaultGuestName(), name, age, gender, weightKg, heightCm,
                               beerGraceMinutes, avgBeerMinutes);
    if (!m_database->updateGuest(*guest)) {
        qWarning("Cannot save the guest: %s", qPrintable(m_database->lastError()));
        return SaveFailed;
    }
    emit guestChanged();
    return replaced;
}

int GuestEditor::parse(Guest &guest, const QString &defaultName, const QString &name, const QVariant &age, int gender,
                       const QVariant &weightKg, const QVariant &heightCm, const QVariant &beerGraceMinutes,
                       const QVariant &avgBeerMinutes)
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

    return replaced;
}

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "guesteditor.h"

#include "database.h"
#include "item.h"

GuestEditor::GuestEditor(Database *database, QObject *parent)
    : QObject(parent)
    , m_database(database)
{
}

QVariantMap GuestEditor::guest() const
{
    Guest guest;
    if (const std::optional<Session> session = m_database->currentSession()) {
        if (const std::optional<Guest> stored = m_database->guest(session->guestId))
            guest = *stored;
    }
    return {
        {QStringLiteral("name"), guest.name},
        {QStringLiteral("age"), ItemData::toVariant(guest.age)},
        {QStringLiteral("gender"), static_cast<int>(guest.gender)},
        {QStringLiteral("weightKg"), ItemData::toVariant(guest.weightKg)},
    };
}

int GuestEditor::validate(const QString &name, const QVariant &age, int gender, const QVariant &weightKg) const
{
    Guest guest;
    return parse(guest, name, age, gender, weightKg);
}

bool GuestEditor::save(const QString &name, const QVariant &age, int gender, const QVariant &weightKg)
{
    const std::optional<Session> session = m_database->currentSession();
    if (!session)
        return false;
    Guest guest;
    if (parse(guest, name, age, gender, weightKg) != 0)
        return false;
    guest.id = session->guestId;
    if (!m_database->updateGuest(guest)) {
        qWarning("Cannot save the guest: %s", qPrintable(m_database->lastError()));
        return false;
    }
    emit guestChanged();
    return true;
}

int GuestEditor::parse(Guest &guest, const QString &name, const QVariant &age, int gender, const QVariant &weightKg)
{
    int invalid = 0;

    guest.name = name.trimmed();
    if (guest.name.isEmpty())
        invalid |= NameInvalid;

    bool ok = false;
    guest.age = ItemData::toOptionalInt(age, &ok);
    if (!ok || (guest.age && (*guest.age < minAge || *guest.age > maxAge)))
        invalid |= AgeInvalid;

    if (gender >= NotSpecified && gender <= Other)
        guest.gender = Guest::genderFromInt(gender);
    else
        invalid |= GenderInvalid;

    guest.weightKg = ItemData::toOptionalDouble(weightKg, &ok);
    if (!ok || (guest.weightKg && (*guest.weightKg < minWeightKg || *guest.weightKg > maxWeightKg)))
        invalid |= WeightInvalid;

    return invalid;
}

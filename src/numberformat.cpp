// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "numberformat.h"

#include <QStringList>

#include <algorithm>

NumberFormat::NumberFormat(QObject *parent)
    : QObject(parent)
{
}

void NumberFormat::languageChanged()
{
    ++m_revision;
    emit revisionChanged();
}

QString NumberFormat::format(double value, int maxDecimals, const QLocale &locale)
{
    QLocale plain = locale;
    plain.setNumberOptions(QLocale::OmitGroupSeparator);
    QString text = plain.toString(value, 'f', maxDecimals);

    const QString point = plain.decimalPoint();
    if (text.contains(point)) {
        while (text.endsWith(QLatin1Char('0')))
            text.chop(1);
        if (text.endsWith(point))
            text.chop(point.size());
    }
    // Rounding can leave a negative zero
    return text == QLatin1String("-0") ? QStringLiteral("0") : text;
}

QString NumberFormat::number(const QVariant &value, int maxDecimals) const
{
    if (!value.isValid() || value.isNull())
        return {};
    bool ok = false;
    const double number = value.toDouble(&ok);
    return ok ? format(number, maxDecimals) : QString();
}

QString NumberFormat::details(const QVariant &volumeMl, const QVariant &alcohol) const
{
    QStringList parts;
    if (volumeMl.isValid() && !volumeMl.isNull())
        parts << tr("%1 ml").arg(number(volumeMl, 0));
    if (alcohol.isValid() && !alcohol.isNull())
        parts << tr("%1%").arg(number(alcohol, 2));
    return parts.join(QStringLiteral(" · "));
}

QString NumberFormat::promille(double value) const
{
    QLocale plain;
    plain.setNumberOptions(QLocale::OmitGroupSeparator);
    return tr("%1 ‰").arg(plain.toString(std::max(value, 0.0), 'f', 2));
}

QString NumberFormat::date(const QDate &date) const
{
    return formatDate(date);
}

QString NumberFormat::dateTime(const QDateTime &dateTime, bool seconds) const
{
    return formatDateTime(dateTime, seconds);
}

QString NumberFormat::dateFormat(const QLocale &locale)
{
    return locale.language() == QLocale::Czech ? QStringLiteral("dd-MM-yyyy") : QStringLiteral("yyyy-MM-dd");
}

QString NumberFormat::formatDate(const QDate &date, const QLocale &locale)
{
    return date.isValid() ? date.toString(dateFormat(locale)) : QString();
}

QString NumberFormat::formatDateTime(const QDateTime &dateTime, bool seconds, const QLocale &locale)
{
    if (!dateTime.isValid())
        return {};
    return dateTime.toString(dateFormat(locale) + (seconds ? QStringLiteral(" HH:mm:ss") : QStringLiteral(" HH:mm")));
}

QString NumberFormat::countdown(qint64 milliseconds)
{
    constexpr qint64 minuteMs = 60 * 1000;
    const qint64 minutes = (std::max<qint64>(milliseconds, 0) + minuteMs - 1) / minuteMs;
    return QStringLiteral("%1:%2")
        .arg(minutes / 60, 2, 10, QLatin1Char('0'))
        .arg(minutes % 60, 2, 10, QLatin1Char('0'));
}

// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QDate>
#include <QDateTime>
#include <QLocale>
#include <QObject>
#include <QString>
#include <QVariant>
#include <QtQmlIntegration/qqmlintegration.h>

// Formatting of numbers for display and for the input fields, in the language of the application
// (the default QLocale: Czech decimal comma, English decimal point).
class NumberFormat : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Changes when the language changes, so that QML bindings that use the formatting are evaluated again
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

public:
    explicit NumberFormat(QObject *parent = nullptr);

    int revision() const { return m_revision; }
    // Called when the language (and so the number format) changed
    void languageChanged();
    // 4.7 -> "4,7" (Czech) / "4.7" (English), 500 -> "500". At most maxDecimals decimals, no needless zeros,
    // no digit grouping. Empty text for null / empty values.
    Q_INVOKABLE QString number(const QVariant &value, int maxDecimals) const;

    // "500 ml · 4,7 %" - the volume and the alcohol of an item; either part is left out when it is empty,
    // so food (no volume and no alcohol) gives an empty text.
    Q_INVOKABLE QString details(const QVariant &volumeMl, const QVariant &alcohol) const;

    // The alcohol concentration: always two decimals and the per mille sign, "0,45 ‰" (Czech) / "0.45 ‰" (English)
    Q_INVOKABLE QString promille(double value) const;

    // A time span as "HH:MM", rounded up to whole minutes (hours are not wrapped at 24 and may exceed 99); 0 only for a
    // span that is not positive
    Q_INVOKABLE static QString countdown(qint64 milliseconds);

    // Dates in the language of the application: DD-MM-YYYY in Czech, YYYY-MM-DD otherwise. The time part is HH:mm
    // (HH:mm:ss with seconds).
    Q_INVOKABLE QString date(const QDate &date) const;
    Q_INVOKABLE QString dateTime(const QDateTime &dateTime, bool seconds = false) const;
    static QString dateFormat(const QLocale &locale = QLocale());
    static QString formatDate(const QDate &date, const QLocale &locale = QLocale());
    static QString formatDateTime(const QDateTime &dateTime, bool seconds, const QLocale &locale = QLocale());

    static QString format(double value, int maxDecimals, const QLocale &locale = QLocale());

signals:
    void revisionChanged();

private:
    int m_revision = 0;
};

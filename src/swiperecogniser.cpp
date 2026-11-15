// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "swiperecogniser.h"

#include <QtMath>

SwipeRecogniser::SwipeRecogniser(QObject *parent)
    : QObject(parent)
{
}

void SwipeRecogniser::setPixelsPerCm(double pixelsPerCm)
{
    if (qFuzzyCompare(m_pixelsPerCm, pixelsPerCm))
        return;
    m_pixelsPerCm = pixelsPerCm;
    emit pixelsPerCmChanged();
}

void SwipeRecogniser::press(double x, double y, qint64 timestampMs, bool onButton)
{
    m_tracking = m_extraFingers == 0;
    m_onButton = onButton;
    m_start = m_last = QPointF(x, y);
    m_startMs = m_lastMs = timestampMs;
}

void SwipeRecogniser::move(double x, double y, qint64 timestampMs)
{
    if (!m_tracking)
        return;
    m_last = QPointF(x, y);
    m_lastMs = timestampMs;
}

bool SwipeRecogniser::release(double x, double y, qint64 timestampMs)
{
    if (!m_tracking)
        return false;
    move(x, y, timestampMs);
    m_tracking = false;

    if (m_onButton || m_pixelsPerCm <= 0)
        return false;

    // The y axis points down: a swipe down has a positive dy
    const double dx = m_last.x() - m_start.x();
    const double dy = m_last.y() - m_start.y();
    if (dy < minLengthCm * m_pixelsPerCm)
        return false;
    if (qAbs(dx) > dy * qTan(qDegreesToRadians(maxAngleDegrees)))
        return false;

    const qint64 duration = m_lastMs - m_startMs;
    return duration >= 0 && duration <= maxDurationMs;
}

void SwipeRecogniser::cancel()
{
    m_tracking = false;
}

void SwipeRecogniser::extraFingerPressed()
{
    ++m_extraFingers;
    m_tracking = false;
}

void SwipeRecogniser::extraFingerReleased()
{
    if (m_extraFingers > 0)
        --m_extraFingers;
}

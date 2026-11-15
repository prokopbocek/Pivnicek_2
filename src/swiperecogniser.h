// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QObject>
#include <QPointF>
#include <QtQmlIntegration/qqmlintegration.h>

// Recognises the swipe down of the beer check (SPEC.MD 3.8 rule 4, question Q12). It knows nothing about the screen:
// it is fed with the touch points (in pixels) and their timestamps (in milliseconds), and tells when the finger is
// lifted whether the touch was the gesture. The thresholds are constants.
class SwipeRecogniser : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // Pixels per centimetre of the screen (as the touch points are measured); the distances are given in cm
    Q_PROPERTY(double pixelsPerCm READ pixelsPerCm WRITE setPixelsPerCm NOTIFY pixelsPerCmChanged FINAL)

public:
    // The finger must move down by at least this much ...
    static constexpr double minLengthCm = 1.5;
    // ... within this angle from the vertical (to either side) ...
    static constexpr double maxAngleDegrees = 30.0;
    // ... and within this time (a slow, hesitant movement is not a stroke of a pen)
    static constexpr qint64 maxDurationMs = 2000;

    explicit SwipeRecogniser(QObject *parent = nullptr);

    double pixelsPerCm() const { return m_pixelsPerCm; }
    void setPixelsPerCm(double pixelsPerCm);

    // True between press() and release() / cancel()
    bool isTracking() const { return m_tracking; }

    // The finger went down. A touch that starts on a button (onButton) is never a swipe: it is the button's.
    // A press while another touch is tracked starts over; a press while an extra finger is down is not tracked.
    Q_INVOKABLE void press(double x, double y, qint64 timestampMs, bool onButton);
    // The finger moved
    Q_INVOKABLE void move(double x, double y, qint64 timestampMs);
    // The finger was lifted at the given point. Returns true when the whole touch was the swipe down.
    Q_INVOKABLE bool release(double x, double y, qint64 timestampMs);
    // The touch was taken away (e.g. by the system): nothing is recognised
    Q_INVOKABLE void cancel();
    // Another finger touched the screen while the first one may be drawing: a gesture with more fingers is never the
    // swipe, so the touch is cancelled, and no swipe is recognised until all the other fingers are lifted
    Q_INVOKABLE void extraFingerPressed();
    Q_INVOKABLE void extraFingerReleased();
    int extraFingers() const { return m_extraFingers; }

signals:
    void pixelsPerCmChanged();

private:
    double m_pixelsPerCm = 0;
    bool m_tracking = false;
    bool m_onButton = false;
    int m_extraFingers = 0;
    QPointF m_start;
    qint64 m_startMs = 0;
    QPointF m_last;
    qint64 m_lastMs = 0;
};

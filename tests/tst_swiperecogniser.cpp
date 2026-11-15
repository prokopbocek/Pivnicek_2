// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#include "swiperecogniser.h"

#include <QtMath>
#include <QtTest>

namespace {

constexpr double pixelsPerCm = 60.0; // about 150 dpi

} // namespace

class TstSwipeRecogniser : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_recogniser = new SwipeRecogniser(this);
        m_recogniser->setPixelsPerCm(pixelsPerCm);
    }

    void cleanup() { delete m_recogniser; }

    void swipeDownIsRecognised()
    {
        QVERIFY(touch(200, 300, 200, 300 + 2.0 * pixelsPerCm, 250));
    }

    void exactlyTheMinimumLengthCounts()
    {
        QVERIFY(touch(200, 300, 200, 300 + SwipeRecogniser::minLengthCm * pixelsPerCm, 250));
    }

    void tooShortIsNothing()
    {
        QVERIFY(!touch(200, 300, 200, 300 + 1.4 * pixelsPerCm, 250));
        QVERIFY(!touch(200, 300, 200, 300, 250)); // a tap
        QVERIFY(!touch(200, 300, 200, 305, 800)); // a long press
    }

    void swipeUpIsNothing()
    {
        QVERIFY(!touch(200, 600, 200, 600 - 3.0 * pixelsPerCm, 250));
    }

    void swipeLeftAndRightAreNothing()
    {
        QVERIFY(!touch(300, 300, 300 - 3.0 * pixelsPerCm, 300, 250));
        QVERIFY(!touch(100, 300, 100 + 3.0 * pixelsPerCm, 300, 250));
    }

    void slightlyOffVerticalIsRecognisedUpToThirtyDegrees()
    {
        const double length = 2.0 * pixelsPerCm;
        const double inside = length * qTan(qDegreesToRadians(SwipeRecogniser::maxAngleDegrees - 2));
        const double outside = length * qTan(qDegreesToRadians(SwipeRecogniser::maxAngleDegrees + 2));
        QVERIFY(touch(200, 300, 200 + inside, 300 + length, 250));
        QVERIFY(touch(200, 300, 200 - inside, 300 + length, 250));
        QVERIFY(!touch(200, 300, 200 + outside, 300 + length, 250));
        QVERIFY(!touch(200, 300, 200 - outside, 300 + length, 250));
    }

    void diagonalIsNothing()
    {
        const double d = 3.0 * pixelsPerCm;
        QVERIFY(!touch(100, 300, 100 + d, 300 + d, 250)); // 45 degrees
    }

    void slowIsNothing()
    {
        const double length = 2.0 * pixelsPerCm;
        QVERIFY(touch(200, 300, 200, 300 + length, SwipeRecogniser::maxDurationMs));
        QVERIFY(!touch(200, 300, 200, 300 + length, SwipeRecogniser::maxDurationMs + 1));
        // slow and diagonal
        QVERIFY(!touch(100, 300, 100 + length, 300 + length, 4000));
    }

    void startingOnAButtonIsNothing()
    {
        QVERIFY(!touch(200, 300, 200, 300 + 3.0 * pixelsPerCm, 250, true));
        // the next touch is not affected
        QVERIFY(touch(200, 300, 200, 300 + 3.0 * pixelsPerCm, 250, false));
    }

    void theEndOfTheTouchDecides()
    {
        // down 3 cm, then back up to 1 cm: the finger is lifted too close to the start
        m_recogniser->press(200, 300, 0, false);
        m_recogniser->move(200, 300 + 3 * pixelsPerCm, 200);
        QVERIFY(!m_recogniser->release(200, 300 + pixelsPerCm, 400));
    }

    void releaseWithoutPressIsNothing()
    {
        QVERIFY(!m_recogniser->release(200, 500, 100));
        QVERIFY(!m_recogniser->isTracking());
    }

    void aTouchIsRecognisedOnlyOnce()
    {
        QVERIFY(touch(200, 300, 200, 300 + 2.0 * pixelsPerCm, 250));
        QVERIFY(!m_recogniser->isTracking());
        QVERIFY(!m_recogniser->release(200, 300 + 2.0 * pixelsPerCm, 300)); // a second release
    }

    void cancelledTouchIsNothing()
    {
        m_recogniser->press(200, 300, 0, false);
        QVERIFY(m_recogniser->isTracking());
        m_recogniser->cancel();
        QVERIFY(!m_recogniser->isTracking());
        QVERIFY(!m_recogniser->release(200, 300 + 3 * pixelsPerCm, 200));
    }

    void aNewPressStartsOver()
    {
        m_recogniser->press(10, 10, 0, true); // a button touch that never ended
        QVERIFY(touch(200, 300, 200, 300 + 2.0 * pixelsPerCm, 250));
    }

    void aSecondFingerDuringTheSwipeCancelsIt()
    {
        m_recogniser->press(200, 300, 1000, false);
        m_recogniser->move(200, 300 + pixelsPerCm, 1100);
        m_recogniser->extraFingerPressed();
        QVERIFY(!m_recogniser->isTracking());
        m_recogniser->move(200, 300 + 2.0 * pixelsPerCm, 1200);
        QVERIFY(!m_recogniser->release(200, 300 + 2.0 * pixelsPerCm, 1250));
    }

    void aSecondFingerLiftedBeforeTheFirstDoesNotRevive()
    {
        m_recogniser->press(200, 300, 1000, false);
        m_recogniser->extraFingerPressed();
        m_recogniser->extraFingerReleased();
        m_recogniser->move(200, 300 + 2.0 * pixelsPerCm, 1200);
        QVERIFY(!m_recogniser->release(200, 300 + 2.0 * pixelsPerCm, 1250));
    }

    void aTouchStartedWhileAnotherFingerIsDownIsNothing()
    {
        m_recogniser->extraFingerPressed();
        QVERIFY(!touch(200, 300, 200, 300 + 2.0 * pixelsPerCm, 250));
        QCOMPARE(m_recogniser->extraFingers(), 1);
    }

    void swipeWorksAgainWhenAllTheFingersAreLifted()
    {
        m_recogniser->press(200, 300, 1000, false);
        m_recogniser->extraFingerPressed();
        m_recogniser->release(200, 300 + 2.0 * pixelsPerCm, 1250);
        m_recogniser->extraFingerReleased();
        QCOMPARE(m_recogniser->extraFingers(), 0);
        QVERIFY(touch(200, 300, 200, 300 + 2.0 * pixelsPerCm, 250));
    }

    void releasingAnUnknownExtraFingerIsHarmless()
    {
        m_recogniser->extraFingerReleased();
        QCOMPARE(m_recogniser->extraFingers(), 0);
        QVERIFY(touch(200, 300, 200, 300 + 2.0 * pixelsPerCm, 250));
    }

    void withoutADensityNothingIsRecognised()
    {
        m_recogniser->setPixelsPerCm(0);
        QVERIFY(!touch(200, 300, 200, 900, 250));
    }

    void theDistanceFollowsTheDensity()
    {
        const double length = 1.6 * 100; // 1.6 cm at 100 px/cm ...
        m_recogniser->setPixelsPerCm(100);
        QVERIFY(touch(200, 300, 200, 300 + length, 250));
        m_recogniser->setPixelsPerCm(120); // ... is only 1.33 cm at 120 px/cm
        QVERIFY(!touch(200, 300, 200, 300 + length, 250));
    }

private:
    // A touch from (x0, y0) to (x1, y1) in the given time, with a few points on the way
    bool touch(double x0, double y0, double x1, double y1, qint64 durationMs, bool onButton = false)
    {
        m_recogniser->press(x0, y0, 1000, onButton);
        for (int i = 1; i <= 4; ++i) {
            const double t = i / 5.0;
            m_recogniser->move(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, 1000 + qint64(durationMs * t));
        }
        return m_recogniser->release(x1, y1, 1000 + durationMs);
    }

    SwipeRecogniser *m_recogniser = nullptr;
};

QTEST_GUILESS_MAIN(TstSwipeRecogniser)
#include "tst_swiperecogniser.moc"

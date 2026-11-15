// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

// The tally marks of the beer check (SPEC.MD 3.8 rule 3): which of the five hand-drawn shapes
// (resources/marks/mark1..5.svg) a mark has, and how long a mark is on the screen.
class BeerMarks : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int shapeCount READ shapeCount CONSTANT FINAL)

public:
    static constexpr int kShapeCount = 5;
    // A mark is about 2 cm long on the screen
    static constexpr double kMarkLengthMm = 20.0;

    explicit BeerMarks(QObject *parent = nullptr);

    int shapeCount() const { return kShapeCount; }

    // The shape (0 .. shapeCount - 1) of the mark with the given index (0 = the first mark) of the check. It looks
    // random but is a pure function of the check and the index, so the picture is the same after a restart; two
    // neighbouring marks never have the same shape.
    Q_INVOKABLE static int shape(qint64 checkId, int index);

    // The length of a mark in pixels of the QML coordinate system: 20 mm at the given Screen.pixelDensity. Qt reports
    // that density per device-independent pixel (physical pixels per mm divided by the device pixel ratio: 6.29 on a
    // 420 dpi screen with a ratio of 2.625), so no further division by the ratio is needed. Zero when the density is
    // not known.
    Q_INVOKABLE static double markLength(double pixelDensity);
};

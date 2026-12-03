// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

// The tally marks of the beer check (SPEC.MD 3.8 rule 3): which of the five hand-drawn shapes of the set of its category
// (resources/marks/mark<n>.svg bars for beer, wine<n>.svg letters V for wine, drink<n>.svg little men for drinks) a mark has,
// and how long a mark is on the screen. A "mark" as a whole number is `set * kShapeCount + shape`.
class BeerMarks : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int shapeCount READ shapeCount CONSTANT FINAL)

public:
    static constexpr int kShapeCount = 5;
    // The sets of marks: the bars of beer, the V of wine, the little men of drinks (a category without a set of its own has bars)
    static constexpr int kBars = 0;
    static constexpr int kVees = 1;
    static constexpr int kMen = 2;
    static constexpr int kSetCount = 3;
    // A mark is about 2 cm long on the screen
    static constexpr double kMarkLengthMm = 20.0;

    explicit BeerMarks(QObject *parent = nullptr);

    int shapeCount() const { return kShapeCount; }

    // The shape (0 .. shapeCount - 1) of the mark with the given index (0 = the first mark) of the entry with the given seed
    // (its id). It looks random but is a pure function of the seed and the index, so the picture is the same after a
    // restart and does not change when other entries change; two neighbouring marks never have the same shape.
    Q_INVOKABLE static int shape(qint64 seed, int index);

    // The set of marks (kBars, kVees, kMen) of an ItemCategory value
    Q_INVOKABLE static int markSet(int category);
    // The mark (set * shapeCount + shape) with the given index of an entry of the category with the given seed
    Q_INVOKABLE static int mark(int category, qint64 seed, int index);
    // The marks of a check: for every entry (its category, its id as the seed and its counter, in the order of the entries) as many
    // marks as its counter says. The marks are ordered by the time of their addition over the whole check: the times of an
    // entry are the addition records of the entry, oldest first, and the n-th mark of the entry belongs to the n-th record. A
    // mark without a record (an entry of an older version, or no times at all) comes before the marks that have one; marks of
    // the same time stay in the order of the entries.
    static QList<int> marks(const QList<int> &categories, const QList<qint64> &seeds, const QList<int> &counts,
                            const QList<QList<qint64>> &times = {});
    // The picture (a qrc URL) of a mark and the ratio of its width to its height (the bars are narrow, the V and the man wider)
    Q_INVOKABLE static QString source(int mark);
    Q_INVOKABLE static double aspect(int mark);

    // The length of a mark in pixels of the QML coordinate system: 20 mm at the given Screen.pixelDensity. Qt reports
    // that density per device-independent pixel (physical pixels per mm divided by the device pixel ratio: 6.29 on a
    // 420 dpi screen with a ratio of 2.625), so no further division by the ratio is needed. Zero when the density is
    // not known.
    Q_INVOKABLE static double markLength(double pixelDensity);
};

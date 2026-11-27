#include <QtTest>
#include <cmath>

#include "ColorMap.h"

class TstColorMap : public QObject {
    Q_OBJECT
private slots:
    void endpointsMatchStops()
    {
        ColorMap cm({{0.0, QColor(10, 20, 30)}, {1.0, QColor(200, 210, 220)}});
        QCOMPARE(cm.color(0.0), qRgb(10, 20, 30));
        QCOMPARE(cm.color(1.0), qRgb(200, 210, 220));
    }

    void midpointIsInterpolated()
    {
        ColorMap cm({{0.0, Qt::black}, {1.0, Qt::white}});
        const int g = qGray(cm.color(0.5));
        QVERIFY2(std::abs(g - 128) <= 1, qPrintable(QString("gray = %1").arg(g)));
    }

    void outOfRangeIsClamped()
    {
        ColorMap cm;
        QCOMPARE(cm.color(-5.0), cm.color(0.0));
        QCOMPARE(cm.color(7.0),  cm.color(1.0));
    }

    void nanMapsToLowEnd()
    {
        ColorMap cm;
        QCOMPARE(cm.color(std::nan("")), cm.color(0.0));
    }

    void tooFewStopsKeepsPreviousTable()
    {
        ColorMap cm({{0.0, Qt::black}, {1.0, Qt::white}});
        cm.setStops({});
        cm.setStops({{0.5, Qt::red}});
        QCOMPARE(cm.color(0.0), qRgb(0, 0, 0));
        QCOMPARE(cm.color(1.0), qRgb(255, 255, 255));
    }

    void duplicateStopPositionsDoNotBreak()
    {
        ColorMap cm({{0.0, Qt::black}, {0.5, Qt::red}, {0.5, Qt::blue}, {1.0, Qt::white}});
        QCOMPARE(cm.color(0.0), qRgb(0, 0, 0));
        QCOMPARE(cm.color(1.0), qRgb(255, 255, 255));
    }

    void unsortedStopsAreSorted()
    {
        ColorMap cm({{1.0, Qt::white}, {0.0, Qt::black}});
        QCOMPARE(cm.color(0.0), qRgb(0, 0, 0));
        QCOMPARE(cm.color(1.0), qRgb(255, 255, 255));
    }

    void infernoLuminanceIsMonotonic()
    {
        const ColorMap cm = ColorMap::inferno();
        int prev = -1;
        for (int i = 0; i < ColorMap::kSize; ++i) {
            const int l = qGray(cm.color(double(i) / (ColorMap::kSize - 1)));
            QVERIFY2(l >= prev - 1, qPrintable(QString("luminance drops at %1: %2 -> %3").arg(i).arg(prev).arg(l)));
            prev = l;
        }
        QVERIFY(qGray(cm.color(1.0)) > qGray(cm.color(0.0)) + 200);
    }
};

QTEST_MAIN(TstColorMap)
#include "tst_colormap.moc"

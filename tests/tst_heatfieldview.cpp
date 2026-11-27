#include <QtTest>
#include <QMouseEvent>

#include "HeatFieldView.h"

// Geometry used by these tests: widget 280x200, the colour bar reserves 80 px on the
// right, so the field area is 200x200. A 10x10 field then maps to 20x20 px per cell,
// starting at (0, 0).
namespace {
constexpr int kWidgetW = 280;
constexpr int kWidgetH = 200;
constexpr int kCellPx  = 20;

QPoint cellCenter(int cx, int cy) { return {cx * kCellPx + kCellPx / 2, cy * kCellPx + kCellPx / 2}; }

std::vector<double> filled(int w, int h, double v) { return std::vector<double>(size_t(w) * h, v); }
}

class TstHeatFieldView : public QObject {
    Q_OBJECT

    HeatFieldView* m_view = nullptr;

    QImage snapshot() { return m_view->grab().toImage(); }
    QRgb pixel(const QPoint& p) { return snapshot().pixel(p) & 0xFFFFFF; }
    static QRgb rgb(QRgb c) { return c & 0xFFFFFF; }

    void sendMouseMove(const QPoint& p)
    {
        QMouseEvent ev(QEvent::MouseMove, QPointF(p), QPointF(m_view->mapToGlobal(p)),
                       Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(m_view, &ev);
    }

private slots:
    void init()
    {
        m_view = new HeatFieldView;
        m_view->resize(kWidgetW, kWidgetH);
        m_view->setColorMap(ColorMap::inferno());
        m_view->setRange(0.0, 100.0);
        m_view->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_view));
    }

    void cleanup()
    {
        delete m_view;
        m_view = nullptr;
    }

    void colorsFollowTemperature()
    {
        auto t = filled(10, 10, 0.0);
        t[1] = 100.0;   // cell (1, 0)
        t[2] = 50.0;    // cell (2, 0)
        m_view->setField(10, 10, t);

        const ColorMap cm = ColorMap::inferno();
        QCOMPARE(pixel(cellCenter(0, 0)), rgb(cm.color(0.0)));
        QCOMPARE(pixel(cellCenter(1, 0)), rgb(cm.color(1.0)));
        QCOMPARE(pixel(cellCenter(2, 0)), rgb(cm.color(0.5)));
    }

    void invalidSizeIsIgnored()
    {
        m_view->setField(10, 10, filled(10, 10, 0.0));
        const QRgb before = pixel(cellCenter(5, 5));

        m_view->setField(10, 10, filled(9, 10, 100.0));  // wrong element count
        QCOMPARE(pixel(cellCenter(5, 5)), before);
    }

    void setRangeRecolorsWithoutNewField()
    {
        m_view->setField(10, 10, filled(10, 10, 50.0));
        const ColorMap cm = ColorMap::inferno();
        QCOMPARE(pixel(cellCenter(5, 5)), rgb(cm.color(0.5)));

        m_view->setRange(50.0, 150.0);   // no setField afterwards
        QCOMPARE(pixel(cellCenter(5, 5)), rgb(cm.color(0.0)));
    }

    void materialsUseFixedColors()
    {
        const int w = 10, h = 10;
        std::vector<double> k(size_t(w) * h, 1.0), invC(size_t(w) * h, 1.0);
        k[0]    = 0.0;   // (0, 0) insulator
        invC[1] = 0.0;   // (1, 0) drain
        m_view->setMaterials(w, h, k, invC);
        m_view->setField(w, h, filled(w, h, 100.0));

        QCOMPARE(pixel(cellCenter(0, 0)), rgb(qRgb(128, 128, 128)));
        QCOMPARE(pixel(cellCenter(1, 0)), rgb(qRgb(0, 200, 230)));
        QCOMPARE(pixel(cellCenter(2, 0)), rgb(ColorMap::inferno().color(1.0)));
    }

    void clearRemovesField()
    {
        const QRgb background = rgb(m_view->palette().color(QPalette::Window).rgb());
        m_view->setField(10, 10, filled(10, 10, 100.0));
        QVERIFY(pixel(cellCenter(5, 5)) != background);

        m_view->clear();
        QCOMPARE(pixel(cellCenter(5, 5)), background);
    }

    void aspectRatioIsPreserved()
    {
        // 20x10 field in a 200x200 area -> 200x100, centred vertically (y = 50..149)
        const QRgb background = rgb(m_view->palette().color(QPalette::Window).rgb());
        m_view->setField(20, 10, filled(20, 10, 100.0));

        QCOMPARE(pixel({100, 25}),  background);
        QCOMPARE(pixel({100, 175}), background);
        QCOMPARE(pixel({100, 100}), rgb(ColorMap::inferno().color(1.0)));
    }

    void hoverLabelAppearsAndDisappears()
    {
        m_view->setField(10, 10, filled(10, 10, 0.0));
        const QImage plain = snapshot();

        sendMouseMove(cellCenter(2, 2));
        const QImage hovered = snapshot();
        QVERIFY2(hovered != plain, "hover label / cell outline not drawn");

        QEvent leave(QEvent::Leave);
        QCoreApplication::sendEvent(m_view, &leave);
        QCOMPARE(snapshot(), plain);
    }

    void hoverLabelUpdatesWithNewFrame()
    {
        m_view->setField(10, 10, filled(10, 10, 10.0));
        sendMouseMove(cellCenter(2, 2));
        const QImage first = snapshot();

        // Same cell under the cursor, new temperature -> label must change
        auto t = filled(10, 10, 10.0);
        t[2 * 10 + 2] = 77.0;
        m_view->setField(10, 10, t);
        QVERIFY(snapshot() != first);
    }

    void hoverOutsideFieldDrawsNothing()
    {
        m_view->setField(10, 10, filled(10, 10, 0.0));
        const QImage plain = snapshot();
        sendMouseMove({kWidgetW - 5, kWidgetH / 2});   // over the colour bar area
        QCOMPARE(snapshot(), plain);
    }
};

QTEST_MAIN(TstHeatFieldView)
#include "tst_heatfieldview.moc"

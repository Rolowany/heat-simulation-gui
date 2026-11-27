#pragma once
#include <QWidget>
#include <QImage>
#include <QPoint>
#include <QRect>
#include <cstdint>
#include <vector>
#include "ColorMap.h"

class QMouseEvent;
class QPaintEvent;
class QPainter;

class HeatFieldView : public QWidget {
    Q_OBJECT
public:
    enum class CellType : std::uint8_t { Normal, Insulator, Drain };

    explicit HeatFieldView(QWidget* parent = nullptr);

    void setColorMap(const ColorMap& map);

    // Derives cell types from material data: invC == 0 -> drain, k == 0 -> insulator.
    // Such cells are drawn in fixed colors instead of by temperature.
    void setMaterials(int w, int h,
                      const std::vector<double>& k,
                      const std::vector<double>& invC);

public slots:
    void setField(int w, int h, std::vector<double> temps);
    void setRange(double tmin, double tmax);
    void clear();

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void rebuildImage();
    int  cellIndexAt(const QPoint& pos, int* cx = nullptr, int* cy = nullptr) const;
    QRect cellRect(int cx, int cy) const;
    void drawHoverLabel(QPainter& p) const;
    QRect fieldRect() const;
    QRect colorBarRect() const;
    void drawColorBar(QPainter& p, const QRect& r) const;

    static constexpr int  kBarWidth  = 16;
    static constexpr int  kBarMargin = 80;  // space on the right for the bar + labels
    static constexpr QRgb kInsulatorColor = qRgb(128, 128, 128);
    static constexpr QRgb kDrainColor     = qRgb(0, 200, 230);

    int m_w = 0;
    int m_h = 0;
    std::vector<double>   m_temps;
    std::vector<CellType> m_cells;
    QImage   m_image;
    ColorMap m_colorMap;
    double   m_minT = 0.0;
    double   m_maxT = 100.0;

    QPoint m_lastMousePos;         // Ostatnia pozycja kursora
    bool   m_isMouseInside = false; // Czy kursor jest na widżecie
};

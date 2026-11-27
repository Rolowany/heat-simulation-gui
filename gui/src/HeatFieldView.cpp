#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>
#include <algorithm>
#include <cmath>

#include "HeatFieldView.h"

#include <iostream>

HeatFieldView::HeatFieldView(QWidget* parent) : QWidget(parent)
{
    setMouseTracking(true);
}

void HeatFieldView::setColorMap(const ColorMap& map)
{
    m_colorMap = map;
    rebuildImage();
    update();
}

void HeatFieldView::setMaterials(int w, int h,
                                 const std::vector<double>& k,
                                 const std::vector<double>& invC)
{
    const size_t n = (w > 0 && h > 0) ? size_t(w) * size_t(h) : 0;
    if (n == 0 || k.size() != n || invC.size() != n) {
        m_cells.clear();
    } else {
        m_cells.resize(n);
        for (size_t i = 0; i < n; ++i) {
            if (invC[i] == 0.0)   m_cells[i] = CellType::Drain;
            else if (k[i] == 0.0) m_cells[i] = CellType::Insulator;
            else                  m_cells[i] = CellType::Normal;
        }
    }
    rebuildImage();
    update();
}

void HeatFieldView::setField(int w, int h, std::vector<double> temps)
{
    if (w <= 0 || h <= 0 || temps.size() != size_t(w) * size_t(h)) return;

    m_w = w;
    m_h = h;
    m_temps = std::move(temps);
    rebuildImage();
    update();
}

void HeatFieldView::setRange(double minT, double maxT)
{
    m_minT = minT;
    m_maxT = maxT;
    rebuildImage();
    update();
}

void HeatFieldView::clear()
{
    m_w = 0;
    m_h = 0;
    m_temps.clear();
    m_cells.clear();
    m_image = QImage();
    QToolTip::hideText();
    update();
}

// Jedyne miejsce, które koloruje piksele
void HeatFieldView::rebuildImage()
{
    if (m_w <= 0 || m_h <= 0 || m_temps.size() != size_t(m_w) * size_t(m_h)) {
        m_image = QImage();
        return;
    }

    if (m_image.width() != m_w || m_image.height() != m_h) {
        m_image = QImage(m_w, m_h, QImage::Format_RGB32);
    }

    const double range    = m_maxT - m_minT;
    const double invRange = range > 1e-9 ? 1.0 / range : 0.0;
    const bool   hasCells = m_cells.size() == m_temps.size();

    for (int y = 0; y < m_h; ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(m_image.scanLine(y));
        const size_t row = size_t(y) * size_t(m_w);

        for (int x = 0; x < m_w; ++x) {
            const size_t i = row + size_t(x);
            if (hasCells) {
                if (m_cells[i] == CellType::Insulator) { line[x] = kInsulatorColor; continue; }
                if (m_cells[i] == CellType::Drain)     { line[x] = kDrainColor;     continue; }
            }
            line[x] = m_colorMap.color((m_temps[i] - m_minT) * invRange);
        }
    }
}

QRect HeatFieldView::fieldRect() const
{
    const QRect avail = rect().adjusted(0, 0, -kBarMargin, 0);
    if (m_w <= 0 || m_h <= 0 || avail.width() <= 0 || avail.height() <= 0) return avail;

    const double scale = std::min(double(avail.width()) / m_w, double(avail.height()) / m_h);
    const int fw = std::max(1, int(m_w * scale));
    const int fh = std::max(1, int(m_h * scale));
    return QRect(avail.left() + (avail.width() - fw) / 2,
                 avail.top() + (avail.height() - fh) / 2,
                 fw, fh);
}

QRect HeatFieldView::colorBarRect() const
{
    const int pad = fontMetrics().height();
    return QRect(width() - kBarMargin + 8, pad, kBarWidth, height() - 2 * pad);
}

void HeatFieldView::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);

    if (!m_image.isNull()) {
        painter.drawImage(fieldRect(), m_image);
    }
    drawColorBar(painter, colorBarRect());
    drawHoverLabel(painter);
}

void HeatFieldView::drawColorBar(QPainter& p, const QRect& r) const
{
    if (r.height() <= 10) return;

    // Pasek gradientu: góra = gorąco, dół = zimno
    QImage bar(1, ColorMap::kSize, QImage::Format_RGB32);
    for (int i = 0; i < ColorMap::kSize; ++i) {
        bar.setPixel(0, ColorMap::kSize - 1 - i, m_colorMap.color(double(i) / (ColorMap::kSize - 1)));
    }
    p.drawImage(r, bar);

    p.setPen(palette().color(QPalette::WindowText));
    p.setBrush(Qt::NoBrush);
    p.drawRect(r.adjusted(0, 0, -1, -1));

    const QFontMetrics fm = fontMetrics();
    const int precision = (m_maxT - m_minT) < 10.0 ? 1 : 0;
    constexpr int kTicks = 5;
    for (int i = 0; i < kTicks; ++i) {
        const double f = double(i) / (kTicks - 1);
        const int y = r.bottom() - int(std::lround(f * (r.height() - 1)));
        const double value = m_minT + f * (m_maxT - m_minT);

        p.drawLine(r.right() + 1, y, r.right() + 4, y);
        p.drawText(r.right() + 7, y + fm.ascent() / 2 - 1,
                   QString::number(value, 'f', precision) + " K");
    }
}

void HeatFieldView::mouseMoveEvent(QMouseEvent* event)
{
    m_lastMousePos = event->position().toPoint();
    m_isMouseInside = true;
    update();
}

void HeatFieldView::leaveEvent(QEvent* event)
{
    Q_UNUSED(event);
    m_isMouseInside = false;
    update();
}

int HeatFieldView::cellIndexAt(const QPoint& pos, int* cx, int* cy) const
{
    const QRect fr = fieldRect();
    if (m_w <= 0 || m_h <= 0 || m_temps.empty()
        || fr.width() <= 0 || fr.height() <= 0 || !fr.contains(pos)) {
        return -1;
        }

    const int x = std::clamp((pos.x() - fr.left()) * m_w / fr.width(),  0, m_w - 1);
    const int y = std::clamp((pos.y() - fr.top())  * m_h / fr.height(), 0, m_h - 1);
    if (cx) *cx = x;
    if (cy) *cy = y;
    return y * m_w + x;
}

QRect HeatFieldView::cellRect(int cx, int cy) const
{
    const QRect fr = fieldRect();
    const int x0 = fr.left() + cx       * fr.width()  / m_w;
    const int x1 = fr.left() + (cx + 1) * fr.width()  / m_w;
    const int y0 = fr.top()  + cy       * fr.height() / m_h;
    const int y1 = fr.top()  + (cy + 1) * fr.height() / m_h;
    return QRect(QPoint(x0, y0), QPoint(x1 - 1, y1 - 1));
}

void HeatFieldView::drawHoverLabel(QPainter& p) const
{
      if (!m_isMouseInside) return;

      int cx = 0, cy = 0;
      const int i = cellIndexAt(m_lastMousePos, &cx, &cy);
      if (i < 0) return;

      // Text
      QString text = QString("X: %1, Y: %2\nTemp: %3 K")
                         .arg(cx)
                         .arg(cy)
                         .arg(m_temps[size_t(i)], 0, 'f', 2);
      if (m_cells.size() == m_temps.size()) {
          if (m_cells[size_t(i)] == CellType::Insulator)  text += "\nIzolator";
          else if (m_cells[size_t(i)] == CellType::Drain) text += "\nOdpływ ciepła";
      }

      p.save();
      p.setRenderHint(QPainter::Antialiasing);

      // 1. Outline the hovered cell
      p.setPen(QPen(Qt::white, 1));
      p.setBrush(Qt::NoBrush);
      p.drawRect(cellRect(cx, cy));

      // 2. Measure the label (boundingRect handles '\n')
      const QFontMetrics fm = fontMetrics();
      constexpr int kPad    = 6;
      constexpr int kOffset = 16;   // distance from the cursor
      const QRect textRect = fm.boundingRect(QRect(), Qt::AlignLeft, text);
      QRect box(0, 0, textRect.width() + 2 * kPad, textRect.height() + 2 * kPad);

      // 3. Place it bottom-right of the cursor; flip if it would leave the widget
      QPoint topLeft = m_lastMousePos + QPoint(kOffset, kOffset);
      if (topLeft.x() + box.width()  > width())  topLeft.rx() = m_lastMousePos.x() - kOffset - box.width();
      if (topLeft.y() + box.height() > height()) topLeft.ry() = m_lastMousePos.y() - kOffset - box.height();
      topLeft.rx() = std::max(0, topLeft.x());
      topLeft.ry() = std::max(0, topLeft.y());
      box.moveTopLeft(topLeft);

      // 4. Background + text, in the system tooltip colors
      QColor bg = palette().color(QPalette::ToolTipBase);
      bg.setAlpha(230);
      p.setPen(palette().color(QPalette::ToolTipText));
      p.setBrush(bg);
      p.drawRoundedRect(box, 4, 4);
      p.drawText(box.adjusted(kPad, kPad, -kPad, -kPad), Qt::AlignLeft | Qt::AlignTop, text);

      p.restore();
}

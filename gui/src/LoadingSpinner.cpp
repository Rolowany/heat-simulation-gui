#include <QWidget>

#include "LoadingSpinner.h"

LoadingSpinner::LoadingSpinner(QWidget *parent) : QWidget(parent) {
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        m_angle = (m_angle + 30) % 360;
        update();
    });
}

void LoadingSpinner::start() {
    m_angle = 0;
    show();
    m_timer->start(80); // Obrót co 80 ms
}

void LoadingSpinner::stop() {
    m_timer->stop();
    hide();
}

void LoadingSpinner::paintEvent(QPaintEvent *){
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    int side = qMin(width(), height());
    painter.translate(width() / 2, height() / 2);
    painter.scale(side / 100.0, side / 100.0);

    painter.rotate(m_angle);

    for (int i = 0; i < 12; ++i) {
        painter.rotate(30);
        int alpha = static_cast<int>(255.0 * (i + 1) / 12.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 255, 255, alpha));
        painter.drawRoundedRect(-3, -40, 6, 12, 3, 3);
    }
}

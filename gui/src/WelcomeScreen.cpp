#include "WelcomeScreen.h"

#include <QKeyEvent>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPushButton>
#include <QRadialGradient>
#include <QTimer>
#include <QVBoxLayout>

#include <array>
#include <cmath>

namespace {

// Ruchome "źródło ciepła" poruszające się po krzywej Lissajous.
struct HeatSource {
    double cx, cy;     // środek toru (0..1)
    double ax, ay;     // amplituda ruchu
    double fx, fy;     // częstotliwości
    double phase;
    double radius;     // względny promień plamy
    double strength;
};

constexpr std::array<HeatSource, 5> kSources{{
    {0.25, 0.35, 0.18, 0.20, 0.13, 0.17, 0.0, 0.22, 1.00},
    {0.75, 0.60, 0.20, 0.22, 0.11, 0.09, 1.7, 0.26, 0.90},
    {0.50, 0.50, 0.30, 0.25, 0.07, 0.12, 3.1, 0.18, 0.70},
    {0.15, 0.80, 0.12, 0.10, 0.19, 0.15, 4.4, 0.15, 0.60},
    {0.85, 0.20, 0.10, 0.12, 0.16, 0.21, 5.2, 0.16, 0.65},
}};

const char* kPrimaryButtonStyle = R"(
    QPushButton {
        color: #1a0b2e;
        background-color: #fca50a;
        border: none;
        border-radius: 8px;
        padding: 12px 36px;
        font-size: 16px;
        font-weight: 600;
    }
    QPushButton:hover   { background-color: #f6d746; }
    QPushButton:pressed { background-color: #dd513a; color: white; }
    QPushButton:focus   { outline: none; }
)";

const char* kSecondaryButtonStyle = R"(
    QPushButton {
        color: rgba(255, 255, 255, 220);
        background-color: rgba(255, 255, 255, 25);
        border: 1px solid rgba(255, 255, 255, 90);
        border-radius: 8px;
        padding: 12px 36px;
        font-size: 16px;
    }
    QPushButton:hover   { background-color: rgba(255, 255, 255, 50); }
    QPushButton:pressed { background-color: rgba(255, 255, 255, 80); }
    QPushButton:focus   { outline: none; }
)";

} // namespace

WelcomeScreen::WelcomeScreen(QWidget* parent)
    : QWidget(parent)
    , m_field(kFieldW, kFieldH, QImage::Format_RGB32)
{
    setFocusPolicy(Qt::StrongFocus);

    // --- Teksty ---
    auto* title = new QLabel("Symulacja przewodnictwa cieplnego", this);
    title->setAlignment(Qt::AlignCenter);
    title->setWordWrap(true);
    title->setStyleSheet("color: white; font-size: 34px; font-weight: 700;"
                         "background: transparent;");

    auto* subtitle = new QLabel(
        "Wizualizacja rozkładu temperatury w niejednorodnym materiale", this);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setWordWrap(true);
    subtitle->setStyleSheet("color: rgba(255,255,255,190); font-size: 16px;"
                            "background: transparent;");

    auto* hint = new QLabel("Enter – rozpocznij  ·  F1 – pomoc  ·  Esc – wyjdź", this);
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("color: rgba(255,255,255,120); font-size: 12px;"
                        "background: transparent;");

    // --- Przyciski ---
    auto* startBtn = new QPushButton("Rozpocznij symulację", this);
    startBtn->setCursor(Qt::PointingHandCursor);
    startBtn->setStyleSheet(kPrimaryButtonStyle);
    startBtn->setMinimumWidth(260);

    auto* helpBtn = new QPushButton("Pomoc", this);
    helpBtn->setCursor(Qt::PointingHandCursor);
    helpBtn->setStyleSheet(kSecondaryButtonStyle);
    helpBtn->setMinimumWidth(260);

    auto* quitBtn = new QPushButton("Wyjdź", this);
    quitBtn->setCursor(Qt::PointingHandCursor);
    quitBtn->setStyleSheet(kSecondaryButtonStyle);
    quitBtn->setMinimumWidth(260);

    connect(startBtn, &QPushButton::clicked, this, &WelcomeScreen::startRequested);
    connect(helpBtn,  &QPushButton::clicked, this, &WelcomeScreen::helpRequested);
    connect(quitBtn,  &QPushButton::clicked, this, &WelcomeScreen::quitRequested);

    // --- Układ ---
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 32, 32, 24);
    layout->addStretch(3);
    layout->addWidget(title);
    layout->addSpacing(8);
    layout->addWidget(subtitle);
    layout->addSpacing(40);
    layout->addWidget(startBtn, 0, Qt::AlignHCenter);
    layout->addSpacing(12);
    layout->addWidget(helpBtn, 0, Qt::AlignHCenter);
    layout->addSpacing(12);
    layout->addWidget(quitBtn, 0, Qt::AlignHCenter);
    layout->addStretch(4);
    layout->addWidget(hint);

    // --- Animacja tła (~30 FPS, tylko gdy ekran jest widoczny) ---
    m_timer = new QTimer(this);
    m_timer->setInterval(33);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        updateField();
        update();
    });

    m_clock.start();
    updateField();
}

void WelcomeScreen::updateField()
{
    const double t = m_clock.elapsed() / 1000.0;
    const double aspect = double(kFieldW) / kFieldH;

    for (int y = 0; y < kFieldH; ++y) {
        auto* line = reinterpret_cast<QRgb*>(m_field.scanLine(y));
        const double py = (y + 0.5) / kFieldH;

        for (int x = 0; x < kFieldW; ++x) {
            const double px = (x + 0.5) / kFieldW;

            double heat = 0.0;
            for (const auto& s : kSources) {
                const double sx = s.cx + s.ax * std::sin(t * s.fx * 2.0 * M_PI + s.phase);
                const double sy = s.cy + s.ay * std::cos(t * s.fy * 2.0 * M_PI + s.phase * 0.7);
                const double dx = (px - sx) * aspect;
                const double dy = py - sy;
                heat += s.strength * std::exp(-(dx * dx + dy * dy) / (s.radius * s.radius));
            }

            // Łagodne nasycenie, żeby nakładające się plamy nie "przepalały" obrazu
            const double v = 1.0 - std::exp(-1.4 * heat);
            line[x] = m_map.color(0.05 + 0.80 * v);
        }
    }
}

void WelcomeScreen::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    // Pole cieplne przeskalowane na cały widget
    p.drawImage(rect(), m_field);

    // Przyciemnienie w centrum dla czytelności tekstu
    QRadialGradient vignette(rect().center(), std::max(width(), height()) * 0.6);
    vignette.setColorAt(0.0, QColor(0, 0, 0, 170));
    vignette.setColorAt(1.0, QColor(0, 0, 0, 60));
    p.fillRect(rect(), vignette);

    // Przyciemnienie dolnej krawędzi pod podpowiedzią
    QLinearGradient bottom(0, height() - 80, 0, height());
    bottom.setColorAt(0.0, QColor(0, 0, 0, 0));
    bottom.setColorAt(1.0, QColor(0, 0, 0, 140));
    p.fillRect(QRect(0, height() - 80, width(), 80), bottom);
}

void WelcomeScreen::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    m_timer->start();
    setFocus();
}

void WelcomeScreen::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    m_timer->stop();
}

void WelcomeScreen::keyPressEvent(QKeyEvent* event)
{
    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        emit startRequested();
        return;
    case Qt::Key_Escape:
        emit quitRequested();
        return;
    default:
        QWidget::keyPressEvent(event);
    }
}

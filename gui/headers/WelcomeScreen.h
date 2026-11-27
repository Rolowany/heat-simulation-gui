#pragma once
#include <QElapsedTimer>
#include <QImage>
#include <QWidget>

#include "ColorMap.h"

class QTimer;

// Ekran początkowy aplikacji: animowane tło w stylu mapy cieplnej,
// tytuł oraz przyciski "Rozpocznij", "Pomoc" i "Wyjdź".
class WelcomeScreen : public QWidget {
    Q_OBJECT
public:
    explicit WelcomeScreen(QWidget* parent = nullptr);

signals:
    void startRequested();
    void quitRequested();
    void helpRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void updateField();

    static constexpr int kFieldW = 96;
    static constexpr int kFieldH = 54;

    QTimer*       m_timer = nullptr;
    QElapsedTimer m_clock;
    QImage        m_field;
    ColorMap      m_map = ColorMap::inferno();
};

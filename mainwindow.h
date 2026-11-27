#pragma once
#include <QApplication>
#include <QLineEdit>
#include <QMainWindow>
#include <QSlider>
#include <optional>
#include <vector>

#include "LoadingSpinner.h"

class HeatFieldView;
class SimulationRunner;
class QPushButton;
class QLabel;
class QThread;
class QStackedWidget;
class WelcomeScreen;
class HelpScreen;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private slots:
    void startSimulation();
    void stopSimulation();
    void onFinished();

private:
    void setRunning(bool running);
    void showWelcome();
    void showSimulation();
    void showHelp();
    void closeHelp();

    // Układ materiałów zachowywany między uruchomieniami (Stop -> Start),
    // razem z wynikiem kosztownej wstępnej ewaluacji maksymalnej temperatury.
    struct Layout {
        int w = 0;
        int h = 0;
        double prop = 0.0;
        std::vector<double> k, invC, qGen;
        std::optional<double> maxT;   // brak = jeszcze nie policzone
    };
    std::optional<Layout> m_layout;

    static constexpr int kWidth  = 100;
    static constexpr int kHeight = 100;

    HeatFieldView* m_view      = nullptr;
    QPushButton*   m_startBtn  = nullptr;
    QPushButton*   m_stopBtn   = nullptr;
    QPushButton*   m_clearBtn   = nullptr;
    QPushButton*   m_homeBtn    = nullptr;
    QPushButton*   m_helpBtn    = nullptr;
    QLineEdit*     m_inputProp;
    QLineEdit*     m_inputWidth = nullptr;
    QLineEdit*     m_inputHeight = nullptr;
    QLabel*        m_stepLabel = nullptr;

    QSlider*       m_speedSlider;
    QLabel*        m_speedLabel;

    QThread*          m_thread = nullptr;
    SimulationRunner* m_runner = nullptr;
    LoadingSpinner* m_spinner = nullptr;

    QStackedWidget* m_stack   = nullptr;
    WelcomeScreen*  m_welcome = nullptr;
    HelpScreen*     m_help    = nullptr;
    QWidget*        m_simulationPage = nullptr;
    QWidget*        m_helpReturnPage = nullptr;   // strona, do której wraca "Powrót"
};
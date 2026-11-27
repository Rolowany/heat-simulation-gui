#include "mainwindow.h"
#include "HeatFieldView.h"
#include "SimulationRunner.h"
#include "WelcomeScreen.h"
#include "HelpScreen.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QThread>
#include <QIntValidator>
#include <QDoubleValidator>
#include <QStackedWidget>
#include <QShortcut>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    // 1. Widok symulacji (mapa cieplna)
    m_view = new HeatFieldView(this);
    m_view->setMinimumSize(400, 400);
    m_view->setRange(0.0, 100.0);

    // 2. Spinner ładowania (nakładka na środku widoku)
    m_spinner = new LoadingSpinner(this);
    m_spinner->setFixedSize(60, 60);
    m_spinner->stop(); // Domyślnie wyłączony

    // Używamy QGridLayout do nałożenia spinnera idealnie na środek widoku m_view
    QGridLayout* viewOverlayLayout = new QGridLayout();
    viewOverlayLayout->setContentsMargins(0, 0, 0, 0);
    viewOverlayLayout->addWidget(m_view, 0, 0);
    viewOverlayLayout->addWidget(m_spinner, 0, 0, Qt::AlignCenter);

    // 3. Górny panel: Pola tekstowe parametrów z walidacją
    m_inputWidth = new QLineEdit("50", this);
    m_inputWidth->setMaximumWidth(60);
    m_inputWidth->setValidator(new QIntValidator(10, 1000, this));

    m_inputHeight = new QLineEdit("50", this);
    m_inputHeight->setMaximumWidth(60);
    m_inputHeight->setValidator(new QIntValidator(10, 1000, this));

    m_inputProp = new QLineEdit("0.25", this);
    m_inputProp->setMaximumWidth(60);
    m_inputProp->setValidator(new QDoubleValidator(0.0, 1.0, 2, this));

    // Suwak szybkości / pomijania klatek
    m_speedSlider = new QSlider(Qt::Horizontal, this);
    m_speedSlider->setRange(1, 50);
    m_speedSlider->setValue(5);
    m_speedSlider->setFixedWidth(120);

    m_speedLabel = new QLabel("Co 5. krok", this);
    m_speedLabel->setFixedWidth(70);

    // Układ górnego paska parametrów
    QHBoxLayout* paramsLayout = new QHBoxLayout();
    paramsLayout->addWidget(new QLabel("Szerokość:", this));
    paramsLayout->addWidget(m_inputWidth);
    paramsLayout->addWidget(new QLabel("Wysokość:", this));
    paramsLayout->addWidget(m_inputHeight);
    paramsLayout->addWidget(new QLabel("Proporcja:", this));
    paramsLayout->addWidget(m_inputProp);
    paramsLayout->addSpacing(10);
    paramsLayout->addWidget(new QLabel("Szybkość:", this));
    paramsLayout->addWidget(m_speedSlider);
    paramsLayout->addWidget(m_speedLabel);
    paramsLayout->addStretch();

    // 4. Dolny panel: Przyciski akcji i licznik kroków
    m_startBtn  = new QPushButton("Start", this);
    m_stopBtn   = new QPushButton("Stop", this);
    m_clearBtn  = new QPushButton("Clear", this);
    m_homeBtn   = new QPushButton("Menu", this);
    m_helpBtn   = new QPushButton("Pomoc", this);
    m_helpBtn->setToolTip("Pomoc (F1)");
    m_stepLabel = new QLabel("Krok: 0", this);

    QHBoxLayout* buttonsLayout = new QHBoxLayout();
    buttonsLayout->addWidget(m_startBtn);
    buttonsLayout->addWidget(m_stopBtn);
    buttonsLayout->addWidget(m_clearBtn);
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(m_helpBtn);
    buttonsLayout->addWidget(m_homeBtn);
    buttonsLayout->addWidget(m_stepLabel);

    // 5. Główny układ okna (Góra -> Środek z nakładką -> Dół)
    QVBoxLayout* mainLayout = new QVBoxLayout();
    mainLayout->addLayout(paramsLayout);
    mainLayout->addLayout(viewOverlayLayout, 1); // Widok z nakładką zajmuje główną przestrzeń
    mainLayout->addLayout(buttonsLayout);

    m_simulationPage = new QWidget(this);
    m_simulationPage->setLayout(mainLayout);

    // Ekran startowy + strona symulacji przełączane w QStackedWidget
    m_welcome = new WelcomeScreen(this);
    m_stack = new QStackedWidget(this);
    m_stack->addWidget(m_welcome);
    m_help = new HelpScreen(this);
    m_stack->addWidget(m_simulationPage);
    m_stack->addWidget(m_help);
    setCentralWidget(m_stack);

    setWindowTitle("Symulacja przewodnictwa cieplnego");
    resize(900, 700);

    connect(m_welcome, &WelcomeScreen::startRequested, this, &MainWindow::showSimulation);
    connect(m_welcome, &WelcomeScreen::quitRequested,  this, &QWidget::close);
    connect(m_welcome, &WelcomeScreen::helpRequested,  this, &MainWindow::showHelp);
    connect(m_homeBtn, &QPushButton::clicked,          this, &MainWindow::showWelcome);
    connect(m_helpBtn, &QPushButton::clicked,          this, &MainWindow::showHelp);
    connect(m_help,    &HelpScreen::backRequested,     this, &MainWindow::closeHelp);

    // F1 otwiera pomoc z dowolnego ekranu
    auto* helpShortcut = new QShortcut(QKeySequence::HelpContents, this);
    connect(helpShortcut, &QShortcut::activated, this, &MainWindow::showHelp);

    // 6. Połączenia sygnałów (Signals & Slots)
    connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::startSimulation);
    connect(m_stopBtn,  &QPushButton::clicked, this, &MainWindow::stopSimulation);
    connect(m_clearBtn, &QPushButton::clicked, this, [this]() {
        m_view->clear();
        m_layout.reset();   // następny Start wygeneruje nowy układ
        m_stepLabel->setText("Krok: 0");
    });

    connect(m_speedSlider, &QSlider::valueChanged, this, [this](int val){
        m_speedLabel->setText(QString("Co %1. krok").arg(val));
        if (m_runner) {
            m_runner->setFrameEvery(val);
        }
    });

    // Inicjalny stan przycisków
    setRunning(false);
}

MainWindow::~MainWindow()
{
    if (m_thread) {
        if (m_runner) m_runner->stop();
        m_thread->quit();
        m_thread->wait();
    }
}

void MainWindow::setRunning(bool running)
{
    m_startBtn->setEnabled(!running);
    m_stopBtn->setEnabled(running);
    m_inputWidth->setEnabled(!running);
    m_inputHeight->setEnabled(!running);
    m_inputProp->setEnabled(!running);
    m_homeBtn->setEnabled(!running);
}

void MainWindow::showWelcome()
{
    if (m_thread) return;   // nie wychodzimy w trakcie symulacji
    m_stack->setCurrentWidget(m_welcome);
}

void MainWindow::showSimulation()
{
    m_stack->setCurrentWidget(m_simulationPage);
}

void MainWindow::showHelp()
{
    if (m_stack->currentWidget() == m_help) return;
    m_helpReturnPage = m_stack->currentWidget();
    m_stack->setCurrentWidget(m_help);
}

void MainWindow::closeHelp()
{
    m_stack->setCurrentWidget(m_helpReturnPage ? m_helpReturnPage : m_welcome);
}

void MainWindow::startSimulation()
{
    if (m_thread) return;

    bool okW, okH, okP;
    int w = m_inputWidth->text().toInt(&okW);
    int h = m_inputHeight->text().toInt(&okH);
    double prop = m_inputProp->text().toDouble(&okP);

    if (!okW || !okH || !okP || w <= 0 || h <= 0) return;

    m_runner = new SimulationRunner(w, h);

    // Nowy układ tylko gdy go nie ma lub zmieniły się parametry;
    // w przeciwnym razie używamy zapisanego układu i jego maxT.
    const bool sameLayout = m_layout && m_layout->w == w && m_layout->h == h
                            && m_layout->prop == prop;
    if (sameLayout) {
        m_runner->setInput(m_layout->k, m_layout->invC, m_layout->qGen);
    } else {
        m_runner->generateRandomValues(prop);
        m_layout = Layout{w, h, prop,
                          m_runner->getK(), m_runner->getInvC(), m_runner->getQGen(),
                          std::nullopt};
    }
    m_runner->setKnownMaxT(m_layout->maxT);
    m_runner->setFrameEvery(m_speedSlider->value());

    // Podgląd układu: źródła ciepła (qGen) + izolatory/odpływy w stałych kolorach
    m_view->setMaterials(w, h, m_runner->getK(), m_runner->getInvC());
    m_view->setRange(0.0, 100.0);
    m_view->setField(w, h, m_runner->getQGen());

    m_thread = new QThread(this);
    m_runner->moveToThread(m_thread);

    connect(m_thread, &QThread::started,  m_runner, &SimulationRunner::run);

    // Spinner tylko gdy faktycznie trzeba liczyć wstępną ewaluację
    if (!m_layout->maxT) {
        m_spinner->start();
    }

    connect(m_runner, &SimulationRunner::initialEvaluationReady, this, [this](double maxT){
        if (m_layout) m_layout->maxT = maxT;   // zapamiętaj dla kolejnych uruchomień
        m_view->setRange(280.0, maxT);
        m_spinner->stop();
    });

    connect(m_runner, &SimulationRunner::frameReady, this, [this, w, h](int step, std::vector<double> temps) {
        if (m_spinner->isVisible()) {
            m_spinner->stop();
        }
        m_view->setField(w, h, std::move(temps));
        m_stepLabel->setText(QString("Krok: %1").arg(step));
    });

    connect(m_runner, &SimulationRunner::finished,   this, &MainWindow::onFinished);
    connect(m_runner, &SimulationRunner::finished, m_thread, &QThread::quit);
    connect(m_thread, &QThread::finished, m_runner, &QObject::deleteLater);
    connect(m_thread, &QThread::finished, m_thread, &QObject::deleteLater);

    connect(m_thread, &QThread::finished, this, [this]() {
        m_thread = nullptr;
        m_runner = nullptr;
        m_spinner->stop();
        setRunning(false);
    });

    setRunning(true);
    m_thread->start();
}

void MainWindow::stopSimulation()
{
    // Start is re-enabled only when the thread has actually finished
    // (see the QThread::finished handler in startSimulation()).
    m_stopBtn->setEnabled(false);
    if (m_runner)
        m_runner->stop();
}

void MainWindow::onFinished()
{
    // Thread state is cleared in the QThread::finished handler,
    // once the worker thread has really ended.
}
#include "HelpScreen.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QScrollBar>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace {

// Pasek z gradientem w kolorach mapy "inferno" – spina wizualnie pomoc z ekranem startowym.
const char* kHeaderStyle = R"(
    QWidget#helpHeader {
        background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
            stop:0 #160b39, stop:0.45 #6a176e, stop:0.75 #dd513a, stop:1 #fca50a);
    }
    QLabel { color: white; background: transparent; }
    QPushButton {
        color: white;
        background-color: rgba(0, 0, 0, 60);
        border: 1px solid rgba(255, 255, 255, 120);
        border-radius: 6px;
        padding: 6px 18px;
        font-size: 14px;
    }
    QPushButton:hover   { background-color: rgba(0, 0, 0, 100); }
    QPushButton:pressed { background-color: rgba(0, 0, 0, 140); }
)";

} // namespace

HelpScreen::HelpScreen(QWidget* parent) : QWidget(parent)
{
    // --- Nagłówek ---
    auto* header = new QWidget(this);
    header->setObjectName("helpHeader");
    header->setAttribute(Qt::WA_StyledBackground, true);
    header->setStyleSheet(kHeaderStyle);

    auto* backBtn = new QPushButton("← Powrót", header);
    backBtn->setCursor(Qt::PointingHandCursor);
    backBtn->setToolTip("Wróć do poprzedniego ekranu (Esc)");
    connect(backBtn, &QPushButton::clicked, this, &HelpScreen::backRequested);

    auto* title = new QLabel("Pomoc", header);
    title->setStyleSheet("font-size: 22px; font-weight: 700;");

    auto* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(16, 12, 16, 12);
    headerLayout->addWidget(backBtn);
    headerLayout->addSpacing(16);
    headerLayout->addWidget(title);
    headerLayout->addStretch();

    // --- Treść ---
    m_browser = new QTextBrowser(this);
    m_browser->setOpenExternalLinks(true);
    m_browser->setFrameShape(QFrame::NoFrame);
    m_browser->document()->setDocumentMargin(24);
    m_browser->setHtml(helpHtml());

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(header);
    layout->addWidget(m_browser, 1);
}

QString HelpScreen::helpHtml()
{
    // Kolory legendy odpowiadają stałym z HeatFieldView (izolator, odpływ)
    // oraz skrajnym kolorom mapy inferno.
    return QStringLiteral(R"(
<style>
  h2 { margin-top: 18px; margin-bottom: 6px; }
  td { padding: 4px 8px; vertical-align: top; }
  .key { font-family: monospace; font-weight: bold; }
</style>

<h2>Geneza projektu</h2>
<p>Aplikacja ta jest twórczym rozwinięciem projektu nad którym pracowałem wcześniej razem z kolegą.
Badaliśmy w nim tzw. Volume-to-point Heat Transfer. W skrócie w problemie tym szuka się układów płytek,
które maksymalizują przepływ ciepła. Płytka standartowo składa się z płytek czarnych
dobrze przewodzących ciepło, ale jego nie generujacych oraz białych, które ciepło wytwarzają ale słabo przewodzą.
Proporcja ilości czarnych i białych jest narzucona z góry.
</p>

<h2>O programie</h2>
<p>Aplikacja symuluje przewodzenie ciepła w prostokątnej płytce złożonej z dwóch
materiałów. Część komórek to <b>źródła ciepła</b> (słabo przewodzące, generujące ciepło),
pozostałe to <b>dobre przewodniki</b>. Ciepło odpływa z układu wyłącznie przez
<b>odpływ</b> umieszczony na środku dolnej krawędzi. Symulacja trwa, aż rozkład
temperatury się ustabilizuje albo zatrzymasz ją przyciskiem <i>Stop</i>.</p>

<h2>Szybki start</h2>
<ol>
  <li>Ustaw rozmiar siatki i proporcję źródeł ciepła (górny pasek).</li>
  <li>Kliknij <b>Start</b>. Przy nowym układzie pojawi się wskaźnik ładowania:
      program najpierw szacuje maksymalną temperaturę, żeby dobrać skalę kolorów.</li>
  <li>Obserwuj, jak ciepło rozchodzi się po płytce. Najedź kursorem na komórkę,
      żeby zobaczyć jej temperaturę.</li>
</ol>

<h2>Parametry</h2>
<table>
  <tr><td><b>Szerokość, Wysokość</b></td>
      <td>Rozmiar siatki w komórkach (10–1000). Większa siatka oznacza dłuższe obliczenia.</td></tr>
  <tr><td><b>Proporcja</b></td>
      <td>Udział komórek będących źródłami ciepła (0–1). Np. 0.25 oznacza, że ok. 25%
          komórek generuje ciepło, a reszta to dobry przewodnik.</td></tr>
  <tr><td><b>Szybkość</b></td>
      <td>Co który krok symulacji jest rysowany. Wyższa wartość to szybszy postęp
          i mniej płynna animacja. Można ją zmieniać w trakcie symulacji.</td></tr>
</table>
<p>Parametrów siatki nie można zmieniać, gdy symulacja trwa.</p>

<h2>Przyciski</h2>
<table>
  <tr><td><b>Start</b></td>
      <td>Uruchamia symulację. Jeśli parametry się nie zmieniły, używany jest ten sam
          układ materiałów co poprzednio, a wstępne szacowanie jest pomijane.</td></tr>
  <tr><td><b>Stop</b></td>
      <td>Zatrzymuje symulację. Układ materiałów zostaje zachowany.</td></tr>
  <tr><td><b>Clear</b></td>
      <td>Czyści widok i porzuca układ. Następny Start wylosuje nowy.</td></tr>
  <tr><td><b>Menu</b></td>
      <td>Wraca do ekranu startowego (niedostępne w trakcie symulacji).</td></tr>
  <tr><td><b>Pomoc</b></td>
      <td>Otwiera tę stronę.</td></tr>
</table>

<h2>Legenda kolorów</h2>
<table>
  <tr><td bgcolor="#000004" width="28">&nbsp;</td>
      <td>Najniższa temperatura na skali</td></tr>
  <tr><td bgcolor="#bc3754">&nbsp;</td>
      <td>Temperatura pośrednia</td></tr>
  <tr><td bgcolor="#fcffa4">&nbsp;</td>
      <td>Najwyższa temperatura na skali</td></tr>
  <tr><td bgcolor="#808080">&nbsp;</td>
      <td><b>Izolator</b>: lewa, prawa i górna krawędź oraz boczne części dolnej krawędzi.
          Ciepło przez nie nie ucieka.</td></tr>
  <tr><td bgcolor="#00c8e6">&nbsp;</td>
      <td><b>Odpływ ciepła</b>: środkowa część dolnej krawędzi o stałej temperaturze.</td></tr>
</table>
<p>Skala kolorów po prawej stronie widoku pokazuje zakres temperatur.</p>

<h2>Skróty klawiszowe</h2>
<table>
  <tr><td class="key">F1</td><td>Otwórz pomoc</td></tr>
  <tr><td class="key">Esc</td><td>Zamknij pomoc / wyjdź z ekranu startowego</td></tr>
  <tr><td class="key">Enter</td><td>Rozpocznij (na ekranie startowym)</td></tr>
</table>
)");
}

void HelpScreen::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    m_browser->verticalScrollBar()->setValue(0);
    m_browser->setFocus();
}

void HelpScreen::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        emit backRequested();
        return;
    }
    QWidget::keyPressEvent(event);
}

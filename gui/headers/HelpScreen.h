#pragma once
#include <QWidget>

class QTextBrowser;

// Strona pomocy: opis parametrów, sterowania i legendy kolorów.
class HelpScreen : public QWidget {
    Q_OBJECT
public:
    explicit HelpScreen(QWidget* parent = nullptr);

    // Treść pomocy w HTML (publiczna, żeby dało się ją łatwo przetestować).
    static QString helpHtml();

signals:
    void backRequested();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    QTextBrowser* m_browser = nullptr;
};

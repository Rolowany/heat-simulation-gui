#pragma once
#include <QWidget>
#include <QTimer>
#include <QPainter>

class LoadingSpinner : public QWidget {
    Q_OBJECT
public:
    explicit LoadingSpinner(QWidget *parent = nullptr);
    void start();
    void stop();

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QTimer *m_timer;
    int m_angle = 0;
};

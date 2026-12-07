#pragma once
#include <QWidget>
#include <QJsonObject>
#include <QElapsedTimer>
#include <QTimer>
class Intersection : public QWidget {
public:
    explicit Intersection(QWidget *parent = nullptr);
    void setState(const QJsonObject &state, int duration);
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QJsonObject state;
    QElapsedTimer elapsed;
    QTimer animation;
    int duration = 600;
};

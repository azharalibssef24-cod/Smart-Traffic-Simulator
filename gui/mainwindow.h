#pragma once
#include <QMainWindow>
#include <QProcess>
#include <QTimer>
#include <QJsonObject>

class Intersection;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QPlainTextEdit;
class QTableWidget;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(bool smokeTest = false);
    ~MainWindow() override;

private:
    void startSimulation();
    void send(const QByteArray &command);
    void updateControls();
    void readEvents();
    void handleEvent(const QJsonObject &event);
    void advanceSmoke(const QString &event, const QJsonObject &state);
    void fail(const QString &message);

    QProcess backend;
    QTimer timer;
    QByteArray buffer;
    QByteArray pending;
    Intersection *intersection;
    QLabel *status, *statistics, *resources;
    QPushButton *start, *pause, *stop, *step, *run, *refresh, *safety;
    QSpinBox *vehicles, *speed;
    QLineEdit *seed;
    QPlainTextEdit *log;
    QTableWidget *table;
    bool smoke, running = false;
    int smokeStage = 0;
};

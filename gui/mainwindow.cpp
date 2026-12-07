#include "mainwindow.h"
#include "intersection.h"
#include <QCoreApplication>
#include <QDir>
#include <QJsonDocument>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QRandomGenerator>
#include <QRegularExpressionValidator>

MainWindow::MainWindow(bool smokeTest) : smoke(smokeTest) {
    setWindowTitle("Smart Traffic Intersection Simulator");
    resize(1160, 760);
    auto central = new QWidget;
    setCentralWidget(central);
    auto layout = new QVBoxLayout(central);
    auto heading = new QLabel("Smart Traffic Intersection");
    heading->setStyleSheet("font-size:24px;font-weight:600;");
    layout->addWidget(heading);
    status = new QLabel("Connecting to the simulator...");
    status->setWordWrap(true);
    layout->addWidget(status);

    auto settings = new QHBoxLayout;
    vehicles = new QSpinBox;
    vehicles->setRange(1, 200);
    vehicles->setValue(24);
    speed = new QSpinBox;
    speed->setRange(100, 2000);
    speed->setValue(650);
    speed->setSuffix(" ms / step");
    seed = new QLineEdit;
    seed->setPlaceholderText("Random if blank");
    seed->setMaxLength(10);
    seed->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{0,10}"), seed));
    seed->setMaximumWidth(160);
    settings->addWidget(new QLabel("Vehicles"));
    settings->addWidget(vehicles);
    settings->addWidget(new QLabel("Seed"));
    settings->addWidget(seed);
    settings->addWidget(new QLabel("Playback interval"));
    settings->addWidget(speed);
    settings->addStretch();
    layout->addLayout(settings);

    auto controls = new QHBoxLayout;
    start = new QPushButton("Start simulation");
    pause = new QPushButton("Pause");
    stop = new QPushButton("Stop");
    step = new QPushButton("Single step");
    run = new QPushButton("Run to completion");
    refresh = new QPushButton("Refresh status");
    safety = new QPushButton("Banker's safety");
    step->setToolTip("Pause playback and advance exactly one step");
    run->setToolTip("Pause playback and finish the run at backend speed");
    for (auto button : {start, pause, step, run, stop, refresh, safety})
        controls->addWidget(button);
    controls->addStretch();
    layout->addLayout(controls);

    auto middle = new QHBoxLayout;
    intersection = new Intersection;
    middle->addWidget(intersection, 3);
    auto side = new QVBoxLayout;
    statistics = new QLabel("Processed 0 / 0  |  Waiting 0");
    statistics->setStyleSheet("font-size:16px;");
    side->addWidget(statistics);
    resources = new QLabel("Free resources at step boundaries");
    resources->setWordWrap(true);
    side->addWidget(resources);
    table = new QTableWidget(4, 4);
    table->setHorizontalHeaderLabels({"Direction", "Queue", "Worker PID", "Next vehicle"});
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setMaximumHeight(160);
    const QStringList names = {"North", "South", "East", "West"};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            table->setItem(i, j, new QTableWidgetItem(j == 0 ? names[i] : QString("-")));
    side->addWidget(table);
    side->addWidget(new QLabel("Process activity"));
    log = new QPlainTextEdit;
    log->setReadOnly(true);
    log->setMaximumBlockCount(750);
    side->addWidget(log, 1);
    middle->addLayout(side, 2);
    layout->addLayout(middle, 1);

    connect(start, &QPushButton::clicked, this, &MainWindow::startSimulation);
    connect(pause, &QPushButton::clicked, this, [this] {
        if (timer.isActive()) timer.stop();
        else timer.start(smoke ? 5 : speed->value());
        status->setText(timer.isActive() ? "Running" : "Paused");
        updateControls();
    });
    connect(step, &QPushButton::clicked, this, [this] {
        timer.stop();
        status->setText("Paused");
        send("STEP");
    });
    connect(run, &QPushButton::clicked, this, [this] {
        timer.stop();
        status->setText("Running to completion...");
        send("RUN");
    });
    connect(stop, &QPushButton::clicked, this, [this] {
        timer.stop();
        send("STOP");
    });
    connect(refresh, &QPushButton::clicked, this, [this] { send("STATUS"); });
    connect(safety, &QPushButton::clicked, this, [this] {
        timer.stop();
        if (running) status->setText("Paused");
        send("SAFETY");
    });
    connect(speed, qOverload<int>(&QSpinBox::valueChanged), &timer, [this](int value) {
        timer.setInterval(value);
    });
    connect(&timer, &QTimer::timeout, this, [this] { send("STEP"); });
    connect(&backend, &QProcess::readyReadStandardOutput, this, &MainWindow::readEvents);
    connect(&backend, &QProcess::readyReadStandardError, this, [this] {
        // Queue operations also print to stderr. Crossings are already in the JSON log.
        backend.readAllStandardError();
    });
    connect(&backend, &QProcess::errorOccurred, this, [this] { fail(backend.errorString()); });
    connect(&backend, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
            [this](int, QProcess::ExitStatus) { fail("Backend exited. Restart the application."); });
    connect(&backend, &QProcess::started, this, [this] {
        status->setText("Ready");
        updateControls();
        if (smoke) {
            seed->setText("42");
            start->click();
        } else {
            send("STATUS");
        }
    });
    updateControls();
    const QString executable = QDir(QCoreApplication::applicationDirPath()).filePath("traffic_backend");
    backend.start(executable, {"--json"});
    if (smoke) QTimer::singleShot(20000, this, [] { QCoreApplication::exit(2); });
}

MainWindow::~MainWindow() {
    timer.stop();
    backend.disconnect(this);
    if (backend.state() != QProcess::NotRunning) {
        backend.write("QUIT\n");
        backend.closeWriteChannel();
        if (!backend.waitForFinished(4000)) {
            backend.kill();
            backend.waitForFinished();
        }
    }
}

void MainWindow::updateControls() {
    const bool ready = backend.state() == QProcess::Running && pending.isEmpty();
    start->setEnabled(ready && !running);
    vehicles->setEnabled(ready && !running);
    seed->setEnabled(ready && !running);
    pause->setEnabled(ready && running);
    pause->setText(timer.isActive() ? "Pause" : "Resume");
    step->setEnabled(ready && running);
    run->setEnabled(ready && running);
    stop->setEnabled(ready && running);
    refresh->setEnabled(ready);
    safety->setEnabled(ready);
}

void MainWindow::send(const QByteArray &command) {
    if (!pending.isEmpty() || backend.state() != QProcess::Running) return;
    pending = command.startsWith("START ") ? QByteArray("START") : command;
    if (backend.write(command + '\n') < 0) {
        fail("Could not send command to the backend");
        return;
    }
    updateControls();
}

void MainWindow::startSimulation() {
    bool valid = false;
    const uint chosen = seed->text().isEmpty()
        ? QRandomGenerator::global()->generate() : seed->text().toUInt(&valid);
    if (!seed->text().isEmpty() && !valid) {
        status->setText("Enter a seed from 0 to 4294967295, or clear it for a random seed.");
        return;
    }
    log->clear();
    log->appendPlainText(QString("Starting %1 vehicles with seed %2").arg(vehicles->value()).arg(chosen));
    send(QString("START %1 %2").arg(vehicles->value()).arg(chosen).toUtf8());
}

void MainWindow::readEvents() {
    buffer += backend.readAllStandardOutput();
    qsizetype end;
    while ((end = buffer.indexOf('\n')) >= 0) {
        const auto line = buffer.left(end);
        buffer.remove(0, end + 1);
        const auto document = QJsonDocument::fromJson(line);
        if (!document.isObject()) {
            fail("Invalid backend response");
            return;
        }
        handleEvent(document.object());
    }
}

void MainWindow::handleEvent(const QJsonObject &event) {
    const QString name = event["event"].toString();
    if (name == "error") {
        fail(event["message"].toString());
        return;
    }
    const bool fastRun = pending == "RUN";
    // The last STEP sends both a step snapshot and a completed event.
    const bool finalStep = name == "step" && event["processed"] == event["total"];
    if ((!fastRun || name != "step") && !finalStep) pending.clear();

    if (name == "safety") {
        const QString result = QString("Empty intersection: %1\nContested allocation: %2")
            .arg(event["emptySafe"].toBool() ? "SAFE" : "UNSAFE",
                 event["contestedSafe"].toBool() ? "SAFE" : "UNSAFE");
        log->appendPlainText("Banker's safety check\n" + result);
        updateControls();
        if (!smoke) QMessageBox::information(this, "Banker's safety examples", result);
        advanceSmoke(name, event);
        return;
    }

    running = event["running"].toBool();
    const int tick = event["tick"].toInt();
    const auto queues = event["queues"].toArray();
    const auto pids = event["pids"].toArray();
    const auto crossed = event["crossed"].toArray();
    const auto types = event["crossingTypes"].toArray();
    const auto preview = event["queuePreview"].toArray();
    const auto free = event["resources"].toArray();
    if (name != "status") intersection->setState(event, fastRun ? 1 : speed->value());
    statistics->setText(QString("Step %1  |  Crossed %2 / %3  |  Waiting %4\nAverage wait %5 steps")
        .arg(tick).arg(event["processed"].toInt()).arg(event["total"].toInt())
        .arg(event["waiting"].toInt()).arg(event["averageWait"].toDouble(), 0, 'f', 2));
    resources->setText(QString("Free at step boundary: %1 permits, %2 left lane, %3 right lane")
        .arg(free.at(0).toInt()).arg(free.at(1).toInt()).arg(free.at(2).toInt()));
    for (int i = 0; i < 4; ++i) {
        const auto direction = table->item(i, 0)->text();
        const auto pid = pids.at(i).toInteger();
        const auto next = preview.at(i).toArray().at(0).toObject();
        table->item(i, 1)->setText(QString::number(queues.at(i).toInt()));
        table->item(i, 2)->setText(pid ? QString::number(pid) : QString("-"));
        table->item(i, 3)->setText(next.isEmpty() ? QString("-") :
            QString("%1 #%2").arg(next["type"].toString()).arg(next["id"].toInt()));
        if (name == "started")
            log->appendPlainText(QString("%1 worker started (PID %2)").arg(direction).arg(pid));
        if (crossed.at(i).toInt())
            log->appendPlainText(QString("Step %1 | %2 PID %3 confirmed %4 #%5 crossed")
                .arg(tick).arg(direction).arg(pid).arg(types.at(i).toString()).arg(crossed.at(i).toInt()));
    }
    if (name == "started") {
        status->setText("Running");
        timer.start(smoke ? 5 : speed->value());
    } else if (name == "completed" || name == "stopped") {
        timer.stop();
        status->setText(name == "completed" ? "Simulation completed. All vehicles crossed." : "Simulation stopped.");
        log->appendPlainText(QString("Step %1 | %2. Direction workers stopped.").arg(tick).arg(name));
    } else if (name == "status") {
        log->appendPlainText(QString("Status refreshed at step %1").arg(tick));
    }
    updateControls();
    advanceSmoke(name, event);
}

void MainWindow::advanceSmoke(const QString &event, const QJsonObject &state) {
    if (!smoke) return;
    if (smokeStage == 0 && event == "started") {
        pause->click();
        if (timer.isActive()) { QCoreApplication::exit(3); return; }
        pause->click();
        if (!timer.isActive()) { QCoreApplication::exit(4); return; }
        ++smokeStage;
        step->click();
    } else if (smokeStage == 1 && event == "step") {
        if (state["tick"].toInt() != 1 || timer.isActive()) { QCoreApplication::exit(5); return; }
        ++smokeStage;
        refresh->click();
    } else if (smokeStage == 2 && event == "status") {
        if (state["tick"].toInt() != 1) { QCoreApplication::exit(6); return; }
        ++smokeStage;
        safety->click();
    } else if (smokeStage == 3 && event == "safety") {
        if (!state["emptySafe"].toBool() || state["contestedSafe"].toBool()) {
            QCoreApplication::exit(7);
            return;
        }
        ++smokeStage;
        stop->click();
    } else if (smokeStage == 4 && event == "stopped") {
        ++smokeStage;
        start->click();
    } else if (smokeStage == 5 && event == "started") {
        ++smokeStage;
        run->click();
    } else if (event == "completed") {
        QCoreApplication::exit(smokeStage == 6 && state["processed"].toInt() == vehicles->value() ? 0 : 8);
    }
}

void MainWindow::fail(const QString &message) {
    timer.stop();
    pending.clear();
    running = false;
    status->setText("Error: " + message);
    log->appendPlainText(message);
    updateControls();
    if (smoke) QCoreApplication::exit(1);
}

#include "mainwindow.h"

#include <QCoreApplication>
#include <QFile>
#include <QSaveFile>
#include <QUuid>
#include <QSignalBlocker>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include <cerrno>
#include <cstdio>
#include <signal.h>
#include <unistd.h>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Smart Home Automation Hub — Integrated System (Group G08)");
    resize(1160, 740);
    setMinimumSize(940, 620);

    auto *central = new QWidget(this);
    central->setStyleSheet("background-color: #f8fafc;");
    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // Top Integrated Header + Emergency Mode Bar
    auto *topBar = new QFrame(central);
    topBar->setStyleSheet(
        "QFrame { background-color: #ffffff; border-bottom: 1px solid #e2e8f0; }");
    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(18, 10, 18, 10);
    topLayout->setSpacing(12);

    auto *brandLabel = new QLabel("SMART HOME AUTOMATION HUB  ·  GROUP G08", topBar);
    brandLabel->setStyleSheet(
        "font-size: 13px; font-weight: 700; color: #0f172a; border: none;");
    topLayout->addWidget(brandLabel);

    emergencyStatusLabel = new QLabel("Normal Monitoring", topBar);
    emergencyStatusLabel->setStyleSheet(
        "background-color: #f0fdfa; color: #0f766e; border: 1px solid #99f6e4; "
        "border-radius: 8px; padding: 5px 12px; font-size: 11px; font-weight: 600;");
    topLayout->addWidget(emergencyStatusLabel, 1);

    emergencyButton = new QPushButton("Emergency Mode: OFF", topBar);
    emergencyButton->setCheckable(true);
    emergencyButton->setCursor(Qt::PointingHandCursor);
    emergencyButton->setStyleSheet(R"(
        QPushButton {
            background-color: #fef2f2;
            color: #b91c1c;
            border: 1px solid #fecaca;
            border-radius: 8px;
            padding: 7px 14px;
            font-size: 12px;
            font-weight: 700;
        }
        QPushButton:hover {
            background-color: #fee2e2;
        }
        QPushButton:checked {
            background-color: #dc2626;
            color: #ffffff;
            border: 1px solid #991b1b;
        }
    )");
    connect(emergencyButton, &QPushButton::toggled, this, [this](bool checked) {
        toggleEmergencyMode(checked);
    });
    topLayout->addWidget(emergencyButton);

    rootLayout->addWidget(topBar);

    // Shared 3-Module Tab Widget
    tabWidget = new QTabWidget(central);
    tabWidget->setDocumentMode(true);
    tabWidget->setStyleSheet(R"(
        QTabWidget::pane {
            border: none;
            border-top: 1px solid #e2e8f0;
            background: #f5f3ff;
        }
        QTabBar {
            background: #ffffff;
        }
        QTabBar::tab {
            background: transparent;
            color: #64748b;
            padding: 11px 22px;
            margin-right: 4px;
            border: none;
            border-bottom: 3px solid transparent;
            font-size: 13px;
            font-weight: 600;
        }
        QTabBar::tab:hover {
            color: #0f172a;
        }
        QTabBar::tab:selected {
            color: #0d9488;
            border-bottom: 3px solid #2dd4bf;
        }
    )");

    const QString binDir = QCoreApplication::applicationDirPath();

    QFile::remove(binDir + "/emergency-state.txt");

    // 1. Device Manager (creates rule_to_device & device_to_rule FIFOs)
    deviceManagerWidget = new DeviceManagerWidget(this);
    // 2. Rule Engine (creates sensor_to_rule & opens device_to_rule)
    ruleEngineWidget = new RuleEngineWidget(this);
    // 3. Sensor Network GUI (reads sensor_to_gui)
    sensorNetworkWidget = new SensorNetworkWidget(binDir + "/sensor_to_gui", this);

    tabWidget->addTab(deviceManagerWidget, "Device Manager (Ifra)");
    tabWidget->addTab(sensorNetworkWidget, "Sensor Network (Kashmala)");
    tabWidget->addTab(ruleEngineWidget, "Rule Engine (Rao)");

    rootLayout->addWidget(tabWidget, 1);
    setCentralWidget(central);

    // Start Sensor backend and Emergency POSIX process group after RuleEngine opens sensor_to_rule
    QTimer::singleShot(200, this, [this]() {
        if (!shutdownDone) {
            startSensorBackend();
        }
    });

    if (emergencyCoordinator.startProcessGroup(binDir)) {
        emergencyStatusLabel->setText(
            QString("Normal Monitoring  |  Emergency PGID: %1 ready")
                .arg(emergencyCoordinator.processGroupId()));
    }

    shutdownTimer = new QTimer(this);
    connect(shutdownTimer, &QTimer::timeout, this, [this]() {
        if (g_shutdownRequested) {
            shutdownTimer->stop();
            close();
        }
    });
    shutdownTimer->start(100);
}

void MainWindow::startSensorBackend()
{
    const QString binDir = QCoreApplication::applicationDirPath();
    sensorParentProcess = new QProcess(this);
    sensorParentProcess->setWorkingDirectory(binDir);
    sensorParentProcess->setProcessChannelMode(QProcess::ForwardedChannels);

    QStringList args;
    args << (binDir + "/sensor_worker")
         << (binDir + "/sensor_to_rule")
         << (binDir + "/sensor_to_gui")
         << QString::number(emergencyCoordinator.processGroupId());

    sensorParentProcess->start(binDir + "/sensor_parent", args);
    if (!sensorParentProcess->waitForStarted(1500)) {
        fprintf(stderr, "[App] Warning: sensor_parent failed to start.\n");
    } else {
        printf("[App] sensor_parent started (PID=%lld)\n",
               static_cast<long long>(sensorParentProcess->processId()));
    }
    std::fflush(stdout);
}

void MainWindow::toggleEmergencyMode(bool enabled)
{
    const QString statePath =
        QCoreApplication::applicationDirPath()
        + "/emergency-state.txt";

    QSaveFile state(statePath);
    QByteArray value = enabled
        ? QUuid::createUuid().toString().toUtf8()
        : QByteArray("OFF");

    if (!state.open(QIODevice::WriteOnly) ||
        state.write(value) != value.size() ||
        !state.commit()) {
        QSignalBlocker blocker(emergencyButton);
        emergencyButton->setChecked(emergencyActive);
        fprintf(stderr, "Failed to update simulation state.\n");
        return;
    }

    emergencyActive = enabled;

    if (enabled) {
        EmergencyResult res = emergencyCoordinator.triggerEmergencySignal();
        if (deviceManagerWidget) {
            deviceManagerWidget->triggerEmergencyAction(true);
        }

        emergencyButton->setText("EMERGENCY ACTIVE (Click to Clear)");
        emergencyStatusLabel->setText(
            QString("EMERGENCY ALERT!  PGID=%1 | SIGUSR1 -> %2/3 modules | Response: %3 ms | Warning lights & lock activated")
                .arg(res.pgid)
                .arg(res.respondersAcked)
                .arg(res.responseTimeMs, 0, 'f', 2));
        emergencyStatusLabel->setStyleSheet(
            "background-color: #fef2f2; color: #991b1b; border: 1px solid #f87171; "
            "border-radius: 8px; padding: 5px 12px; font-size: 11px; font-weight: 700;");
    } else {
        if (deviceManagerWidget) {
            deviceManagerWidget->triggerEmergencyAction(false);
        }

        emergencyButton->setText("Emergency Mode: OFF");
        emergencyStatusLabel->setText(
            QString("Normal Monitoring  |  Emergency PGID: %1 ready")
                .arg(emergencyCoordinator.processGroupId()));
        emergencyStatusLabel->setStyleSheet(
            "background-color: #f0fdfa; color: #0f766e; border: 1px solid #99f6e4; "
            "border-radius: 8px; padding: 5px 12px; font-size: 11px; font-weight: 600;");
    }
}

void MainWindow::performCleanShutdown()
{
    if (shutdownDone) {
        return;
    }
    shutdownDone = true;

    QFile::remove(QCoreApplication::applicationDirPath()
                  + "/emergency-state.txt");

    printf("[App] Starting unified clean shutdown across all 3 modules...\n");
    std::fflush(stdout);

    if (shutdownTimer && shutdownTimer->isActive()) {
        shutdownTimer->stop();
    }

    emergencyCoordinator.stopProcessGroup();

    if (sensorParentProcess && sensorParentProcess->state() != QProcess::NotRunning) {
        qint64 pid = sensorParentProcess->processId();
        if (pid > 0) {
            ::kill(static_cast<pid_t>(pid), SIGINT);
        }
        if (!sensorParentProcess->waitForFinished(2000)) {
            sensorParentProcess->terminate();
            if (!sensorParentProcess->waitForFinished(1000)) {
                sensorParentProcess->kill();
                sensorParentProcess->waitForFinished(500);
            }
        }
        printf("[App] Sensor Network parent stopped.\n");
    }

    if (ruleEngineWidget) {
        ruleEngineWidget->performCleanShutdown();
        printf("[App] Rule Engine stopped.\n");
    }

    if (deviceManagerWidget) {
        deviceManagerWidget->performCleanShutdown();
    }

    const QString binDir = QCoreApplication::applicationDirPath();
    auto unlinkFifo = [](const QString &path) {
        QByteArray p = path.toLocal8Bit();
        if (::unlink(p.constData()) == 0) {
            printf("[App] Removed FIFO: %s\n", p.constData());
        }
    };
    unlinkFifo(binDir + "/sensor_to_rule");
    unlinkFifo(binDir + "/sensor_to_gui");

    printf("[App] Unified clean shutdown complete.\n");
    std::fflush(stdout);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    performCleanShutdown();
    event->accept();
}

MainWindow::~MainWindow()
{
    performCleanShutdown();
}

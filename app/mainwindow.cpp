#include "mainwindow.h"

#include <QCoreApplication>
#include <QFile>
#include <QSaveFile>
#include <QUuid>
#include <QSignalBlocker>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDir>
#include <QPainter>
#include <QPaintEvent>
#include <QTextStream>
#include <QScrollArea>

#include <cerrno>
#include <cstdio>
#include <signal.h>
#include <unistd.h>


// Displays Member 2's Banker Safety and Deadlock Detection results.
class BankerResultsWidget : public QWidget
{
public:
    explicit BankerResultsWidget(const QString &csvPath, QWidget *parent = nullptr)
        : QWidget(parent), resultsPath(csvPath)
    {
        setMinimumSize(650, 490);
        setStyleSheet("background-color: #f8fafc;");
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), QColor("#f8fafc"));

        QFont heading("Sans Serif", 19, QFont::Bold);
        QFont normal("Sans Serif", 11);
        QFont small("Sans Serif", 10);

        painter.setPen(QColor("#0f172a"));
        painter.setFont(heading);
        painter.drawText(30, 48, "BANKER'S SAFETY & DEADLOCK ANALYSIS");

        painter.setFont(normal);
        painter.setPen(QColor("#64748b"));
        painter.drawText(30, 76, "Member 2 | Algorithm results loaded from CSV");

        QFile file(resultsPath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            painter.setPen(QColor("#b91c1c"));
            painter.drawText(30, 130,
                "Could not open results CSV. Expected file: " + resultsPath);
            return;
        }

        QTextStream stream(&file);
        stream.readLine(); // CSV header

        QStringList rows[2];
        int count = 0;
        while (!stream.atEnd() && count < 2) {
            QString line = stream.readLine().trimmed();
            if (!line.isEmpty()) {
                rows[count++] = line.split(',');
            }
        }

        if (count < 2 || rows[0].size() < 5 || rows[1].size() < 5) {
            painter.setPen(QColor("#b91c1c"));
            painter.drawText(30, 130, "CSV data is missing or invalid.");
            return;
        }

        const int margin = 30;
        const int gap = 18;
        const int cardWidth = (width() - 2 * margin - gap) / 2;
        const int cardY = 110;
        const int cardHeight = 185;

        for (int i = 0; i < 2; ++i) {
            int x = margin + i * (cardWidth + gap);
            painter.setPen(QPen(QColor("#e2e8f0"), 1));
            painter.setBrush(Qt::white);
            painter.drawRoundedRect(x, cardY, cardWidth, cardHeight, 12, 12);

            painter.setFont(QFont("Sans Serif", 13, QFont::Bold));
            painter.setPen(QColor("#0f172a"));
            painter.drawText(x + 16, cardY + 30, rows[i][0]);

            painter.setFont(QFont("Sans Serif", 12, QFont::Bold));
            painter.setPen(i == 0 ? QColor("#047857") : QColor("#b91c1c"));
            painter.drawText(x + 16, cardY + 62, rows[i][1]);

            painter.setFont(normal);
            painter.setPen(QColor("#334155"));
            painter.drawText(x + 16, cardY + 98,
                             "Execution time: " +
                             QString::number(rows[i][2].toDouble(), 'f', 6) + " ms");

            painter.setFont(small);
            painter.setPen(QColor("#64748b"));
            painter.drawText(x + 16, cardY + 130,
                             i == 0 ? "Safe sequence:" : "Blocked processes:");

            painter.setPen(QColor("#0f172a"));
            painter.drawText(QRect(x + 16, cardY + 140,
                                   cardWidth - 28, 38),
                             Qt::TextWordWrap,
                             rows[i][i == 0 ? 3 : 4]);
        }

        // Execution-time comparison
        const int chartY = 340;
        painter.setFont(QFont("Sans Serif", 14, QFont::Bold));
        painter.setPen(QColor("#0f172a"));
        painter.drawText(30, chartY, "EXECUTION TIME COMPARISON");

        bool ok1 = false, ok2 = false;
        double t1 = rows[0][2].toDouble(&ok1);
        double t2 = rows[1][2].toDouble(&ok2);

        if (!ok1 || !ok2) {
            painter.setFont(normal);
            painter.drawText(30, chartY + 35, "Execution-time values are invalid.");
            return;
        }

        double maxTime = qMax(0.000001, qMax(t1, t2));
        int barMaxWidth = qMax(100, width() - 220);

        for (int i = 0; i < 2; ++i) {
            int y = chartY + 28 + i * 48;
            double value = i == 0 ? t1 : t2;
            int barWidth = qMax(4, static_cast<int>(
                barMaxWidth * value / maxTime));

            painter.setFont(small);
            painter.setPen(QColor("#334155"));
            painter.drawText(30, y + 18, i == 0 ? "Banker's Safety" : "Deadlock");

            painter.setPen(Qt::NoPen);
            painter.setBrush(i == 0 ? QColor("#0d9488") : QColor("#6366f1"));
            painter.drawRoundedRect(155, y, barWidth, 24, 5, 5);

            painter.setPen(QColor("#0f172a"));
            painter.drawText(165 + barWidth, y + 18,
                             QString::number(value, 'f', 6) + " ms");
        }
    }

private:
    QString resultsPath;
};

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

    // Combine Member 2's live sensor dashboard and algorithm results.
    auto *sensorPage = new QWidget(tabWidget);
    auto *sensorPageLayout = new QVBoxLayout(sensorPage);
    sensorPageLayout->setContentsMargins(0, 0, 0, 0);

    QString bankerCsv = QDir::cleanPath(
        QDir(binDir).filePath("../../../graphs/bankers_deadlock_results.csv"));
    if (!QFile::exists(bankerCsv)) {
        const QString altFromTwoUp = QDir::cleanPath(
            QDir(binDir).filePath("../../graphs/bankers_deadlock_results.csv"));
        if (QFile::exists(altFromTwoUp)) {
            bankerCsv = altFromTwoUp;
        } else if (QFile::exists("graphs/bankers_deadlock_results.csv")) {
            bankerCsv = QDir::cleanPath("graphs/bankers_deadlock_results.csv");
        }
    }

    auto *sensorScroll = new QScrollArea(sensorPage);
    sensorScroll->setWidgetResizable(true);
    sensorScroll->setFrameShape(QFrame::NoFrame);

    auto *sensorContent = new QWidget;
    auto *sensorContentLayout = new QVBoxLayout(sensorContent);
    sensorContentLayout->setContentsMargins(0, 0, 0, 20);
    sensorContentLayout->setSpacing(12);

    sensorContentLayout->addWidget(sensorNetworkWidget);
    sensorContentLayout->addWidget(
        new BankerResultsWidget(bankerCsv, sensorContent));

    sensorScroll->setWidget(sensorContent);
    sensorPageLayout->addWidget(sensorScroll);

    tabWidget->addTab(sensorPage, "Sensor Network (Kashmala)");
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

#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>

static QWidget* createModulePlaceholderTab(const QString &title,
                                           const QString &owner,
                                           const QString &description,
                                           QWidget *parent)
{
    auto *page = new QWidget(parent);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);

    auto *card = new QFrame(page);
    card->setStyleSheet(
        "QFrame { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 16px; }");
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(24, 24, 24, 24);
    cardLayout->setSpacing(10);

    auto *titleLbl = new QLabel(title, card);
    titleLbl->setStyleSheet("font-size: 18px; font-weight: 700; color: #0f172a; border: none;");
    auto *ownerLbl = new QLabel(owner, card);
    ownerLbl->setStyleSheet("font-size: 13px; font-weight: 600; color: #0d9488; border: none;");
    auto *descLbl = new QLabel(description, card);
    descLbl->setWordWrap(true);
    descLbl->setStyleSheet("font-size: 13px; color: #64748b; border: none;");

    cardLayout->addWidget(titleLbl);
    cardLayout->addWidget(ownerLbl);
    cardLayout->addWidget(descLbl);
    cardLayout->addStretch();

    layout->addWidget(card);
    return page;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowTitle("Smart Home Automation Hub");
    resize(1100, 680);
    setMinimumSize(900, 580);

    setStyleSheet("QMainWindow { background-color: #f8fafc; }");

    ui->mainTabWidget->clear();
    ui->mainTabWidget->setDocumentMode(true);
    ui->mainTabWidget->setStyleSheet(R"(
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
            padding: 12px 22px;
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

    deviceManagerWidget = new DeviceManagerWidget(this);
    ui->mainTabWidget->addTab(deviceManagerWidget, "Device Manager");

    ui->mainTabWidget->addTab(
        createModulePlaceholderTab(
            "Sensor Network Module",
            "Owner: Kashmala Arshad (242773) — module2-242773",
            "Integration-ready tab slot. Will host live Temperature, Motion, and Light Intensity controls "
            "and write sensor events to the named FIFO 'sensor_to_rule' (sensor_id,type,value,timestamp).",
            this),
        "Sensor Network");

    ui->mainTabWidget->addTab(
        createModulePlaceholderTab(
            "Rule Engine Module",
            "Owner: Rao Ahmad (242815) — module3-242815",
            "Integration-ready tab slot. Will host automation rules, read 'sensor_to_rule', send commands "
            "to 'rule_to_device' (device_id,device_name,action,priority), and receive status from 'device_to_rule'.",
            this),
        "Rule Engine");

    shutdownTimer = new QTimer(this);
    connect(shutdownTimer, &QTimer::timeout, this, [this]() {
        if (g_shutdownRequested) {
            shutdownTimer->stop();
            close();
        }
    });
    shutdownTimer->start(100);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (shutdownTimer && shutdownTimer->isActive()) {
        shutdownTimer->stop();
    }
    if (deviceManagerWidget) {
        deviceManagerWidget->performCleanShutdown();
    }
    event->accept();
}

MainWindow::~MainWindow()
{
    if (shutdownTimer && shutdownTimer->isActive()) {
        shutdownTimer->stop();
    }
    if (deviceManagerWidget) {
        deviceManagerWidget->performCleanShutdown();
    }
    delete ui;
}

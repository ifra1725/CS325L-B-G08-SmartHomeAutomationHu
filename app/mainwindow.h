#ifndef APP_MAINWINDOW_H
#define APP_MAINWINDOW_H

#include <QCloseEvent>
#include <QLabel>
#include <QMainWindow>
#include <QProcess>
#include <QPushButton>
#include <QTabWidget>
#include <QTimer>

#include "devicemanagerwidget.h"
#include "emergency_coordinator.h"
#include "ruleenginewidget.h"
#include "sensornetworkwidget.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QTabWidget *tabWidget = nullptr;
    DeviceManagerWidget *deviceManagerWidget = nullptr;
    SensorNetworkWidget *sensorNetworkWidget = nullptr;
    RuleEngineWidget *ruleEngineWidget = nullptr;

    QProcess *sensorParentProcess = nullptr;
    EmergencyCoordinator emergencyCoordinator;

    QPushButton *emergencyButton = nullptr;
    QLabel *emergencyStatusLabel = nullptr;
    bool emergencyActive = false;

    QTimer *shutdownTimer = nullptr;
    bool shutdownDone = false;

    void startSensorBackend();
    void toggleEmergencyMode(bool enabled);
    void performCleanShutdown();
};

#endif // APP_MAINWINDOW_H

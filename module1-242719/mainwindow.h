
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCloseEvent>
#include <QTimer>
#include "devicemanager.h"
#include <thread>
#include <atomic>
#include <csignal>

extern volatile sig_atomic_t g_shutdownRequested;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    Ui::MainWindow *ui;

    DeviceManager deviceManager;

    void updateDeviceStatus(int index, bool status);
    void updateActiveDevices();
    void runDeviceWorker(const QString &command);
    void startFifoListener();
    QString fifoRuleToDevicePath() const;
    QString fifoDeviceToRulePath() const;
    void ensureFifosExist();
    void performCleanShutdown();

    std::thread fifoThread;
    std::atomic<bool> stopFifoListener{false};
    QTimer *shutdownTimer = nullptr;
    bool shutdownDone = false;
};

#endif // MAINWINDOW_H

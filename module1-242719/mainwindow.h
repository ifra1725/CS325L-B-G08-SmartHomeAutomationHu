
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCloseEvent>
#include <QTimer>
#include "devicemanager.h"
#include "scheduler.h"
#include <pthread.h>
#include <semaphore.h>
#include <vector>
#include <atomic>
#include <csignal>

struct DeviceTask {
    int deviceId;
    QString deviceName;
    bool status;
    int priority;
    QString rawCommand;
};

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
    void startWorkerThreads();
    void commandReceiverLoop();
    void statusUpdateLoop();
    static void* commandThreadEntry(void *arg);
    static void* statusThreadEntry(void *arg);
    QString fifoRuleToDevicePath() const;
    QString fifoDeviceToRulePath() const;
    void ensureFifosExist();
    void performCleanShutdown();

    pthread_t commandThread{};
    pthread_t statusThread{};
    bool commandThreadCreated = false;
    bool statusThreadCreated = false;
    std::atomic<bool> stopThreads{false};

    // M5/M6 Synchronization & Scheduling: mutex protects pendingTasks, semaphore counts tasks
    std::vector<DeviceTask> pendingTasks;
    SchedulingPolicy activePolicy = SchedulingPolicy::PRIORITY;
    pthread_mutex_t queueMutex{};
    sem_t taskSem{};
    bool syncInitialized = false;

    QTimer *shutdownTimer = nullptr;
    bool shutdownDone = false;
};

#endif // MAINWINDOW_H

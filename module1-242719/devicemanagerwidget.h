#ifndef DEVICEMANAGERWIDGET_H
#define DEVICEMANAGERWIDGET_H

#include <QAbstractButton>
#include <QComboBox>
#include <QFrame>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QWidget>

#include "devicemanager.h"
#include "scheduler.h"

#include <atomic>
#include <csignal>
#include <pthread.h>
#include <semaphore.h>
#include <vector>

struct DeviceTask {
    int deviceId;
    QString deviceName;
    bool status;
    int priority;
    QString rawCommand;
};

extern volatile sig_atomic_t g_shutdownRequested;

class PillToggleSwitch : public QAbstractButton
{
    Q_OBJECT

public:
    explicit PillToggleSwitch(QWidget *parent = nullptr);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
};

class SchedulingChartWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SchedulingChartWidget(QWidget *parent = nullptr);
    void setMetrics(const std::vector<int> &counts,
                    const std::vector<double> &fcfsWaits,
                    const std::vector<double> &prioWaits);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::vector<int> taskCounts;
    std::vector<double> fcfsValues;
    std::vector<double> prioValues;
};

class DeviceManagerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DeviceManagerWidget(QWidget *parent = nullptr);
    ~DeviceManagerWidget() override;

    void performCleanShutdown();
    void triggerEmergencyAction(bool active);

private:
    DeviceManager deviceManager;

    // Summary & Scheduler UI
    QLabel *totalDevicesValueLabel = nullptr;
    QLabel *activeDevicesValueLabel = nullptr;
    QLabel *schedulerSummaryValueLabel = nullptr;
    QLabel *pendingSummarySubLabel = nullptr;
    QComboBox *policyComboBox = nullptr;
    QPushButton *benchmarkButton = nullptr;
    QLabel *efficiencyBadgeLabel = nullptr;
    SchedulingChartWidget *chartWidget = nullptr;

    // 5 device cards UI
    QFrame *deviceCards[5]{};
    QLabel *deviceIconLabels[5]{};
    QLabel *deviceStateLabels[5]{};
    PillToggleSwitch *deviceToggles[5]{};

    // Hub Assistant & Activity Feed
    QLabel *incomingCommandLabel = nullptr;
    QPlainTextEdit *activityLogEdit = nullptr;

    // POSIX threads (M4)
    pthread_t commandThread{};
    pthread_t statusThread{};
    bool commandThreadCreated = false;
    bool statusThreadCreated = false;
    std::atomic<bool> stopThreads{false};

    // M5/M6 synchronization & scheduling
    std::vector<DeviceTask> pendingTasks;
    SchedulingPolicy activePolicy = SchedulingPolicy::PRIORITY;
    pthread_mutex_t queueMutex{};
    sem_t taskSem{};
    bool syncInitialized = false;

    bool shutdownDone = false;

    void buildUi();
    void applyStyles();
    void updateDeviceStatus(int index, bool status);
    void setAllDevices(bool turnOn);
    void updateActiveDevices();
    void updatePendingCountLabel(size_t count);
    void appendActivityLog(const QString &entry);
    void runDeviceWorker(const QString &command);
    void runSchedulingBenchmarkUi();

    void startWorkerThreads();
    void commandReceiverLoop();
    void statusUpdateLoop();
    static void* commandThreadEntry(void *arg);
    static void* statusThreadEntry(void *arg);

    QString fifoRuleToDevicePath() const;
    QString fifoDeviceToRulePath() const;
    void ensureFifosExist();
};

#endif // DEVICEMANAGERWIDGET_H

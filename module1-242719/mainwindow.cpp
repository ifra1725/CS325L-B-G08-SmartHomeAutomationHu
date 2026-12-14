
#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QMessageBox>
#include <QLabel>
#include <QPushButton>
#include <QCoreApplication>
#include <QByteArray>

#include <unistd.h>
#include <sys/wait.h>
#include <cstdlib>
#include <cstdio>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>

#include <QMetaObject>
#include <QStringList>
#include <atomic>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    connect(ui->livingRoomLightOnButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(0, true);
    });

    connect(ui->livingRoomLightOffButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(0, false);
    });

    connect(ui->bedroomLightOnButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(1, true);
    });

    connect(ui->bedroomLightOffButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(1, false);
    });

    connect(ui->smartFanOnButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(2, true);
    });

    connect(ui->smartFanOffButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(2, false);
    });

    connect(ui->airConditionerOnButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(3, true);
    });

    connect(ui->airConditionerOffButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(3, false);
    });

    connect(ui->smartDoorOnButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(4, true);
    });

    connect(ui->smartDoorOffButton, &QPushButton::clicked, this, [this]() {
        updateDeviceStatus(4, false);
    });

    updateActiveDevices();

    ensureFifosExist();
    startWorkerThreads();

    shutdownTimer = new QTimer(this);
    connect(shutdownTimer, &QTimer::timeout, this, [this]() {
        if (g_shutdownRequested) {
            shutdownTimer->stop();
            close();
        }
    });
    shutdownTimer->start(100);
}
void MainWindow::updateDeviceStatus(int index, bool status)
{
    Device* devices = deviceManager.getDevices();

    QString action = status ? "ON" : "OFF";

    QString command =
        QString("%1,%2,%3,%4")
            .arg(index + 1)
            .arg(QString::fromStdString(devices[index].name))
            .arg(action)
            .arg(2);

    runDeviceWorker(command);

    deviceManager.setDeviceStatus(index, status);

    updateActiveDevices();

    QString message = QString::fromStdString(devices[index].name) +
                      (status ? " is ON" : " is OFF");

    QMessageBox::information(this, "Device Status", message);
}

void MainWindow::updateActiveDevices()
{
    Device* devices = deviceManager.getDevices();

    int activeCount = deviceManager.getActiveDevices();

    ui->totalDevicesLabel->setText("Total Devices: 5");

    ui->activeDevicesLabel->setText(
        "Active Devices: " + QString::number(activeCount)
        );

    QLabel *statusLabels[5] = {
        ui->livingRoomLightStatusLabel,
        ui->bedroomLightStatusLabel,
        ui->smartFanStatusLabel,
        ui->airConditionerStatusLabel,
        ui->smartDoorStatusLabel
    };

    for (int i = 0; i < 5; i++) {

        if (devices[i].status) {

            statusLabels[i]->setText("Status: ON");

            statusLabels[i]->setStyleSheet(
                "color: green; font-weight: bold;"
                );
        }
        else {

            statusLabels[i]->setText("Status: OFF");

            statusLabels[i]->setStyleSheet(
                "color: red; font-weight: bold;"
                );
        }
    }
}


void MainWindow::runDeviceWorker(const QString &command)
{
    QByteArray workerPath =
        (QCoreApplication::applicationDirPath() + "/DeviceWorker").toLocal8Bit();

    int pipefd[2];

    if (pipe(pipefd) == -1) {
        perror("Pipe creation failed");
        return;
    }

    pid_t processId = fork();

    if (processId < 0) {
        perror("Fork failed");
        ::close(pipefd[0]);
        ::close(pipefd[1]);
        return;
    }

    if (processId == 0) {

        ::close(pipefd[1]);

        if (dup2(pipefd[0], STDIN_FILENO) == -1) {
            perror("dup2 failed");
            _exit(EXIT_FAILURE);
        }

       ::close(pipefd[0]);

        execl(workerPath.constData(),
              "DeviceWorker",
              (char*)nullptr);

        perror("Exec failed");
        _exit(EXIT_FAILURE);
    }
    else {

        ::close(pipefd[0]);

        QByteArray data = command.toLocal8Bit();
        data.append('\n');

        ssize_t totalWritten = 0;

        while (totalWritten < data.size()) {

            ssize_t bytesWritten = write(
                pipefd[1],
                data.constData() + totalWritten,
                data.size() - totalWritten
                );

            if (bytesWritten < 0) {
                if (errno == EINTR)
                    continue;

                perror("Pipe write failed");
                break;
            }

            if (bytesWritten == 0)
                break;

            totalWritten += bytesWritten;
        }

        ::close(pipefd[1]);

        int childStatus;

        while (waitpid(processId, &childStatus, 0) == -1) {
            if (errno != EINTR) {
                perror("Waitpid failed");
                return;
            }
        }

        if (WIFEXITED(childStatus)) {
            printf("Device Worker exited with status: %d\n",
                   WEXITSTATUS(childStatus));
        }
    }
}

QString MainWindow::fifoRuleToDevicePath() const
{
    return QCoreApplication::applicationDirPath() + "/rule_to_device";
}

QString MainWindow::fifoDeviceToRulePath() const
{
    return QCoreApplication::applicationDirPath() + "/device_to_rule";
}

void MainWindow::ensureFifosExist()
{
    auto createFifo = [](const QString &path) {
        QByteArray pathBytes = path.toLocal8Bit();
        if (mkfifo(pathBytes.constData(), 0666) == -1 && errno != EEXIST) {
            perror("mkfifo failed");
        }
    };

    createFifo(fifoRuleToDevicePath());
    createFifo(fifoDeviceToRulePath());
}

void* MainWindow::commandThreadEntry(void *arg)
{
    auto *self = static_cast<MainWindow*>(arg);
    self->commandReceiverLoop();
    return nullptr;
}

void* MainWindow::statusThreadEntry(void *arg)
{
    auto *self = static_cast<MainWindow*>(arg);
    self->statusUpdateLoop();
    return nullptr;
}

void MainWindow::startWorkerThreads()
{
    stopThreads = false;

    int rcCmd = pthread_create(&commandThread, nullptr, &MainWindow::commandThreadEntry, this);
    if (rcCmd == 0) {
        commandThreadCreated = true;
        printf("[M4] Command receiver thread started (TID: %lu)\n",
               static_cast<unsigned long>(commandThread));
    } else {
        fprintf(stderr, "[M4] Failed to create command thread: %s\n", std::strerror(rcCmd));
    }

    // Non-default pthread attribute: explicit 1 MB stack size for Status Update Thread
    pthread_attr_t statusAttr;
    pthread_attr_init(&statusAttr);
    const size_t desiredStackSize = 1024 * 1024; // 1 MB
    int rcAttr = pthread_attr_setstacksize(&statusAttr, desiredStackSize);
    if (rcAttr != 0) {
        fprintf(stderr, "[M4] pthread_attr_setstacksize failed: %s\n", std::strerror(rcAttr));
    }
    pthread_attr_setdetachstate(&statusAttr, PTHREAD_CREATE_JOINABLE);

    size_t configuredStackSize = 0;
    pthread_attr_getstacksize(&statusAttr, &configuredStackSize);
    printf("[M4] Status thread attribute configured: stack size = %zu bytes (1 MB)\n",
           configuredStackSize);

    int rcStatus = pthread_create(&statusThread, &statusAttr, &MainWindow::statusThreadEntry, this);
    pthread_attr_destroy(&statusAttr);

    if (rcStatus == 0) {
        statusThreadCreated = true;
        printf("[M4] Status update thread started (TID: %lu)\n",
               static_cast<unsigned long>(statusThread));
    } else {
        fprintf(stderr, "[M4] Failed to create status thread: %s\n", std::strerror(rcStatus));
    }

    std::fflush(stdout);
}

void MainWindow::commandReceiverLoop()
{
    printf("[M4] Command receiver thread running (pthread_self: %lu)\n",
           static_cast<unsigned long>(pthread_self()));
    std::fflush(stdout);

    QString fifoPath = fifoRuleToDevicePath();
    QString responsePath = fifoDeviceToRulePath();

    QByteArray fifoData = fifoPath.toLocal8Bit();
    QByteArray responseFifoData = responsePath.toLocal8Bit();

    int fd = open(fifoData.constData(), O_RDWR | O_NONBLOCK);
    if (fd == -1) {
        perror("FIFO open failed");
        return;
    }

    QString pendingBuffer;

    while (!stopThreads && !g_shutdownRequested) {

        char buffer[256] = {0};

        ssize_t bytesRead = read(fd, buffer, sizeof(buffer) - 1);

        if (bytesRead > 0) {
            pendingBuffer += QString::fromLocal8Bit(buffer, bytesRead);

            int newlineIdx;
            while ((newlineIdx = pendingBuffer.indexOf('\n')) != -1) {
                QString command = pendingBuffer.left(newlineIdx).trimmed();
                pendingBuffer.remove(0, newlineIdx + 1);

                if (command.isEmpty()) {
                    continue;
                }

                QStringList parts = command.split(',');
                if (parts.size() == 4) {
                    bool validId = false;
                    int deviceId = parts[0].trimmed().toInt(&validId);

                    if (validId && deviceId >= 1 && deviceId <= 5) {
                        bool status = (parts[2].trimmed().toUpper() == "ON");

                        if (!stopThreads && !g_shutdownRequested) {
                            QMetaObject::invokeMethod(
                                this,
                                [this, deviceId, status]() {
                                    deviceManager.setDeviceStatus(deviceId - 1, status);
                                    updateActiveDevices();
                                },
                                Qt::QueuedConnection
                            );
                        }

                        QString response = command + "\n";
                        QByteArray responseData = response.toLocal8Bit();

                        int writeFd = open(responseFifoData.constData(), O_WRONLY | O_NONBLOCK);
                        if (writeFd != -1) {
                            write(writeFd, responseData.constData(), responseData.size());
                            ::close(writeFd);
                        }
                    }
                }
            }
        }

        usleep(100000);
    }

    ::close(fd);
    printf("[M3/M4] Command receiver thread stopped and FIFO descriptor closed.\n");
    std::fflush(stdout);
}

void MainWindow::statusUpdateLoop()
{
    printf("[M4] Status update thread running (pthread_self: %lu)\n",
           static_cast<unsigned long>(pthread_self()));
    std::fflush(stdout);

    int tickCount = 0;

    while (!stopThreads && !g_shutdownRequested) {
        usleep(100000); // 100 ms sleep so shutdown remains fast
        tickCount++;

        // Every 1 second (10 ticks), refresh GUI status non-blockingly
        if (tickCount % 10 == 0 && !stopThreads && !g_shutdownRequested) {
            QMetaObject::invokeMethod(
                this,
                [this]() {
                    updateActiveDevices();
                },
                Qt::QueuedConnection
            );
        }
    }

    printf("[M4] Status update thread stopped.\n");
    std::fflush(stdout);
}

void MainWindow::performCleanShutdown()
{
    if (shutdownDone) {
        return;
    }
    shutdownDone = true;

    printf("[M3] Performing clean shutdown...\n");
    std::fflush(stdout);

    if (shutdownTimer && shutdownTimer->isActive()) {
        shutdownTimer->stop();
    }

    stopThreads = true;

    if (commandThreadCreated) {
        pthread_join(commandThread, nullptr);
        commandThreadCreated = false;
        printf("[M4] Command receiver thread joined.\n");
    }

    if (statusThreadCreated) {
        pthread_join(statusThread, nullptr);
        statusThreadCreated = false;
        printf("[M4] Status update thread joined.\n");
    }

    // Reap any remaining child processes to prevent zombies
    int status = 0;
    pid_t reapedPid;
    while ((reapedPid = waitpid(-1, &status, WNOHANG)) > 0) {
        printf("[M3] Reaped child process PID: %d\n", reapedPid);
    }

    auto removeFifo = [](const QString &path) {
        QByteArray pathBytes = path.toLocal8Bit();
        if (::unlink(pathBytes.constData()) == 0) {
            printf("[M3] Removed FIFO: %s\n", pathBytes.constData());
        } else if (errno != ENOENT) {
            perror("unlink FIFO failed");
        }
    };

    removeFifo(fifoRuleToDevicePath());
    removeFifo(fifoDeviceToRulePath());

    printf("[M3] Clean shutdown complete.\n");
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
    delete ui;
}

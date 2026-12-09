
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
#include <QThread>
#include <fcntl.h>
#include <sys/stat.h>

#include <QMetaObject>
#include <QStringList>
#include <thread>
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

    startFifoListener();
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

void MainWindow::startFifoListener()
{
    QString fifoPath =
        QCoreApplication::applicationDirPath() + "/rule_to_device";

    QString responsePath =
        QCoreApplication::applicationDirPath() + "/device_to_rule";

    fifoThread = std::thread([this, fifoPath, responsePath]() {

        QByteArray fifoData = fifoPath.toLocal8Bit();
        QByteArray responseFifoData = responsePath.toLocal8Bit();

        int fd = open(
            fifoData.constData(),
            O_RDWR | O_NONBLOCK
            );

        if (fd == -1) {
            perror("FIFO open failed");
            return;
        }

        while (!stopFifoListener) {

            char buffer[256] = {0};

            ssize_t bytesRead = read(
                fd,
                buffer,
                sizeof(buffer) - 1
                );

            if (bytesRead > 0) {

                QString command =
                    QString::fromLocal8Bit(buffer, bytesRead).trimmed();

                QStringList parts = command.split(',');

                if (parts.size() == 4) {

                    bool validId;
                    int deviceId = parts[0].toInt(&validId);

                    if (validId && deviceId >= 1 && deviceId <= 5) {

                        bool status = (parts[2] == "ON");

                        QMetaObject::invokeMethod(
                            this,
                            [this, deviceId, status]() {

                                deviceManager.setDeviceStatus(
                                    deviceId - 1, status
                                    );

                                updateActiveDevices();
                            },
                            Qt::QueuedConnection
                            );

                        QString response = command + "\n";
                        QByteArray responseData = response.toLocal8Bit();

                        int writeFd = open(
                            responseFifoData.constData(),
                            O_WRONLY | O_NONBLOCK
                            );

                        if (writeFd != -1) {

                            write(
                                writeFd,
                                responseData.constData(),
                                responseData.size()
                                );

                            ::close(writeFd);
                        }
                    }
                }
            }

            usleep(100000);
        }

        ::close(fd);
    });
}



MainWindow::~MainWindow()
{
    stopFifoListener = true;

    if (fifoThread.joinable()) {
        fifoThread.join();
    }

    delete ui;
}

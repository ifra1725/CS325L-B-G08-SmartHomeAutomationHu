#include "sensornetworkwidget.h"

#include <QLabel>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QTimer>
#include <QCoreApplication>
#include <QStringList>

#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>

SensorNetworkWidget::SensorNetworkWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 24, 24, 24);
    mainLayout->setSpacing(18);

    auto *heading = new QLabel("Sensor Network Dashboard");
    heading->setStyleSheet(
        "font-size:22px;font-weight:700;color:#0f172a;border:none;");
    mainLayout->addWidget(heading);

    auto *description = new QLabel(
        "Monitor temperature, motion and light intensity sensors.");
    description->setStyleSheet(
        "font-size:13px;color:#64748b;border:none;");
    mainLayout->addWidget(description);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(16);

    auto createCard = [](const QString &name, QLabel **value,
                         const QString &unit) {
        auto *card = new QFrame;
        card->setStyleSheet(
            "QFrame {background:#ffffff;border:1px solid #e2e8f0;"
            "border-radius:16px;}");
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(20, 20, 20, 20);
        layout->setSpacing(12);

        auto *title = new QLabel(name);
        title->setStyleSheet(
            "font-size:14px;font-weight:600;color:#64748b;border:none;");

        *value = new QLabel("--");
        (*value)->setStyleSheet(
            "font-size:28px;font-weight:700;color:#0d9488;border:none;");

        auto *unitLabel = new QLabel(unit);
        unitLabel->setStyleSheet(
            "font-size:12px;color:#94a3b8;border:none;");

        layout->addWidget(title);
        layout->addWidget(*value);
        layout->addWidget(unitLabel);

        return card;
    };

    cards->addWidget(createCard(
        "Temperature", &temperatureValue, "Celsius"));
    cards->addWidget(createCard(
        "Motion", &motionValue, "Motion status"));
    cards->addWidget(createCard(
        "Light Intensity", &lightValue, "Lux"));

    mainLayout->addLayout(cards);

    auto *activityTitle = new QLabel("Sensor Activity");
    activityTitle->setStyleSheet(
        "font-size:17px;font-weight:700;color:#0f172a;border:none;");
    mainLayout->addWidget(activityTitle);

    auto *activityCard = new QFrame;
    activityCard->setStyleSheet(
        "QFrame {background:white;border:1px solid #e2e8f0;"
        "border-radius:16px;}");
    auto *activityLayout = new QVBoxLayout(activityCard);
    activityLayout->setContentsMargins(20, 20, 20, 20);

    activityLabel = new QLabel(
        "Waiting for sensor data connection...");
    activityLabel->setWordWrap(true);
    activityLabel->setStyleSheet(
        "font-size:13px;color:#64748b;border:none;");

    activityLayout->addWidget(activityLabel);
    mainLayout->addWidget(activityCard);
    mainLayout->addStretch();

    // Create the dedicated GUI telemetry FIFO.
    QString fifoPath =
        QCoreApplication::applicationDirPath() + "/sensor_to_gui";

    QByteArray fifoBytes = fifoPath.toLocal8Bit();

    if (mkfifo(fifoBytes.constData(), 0666) == -1 &&
        errno != EEXIST) {
        activityLabel->setText("Could not create sensor_to_gui FIFO.");
        return;
    }

    struct stat info;

    if (lstat(fifoBytes.constData(), &info) == -1 ||
        !S_ISFIFO(info.st_mode)) {
        activityLabel->setText("Invalid sensor_to_gui FIFO.");
        return;
    }

    // Non-blocking reader: GUI never freezes waiting for sensor data.
    fifoFd = open(fifoBytes.constData(), O_RDONLY | O_NONBLOCK);

    if (fifoFd == -1) {
        activityLabel->setText("Could not open sensor_to_gui FIFO.");
        return;
    }

    pollTimer = new QTimer(this);

    connect(pollTimer, &QTimer::timeout, this, [this]() {
        char buffer[512];

        while (true) {
            ssize_t count = read(fifoFd, buffer, sizeof(buffer));

            if (count > 0) {
                incomingBuffer.append(buffer, count);
            } else {
                break;
            }
        }

        int newlinePosition;

        while ((newlinePosition = incomingBuffer.indexOf('\n')) != -1) {
            QByteArray line = incomingBuffer.left(newlinePosition).trimmed();
            incomingBuffer.remove(0, newlinePosition + 1);

            if (!line.isEmpty()) {
                processSensorLine(line);
            }
        }
    });

    pollTimer->start(100);

    activityLabel->setText("Connected. Waiting for sensor readings...");
}

void SensorNetworkWidget::processSensorLine(const QByteArray &line)
{
    QStringList fields = QString::fromUtf8(line).split(',');

    if (fields.size() != 4) {
        return;
    }

    QString id = fields[0].trimmed();
    QString type = fields[1].trimmed();
    QString value = fields[2].trimmed();

    if (id == "1" && type == "TEMPERATURE") {
        temperatureValue->setText(value);
    }
    else if (id == "2" && type == "MOTION") {
        motionValue->setText(
            value == "1" ? "Detected" : "Clear");
    }
    else if (id == "3" && type == "LIGHT") {
        lightValue->setText(value);
    }
    else {
        return;
    }

    activityLabel->setText(
        "Latest reading: Sensor " + id +
        " | " + type + " | Value: " + value);
}

SensorNetworkWidget::~SensorNetworkWidget()
{
    if (pollTimer) {
        pollTimer->stop();
    }

    if (fifoFd != -1) {
        ::close(fifoFd);
    }
}

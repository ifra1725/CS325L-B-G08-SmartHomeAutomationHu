#ifndef SENSORNETWORKWIDGET_H
#define SENSORNETWORKWIDGET_H

#include <QWidget>
#include <QByteArray>
#include <QString>

class QLabel;
class QTimer;

class SensorNetworkWidget : public QWidget
{
public:
    explicit SensorNetworkWidget(
        const QString &fifoPath = "./sensor_to_gui",
        QWidget *parent = nullptr);

    ~SensorNetworkWidget() override;

private:
    QLabel *temperatureValue = nullptr;
    QLabel *motionValue = nullptr;
    QLabel *lightValue = nullptr;
    QLabel *activityLabel = nullptr;

    QTimer *pollTimer = nullptr;
    QByteArray incomingBuffer;
    int fifoFd = -1;

    void processSensorLine(const QByteArray &line);
};

#endif

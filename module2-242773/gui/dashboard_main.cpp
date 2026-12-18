#include <QApplication>
#include "sensornetworkwidget.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QString fifoPath =
        (argc > 1) ? QString::fromLocal8Bit(argv[1])
                   : QString("./sensor_to_gui");

    SensorNetworkWidget dashboard(fifoPath);
    dashboard.setWindowTitle("Smart Home Sensor Dashboard");
    dashboard.resize(900, 420);
    dashboard.show();

    return app.exec();
}

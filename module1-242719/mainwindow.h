#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCloseEvent>
#include <QTimer>
#include "devicemanagerwidget.h"
#include "sensornetworkwidget.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    Ui::MainWindow *ui;
    DeviceManagerWidget *deviceManagerWidget = nullptr;
    SensorNetworkWidget *sensorNetworkWidget = nullptr;
    QTimer *shutdownTimer = nullptr;
};

#endif // MAINWINDOW_H

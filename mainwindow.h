
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "devicemanager.h"
#include <thread>
#include <atomic>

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

private:
    Ui::MainWindow *ui;

    DeviceManager deviceManager;

    void updateDeviceStatus(int index, bool status);
    void updateActiveDevices();
   void runDeviceWorker(const QString &command);
    void startFifoListener();
   std::thread fifoThread;
   std::atomic<bool> stopFifoListener{false};
};

#endif // MAINWINDOW_H

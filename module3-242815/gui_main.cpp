#include "ruleenginewidget.h"
#include <QApplication>
#include <QTimer>
#include <csignal>
static volatile sig_atomic_t interrupted = 0;
static void onInterrupt(int) { interrupted = 1; }
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    std::signal(SIGINT, onInterrupt);
    RuleEngineWidget panel;
    panel.resize(960,600);
    panel.setWindowTitle("Smart Home Automation Hub - Rule Engine");
    QTimer timer;
    QObject::connect(&timer,&QTimer::timeout,&app,[&] {
        if (interrupted) app.quit();
    });
    timer.start(100);
    panel.show();
    return app.exec();
}

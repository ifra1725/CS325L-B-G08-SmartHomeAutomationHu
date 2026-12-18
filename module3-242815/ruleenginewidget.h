#pragma once
#include <QWidget>
class QProcess;
class QTimer;
class RuleEngineWidget : public QWidget {
public:
    explicit RuleEngineWidget(QWidget *parent = nullptr);
    ~RuleEngineWidget() override;
    void performCleanShutdown();
private:
    QProcess *engine;
    QTimer *feedback;
    int ackFd = -1;
    bool stopped = false;
};

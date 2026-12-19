#include "mainwindow.h"

#include <QApplication>
#include <csignal>
#include <cstring>
#include <unistd.h>

volatile sig_atomic_t g_shutdownRequested = 0;

static void handleSigint(int signum)
{
    (void)signum;
    g_shutdownRequested = 1;
    const char msg[] = "\n[SmartHomeHub] SIGINT received. Shutting down all modules...\n";
    ssize_t unused = ::write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    (void)unused;
}

static void installSignalHandlers()
{
    struct sigaction sa{};
    sa.sa_handler = handleSigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, nullptr);

    struct sigaction saPipe{};
    saPipe.sa_handler = SIG_IGN;
    sigemptyset(&saPipe.sa_mask);
    sigaction(SIGPIPE, &saPipe, nullptr);
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    installSignalHandlers();

    MainWindow window;
    window.show();
    return app.exec();
}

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
    const char msg[] = "\n[M3] SIGINT received. Requesting clean shutdown...\n";
    ssize_t unused = ::write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    (void)unused;
}

static void installSignalHandlers()
{
    struct sigaction sa;
    std::memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handleSigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, nullptr);

    // Prevent process crash if a FIFO reader disconnects mid-write
    struct sigaction saPipe;
    std::memset(&saPipe, 0, sizeof(saPipe));
    saPipe.sa_handler = SIG_IGN;
    sigemptyset(&saPipe.sa_mask);
    sigaction(SIGPIPE, &saPipe, nullptr);
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    installSignalHandlers();

    MainWindow w;
    w.show();
    return a.exec();
}

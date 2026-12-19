#include <chrono>
#include <csignal>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
using Clock = std::chrono::steady_clock;

// Three isolated stand-ins for Sensor, Rule and Device. No GUI FIFO traffic.
struct Team {
    pid_t ids[3]{};
    int fd[2]{-1,-1};
    ~Team() {
        for (auto pid : ids) if (pid > 0) kill(pid, SIGKILL);
        for (auto pid : ids) if (pid > 0)
            while (waitpid(pid, nullptr, 0) < 0 && errno == EINTR) {}
        for (int f : fd) if (f >= 0) close(f);
    }
    bool collect() {
        unsigned seen = 0;
        auto deadline = Clock::now() + std::chrono::seconds(2);
        while (seen != 7) {
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                deadline - Clock::now()).count();
            if (ms <= 0) return false;
            pollfd p{fd[0], POLLIN, 0};
            unsigned char id;
            if (poll(&p,1,int(ms)) <= 0 || read(fd[0],&id,1) != 1 ||
                id >= 3 || (seen & (1u << id))) return false;
            seen |= 1u << id;
        }
        return true;
    }
    bool start() {
        if (pipe(fd)) return false;
        for (unsigned char i=0; i<3; ++i) {
            pid_t group = ids[0];
            ids[i] = fork();
            if (ids[i] < 0) return false;
            if (!ids[i]) {
                close(fd[0]);
                sigset_t set;
                sigemptyset(&set);
                sigaddset(&set,SIGUSR1);
                if (setpgid(0,group) || sigprocmask(SIG_BLOCK,&set,nullptr)) _exit(1);
                // First byte means ready. Each later byte acknowledges one signal.
                while (write(fd[1],&i,1)==1) {
                    int sig;
                    if (sigwait(&set,&sig)) _exit(2);
                }
                _exit(0);
            }
            if (setpgid(ids[i],ids[0])) return false;
        }
        close(fd[1]); fd[1]=-1;
        return collect();
    }
    bool measure(bool broadcast, double &ms) {
        auto begin = Clock::now();
        if (broadcast) {
            if (kill(-ids[0],SIGUSR1)) return false;
        } else {
            for (auto pid : ids) if (kill(pid,SIGUSR1)) return false;
        }
        if (!collect()) return false;
        ms = std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
        return true;
    }
};

int main(int argc,char **argv) {
    Team team;
    if (!team.start()) { std::cerr<<"Responder setup failed\n"; return 1; }
    double results[10][2]{};
    for (int r=0;r<10;++r) {
        for (int j=0;j<2;++j) {
            int mode=(r+j)%2;
            if (!team.measure(mode==1,results[r][mode])) {
                std::cerr<<"Incomplete acknowledgements on run "<<r+1<<'\n';
                return 1;
            }
        }
    }
    std::ofstream csv(argc>1 ? argv[1] : "graphs/emergency_mode_results.csv");
    csv<<"run,mode,response_time_ms\n"<<std::fixed<<std::setprecision(6);
    for (int r=0;r<10;++r)
        for (int mode : {1,0})
            csv<<r+1<<(mode?",Enabled,":",Disabled,")<<results[r][mode]<<'\n';
    csv.close();
    if (!csv) { std::cerr<<"CSV write failed\n"; return 1; }
    std::cout<<"PASS: 10 paired runs, 3 distinct acknowledgements per measurement\n";
}

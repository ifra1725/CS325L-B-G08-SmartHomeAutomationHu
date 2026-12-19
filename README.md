# CS325L-B-G08-SmartHomeAutomationHub

**CS-325L (Operating Systems Lab) — Semester Project (B10: Smart Home Automation Hub)**  
Air University Islamabad | Section V-B | Group G08

---

## Team & Repository Structure

| Folder | Owner | Role / Description |
| :--- | :--- | :--- |
| `module1-242719/` | Ifra Abdullah Khan (`242719`) | **Device Manager** (M1–M7: worker `fork`/`execl`/`waitpid`, FIFOs, `sigaction`, POSIX `pthread_t` + 1 MB stack attr, mutex & counting semaphore, FCFS vs Priority scheduling, Qt GUI) |
| `module2-242773/` | Kashmala Arshad (`242773`) | **Sensor Network** (parent/worker processes, sampling/sender threads, synchronization, deadlock analysis, Qt dashboard) |
| `module3-242815/` | Rao Ahmad (`242815`) | **Rule Engine** (rule evaluation engine, worker processes, FIFO/LRU page replacement, Qt panel) |
| `app/` | Group Shared | Unified 3-tab Qt desktop hub (`SmartHomeHub`) combining all three modules, Emergency Mode UI control, and unified `SIGINT` shutdown |
| `extra-feature/` | Group Shared | **Emergency Mode** using POSIX process groups (`setpgid`, `kill(-pgid, SIGUSR1)`, `kill(-pgid, SIGTERM)`, `waitpid`) + `EmergencyBenchmark` |
| `xv6/` | Group Shared | MIT `xv6-riscv` kernel and user tests (`#23 getdevcount` + `devtest`, `#24 getsensorticks` + `sensortest`, `#25 getrulecount` + `ruletest`) |
| `patches/` | Group Shared | Kernel patches generated against baseline commit `73f997f` (`member1.patch`, `combined.patch`) |
| `graphs/` | Group Shared | Benchmark CSV data, Python `matplotlib` plotting scripts, and PNG comparison graphs |
| `report/` | Group Shared | Final project documentation and PDF report |

---

## Prerequisites (Ubuntu)

- **Integrated Hub & C++ Modules:** `cmake`, `g++` (C++17), Qt Widgets (`qtbase5-dev` or Qt6 Widgets), `python3-matplotlib`
- **xv6-riscv:** `gcc-riscv64-unknown-elf`, `qemu-system-misc` / `qemu-system-riscv`, `gdb-multiarch`

---

## Build & Run

### 1. Build All Targets (Integrated Hub, Modules, and Extra Feature)

```bash
cmake -S . -B build/Desktop-Debug
cmake --build build/Desktop-Debug -j4
```

All compiled binaries are placed in `build/Desktop-Debug/bin/`:
- **Integrated Hub:** `SmartHomeHub`
- **Module 1 (Device Manager):** `SmartHomeGUI`, `DeviceWorker`, `SchedulingBenchmark`
- **Module 2 (Sensor Network):** `sensor_dashboard`, `sensor_parent`, `sensor_worker`, `deadlock_analysis`
- **Module 3 (Rule Engine):** `RuleGUI`, `RuleEngine`, `RuleWorker`, `PageReplacement`
- **Extra Feature (Emergency Mode):** `EmergencyResponder`, `EmergencyBenchmark`

### 2. Run the Integrated 3-Tab Smart Home Hub

```bash
./build/Desktop-Debug/bin/SmartHomeHub
```

- Use the tabs (**Device Manager**, **Sensor Network**, **Rule Engine**) to interact with each subsystem.
- Use the top **Emergency Mode ON/OFF** control bar to trigger a POSIX process-group `SIGUSR1` emergency broadcast and coordinated urgent device actions.
- Press `Ctrl+C` in the terminal to trigger clean `SIGINT` shutdown (joins threads, terminates/reaps child processes and process groups, and unlinks FIFOs).

### 3. Run Benchmarks & Generate Graphs

**Module 1 — Task Scheduling (FCFS vs Priority):**
```bash
./build/Desktop-Debug/bin/SchedulingBenchmark
python3 graphs/plot_device_scheduling.py
```
Outputs `graphs/device_scheduling_results.csv` and `graphs/device_scheduling_comparison.png`.

**Module 2 — Banker's Safety & Deadlock Detection:**
```bash
./build/Desktop-Debug/bin/deadlock_analysis
```
Comparison data and chart are saved in `graphs/bankers_deadlock_results.csv` and `graphs/bankers_deadlock_comparison.svg`.

**Module 3 — Page Replacement (FIFO vs LRU):**
```bash
./build/Desktop-Debug/bin/PageReplacement
```
Generates `m6_results.csv` and `m6_graph.svg` in the working directory; saved results are in `graphs/page_replacement_results.csv` and `graphs/page_replacement_comparison.svg`.

**Extra Feature — Emergency Mode (Enabled vs Disabled):**
```bash
./build/Desktop-Debug/bin/EmergencyBenchmark
python3 graphs/plot_emergency_comparison.py
```
Outputs `graphs/emergency_mode_results.csv` and `graphs/emergency_mode_comparison.png`.

### 4. Build & Test `xv6-riscv`

```bash
cd xv6
make clean && make && make qemu
```

Inside the xv6 shell, run the syscall test programs:
```sh
$ devtest
$ sensortest
$ ruletest
```
Exit QEMU with `Ctrl+A` followed by `X`.

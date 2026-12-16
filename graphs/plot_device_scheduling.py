import csv
import os
import sys

try:
    import matplotlib.pyplot as plt
except ImportError:
    print("matplotlib not installed. Install with: pip3 install matplotlib (or sudo apt install -y python3-matplotlib)")
    sys.exit(1)

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
CSV_PATH = os.path.join(SCRIPT_DIR, "device_scheduling_results.csv")
OUT_PNG = os.path.join(SCRIPT_DIR, "device_scheduling_comparison.png")

if not os.path.exists(CSV_PATH):
    print(f"CSV file not found: {CSV_PATH}")
    sys.exit(1)

fcfs_x, fcfs_wait, fcfs_tat, fcfs_resp = [], [], [], []
prio_x, prio_wait, prio_tat, prio_resp = [], [], [], []

with open(CSV_PATH, newline="", encoding="utf-8") as f:
    reader = csv.DictReader(f)
    for row in reader:
        n = int(row["task_count"])
        wait = float(row["avg_waiting_ms"])
        tat = float(row["avg_turnaround_ms"])
        resp = float(row["avg_response_ms"])
        if row["algorithm"] == "FCFS":
            fcfs_x.append(n)
            fcfs_wait.append(wait)
            fcfs_tat.append(tat)
            fcfs_resp.append(resp)
        else:
            prio_x.append(n)
            prio_wait.append(wait)
            prio_tat.append(tat)
            prio_resp.append(resp)

fig, axes = plt.subplots(1, 3, figsize=(15, 4.8))
fig.suptitle("Device Manager (M6): FCFS vs Priority Scheduling Performance", fontsize=13, fontweight="bold")

metrics = [
    ("Average Waiting Time (ms)", fcfs_wait, prio_wait),
    ("Average Turnaround Time (ms)", fcfs_tat, prio_tat),
    ("Average Response Time (ms)", fcfs_resp, prio_resp),
]

for ax, (ylabel, y_fcfs, y_prio) in zip(axes, metrics):
    ax.plot(fcfs_x, y_fcfs, marker="o", linewidth=2, label="FCFS")
    ax.plot(prio_x, y_prio, marker="s", linewidth=2, label="Priority (1 = Highest)")
    ax.set_xlabel("Number of Device Tasks")
    ax.set_ylabel(ylabel)
    ax.set_title(ylabel.replace(" (ms)", ""))
    ax.grid(True, linestyle="--", alpha=0.5)
    ax.legend()

plt.tight_layout(rect=[0, 0, 1, 0.93])
plt.savefig(OUT_PNG, dpi=160)
print(f"Saved comparison graph to: {OUT_PNG}")

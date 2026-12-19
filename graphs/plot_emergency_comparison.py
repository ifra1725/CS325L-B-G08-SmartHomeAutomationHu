import csv
import os
import sys

try:
    import matplotlib.pyplot as plt
except ImportError:
    print("matplotlib not installed. Install with: sudo apt install -y python3-matplotlib")
    sys.exit(1)

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
CSV_PATH = os.path.join(SCRIPT_DIR, "emergency_mode_results.csv")
OUT_PNG = os.path.join(SCRIPT_DIR, "emergency_mode_comparison.png")

if not os.path.exists(CSV_PATH):
    print(f"CSV file not found: {CSV_PATH}")
    sys.exit(1)

runs_en, resp_en = [], []
runs_dis, resp_dis = [], []

with open(CSV_PATH, newline="", encoding="utf-8") as f:
    reader = csv.DictReader(f)
    for row in reader:
        r = int(row["run"])
        ms = float(row["response_time_ms"])
        if row["mode"] == "Enabled":
            runs_en.append(r)
            resp_en.append(ms)
        else:
            runs_dis.append(r)
            resp_dis.append(ms)

plt.figure(figsize=(8.5, 4.8))
plt.plot(runs_dis, resp_dis, marker="o", linewidth=2.2, color="#ef4444",
         label="Emergency Mode Disabled (Normal Polling)")
plt.plot(runs_en, resp_en, marker="s", linewidth=2.2, color="#10b981",
         label="Emergency Mode Enabled (POSIX Process Group SIGUSR1)")

plt.title("Extra Feature: Emergency Mode Response Time (Enabled vs Disabled)", fontweight="bold")
plt.xlabel("Emergency Test Run")
plt.ylabel("Response Time (ms)")
plt.xticks(runs_en)
plt.grid(True, linestyle="--", alpha=0.5)
plt.legend()
plt.tight_layout()
plt.savefig(OUT_PNG, dpi=160)
print(f"Saved Emergency Mode graph to: {OUT_PNG}")

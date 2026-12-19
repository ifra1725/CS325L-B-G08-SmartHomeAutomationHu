import csv, math, statistics
from pathlib import Path
import matplotlib.pyplot as plt
folder = Path(__file__).resolve().parent
data = {'Enabled': {}, 'Disabled': {}}
with (folder/'emergency_mode_results.csv').open() as f:
    for row in csv.DictReader(f):
        values = data[row['mode']]
        run, ms = int(row['run']), float(row['response_time_ms'])
        if run in values or not math.isfinite(ms) or ms < 0:
            raise ValueError(row)
        values[run] = ms
fig, ax = plt.subplots(figsize=(9,5))
runs = range(1,11)
for mode,label,marker in [('Enabled','ON (one group signal)','o'),
                          ('Disabled','OFF (three individual signals)','s')]:
    if set(data[mode]) != set(runs):
        raise ValueError('Missing or extra runs')
    times = [data[mode][r] for r in runs]
    print(label, 'median %.6f ms' % statistics.median(times))
    ax.plot(runs,times,marker=marker,label=label)
ax.set(title='Emergency simulation — group broadcast ON vs OFF',
       xlabel='Paired test run',ylabel='Time to all three acknowledgements (ms)',xticks=list(runs))
ax.set_ylim(bottom=0)
ax.grid(alpha=.25)
ax.legend()
fig.tight_layout()
fig.savefig(folder/'emergency_mode_comparison.png',dpi=160)

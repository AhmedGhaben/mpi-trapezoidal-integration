from pathlib import Path
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent
RESULTS = ROOT / "results"
GRAPHS = ROOT / "graphs"
GRAPHS.mkdir(exist_ok=True)
plt.rcParams.update({"figure.dpi": 150, "font.size": 11, "axes.spines.top": False,
                     "axes.spines.right": False, "axes.grid": True, "grid.alpha": 0.22,
                     "axes.axisbelow": True, "legend.frameon": False,
                     "lines.linewidth": 2.1, "lines.markersize": 5.5})

df = pd.read_csv(RESULTS / "benchmark.csv")
df["speedup"] = df["serial_seconds"] / df["parallel_seconds"]
df["efficiency"] = df["speedup"] / df["p"]
df.to_csv(RESULTS / "summary.csv", index=False)

for column, title, ylabel, filename, ideal in [
    ("speedup", "MPI trapezoidal integration: strong scaling", "Speedup", "speedup.png", True),
    ("parallel_seconds", "MPI trapezoidal integration: runtime", "Parallel runtime (s)", "runtime.png", False),
    ("efficiency", "MPI trapezoidal integration: parallel efficiency", "Efficiency", "efficiency.png", False),
]:
    fig, ax = plt.subplots(figsize=(8, 4.8), layout="constrained")
    for n, group in df.groupby("N", sort=True):
        group = group.sort_values("p")
        ax.plot(group["p"], group[column], "o-", label=f"N = {int(n):,}")
    if ideal and len(df["p"].unique()) > 1:
        ps = sorted(df["p"].unique())
        ax.plot(ps, ps, "--", color="0.5", label="Ideal")
    if column == "parallel_seconds": ax.set_yscale("log")
    ax.set(title=title, xlabel="MPI processes", ylabel=ylabel)
    ax.set_xticks(sorted(df["p"].unique()))
    ax.legend(fontsize=9)
    fig.savefig(GRAPHS / filename, dpi=180)
    plt.close(fig)
print(f"Wrote {RESULTS / 'summary.csv'} and plots to {GRAPHS}")

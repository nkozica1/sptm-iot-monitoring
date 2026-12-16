import csv
import statistics as st
import matplotlib.pyplot as plt
from pathlib import Path

folder = Path("iot-results/security-repeat")

with open(folder / "security-summary.csv") as f:
    summary = list(csv.DictReader(f))

with open(folder / "security-all-runs.csv") as f:
    rows = list(csv.DictReader(f))

labels = ["Bez HMAC-a", "Sa HMAC-om"]
colors = ["#4472C4", "#ED7D31"]

fig, ax = plt.subplots(1, 3, figsize=(12, 3.8))

# Primljeni aplikacijski podaci
values = [float(r["Received_bytes_mean"]) for r in summary]

bars = ax[0].bar(labels, values, color=colors)
ax[0].bar_label(bars, fmt="%.0f")
ax[0].set_ylabel("Primljeni podaci [B]")
ax[0].set_ylim(0, max(values) * 1.2)

# Mrezno kasnjenje
values = [float(r["Network_delay_ms_mean"]) for r in summary]
errors = [float(r["Network_delay_ms_std"]) for r in summary]

ax[1].bar(labels, values, yerr=errors,
          capsize=5, color=colors)
ax[1].set_ylabel("Kašnjenje alarma [ms]")
ax[1].set_ylim(bottom=0)

# Uparene razlike potrosnje energije
runs = list(range(1, 6))

energy = {
    (int(r["Security"]), int(r["Run"])): float(r["Energy_J"])
    for r in rows
}

differences = [
    1000 * (energy[(1, run)] - energy[(0, run)])
    for run in runs
]

ax[2].bar(runs, differences, color="#70AD47")
ax[2].axhline(st.mean(differences), color="black",
              linestyle="--", label="Srednja vrijednost")
ax[2].set_xlabel("Par simulacija")
ax[2].set_ylabel("Dodatna energija [mJ]")
ax[2].set_xticks(runs)
ax[2].legend(fontsize=8)

for a in ax:
    a.grid(axis="y", alpha=0.25)
    a.set_axisbelow(True)

plt.tight_layout()
plt.savefig(folder / "slika_hmac_performanse.png",
            dpi=300, bbox_inches="tight")

print("Grafikon uspješno sačuvan.")

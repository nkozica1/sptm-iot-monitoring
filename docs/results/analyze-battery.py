import re
import csv
import statistics as st
from pathlib import Path

folder = Path("iot-results/energy-repeat")
rows = []
summary = []

for energy in [20, 50, 100]:
    for sleep in [0, 1]:
        data = []

        for run in range(1, 6):
            name = f"battery-{energy}J-sleep{sleep}-run{run}"
            text = (folder / f"{name}.log").read_text()

            lifetime = float(re.search(
                r"BATTERY DEPLETED.*?Time:\s*([\d.]+)\s*s",
                text).group(1))

            remaining = float(re.search(
                r"Remaining energy:\s*([\d.]+)",
                text).group(1))

            consumed = float(re.search(
                r"Consumed energy:\s*([\d.]+)",
                text).group(1))

            rx = int(re.search(
                r"Actual received packets:\s*(\d+)",
                text).group(1))

            alarms = int(re.search(
                r"Actual received alarms:\s*(\d+)",
                text).group(1))

            assert "PHY OFF: 1" in text

            values = [
                lifetime, remaining, consumed,
                rx, rx * 64, alarms
            ]

            data.append(values)
            rows.append([energy, sleep, run] + values)

        result = [energy, sleep]

        for values in zip(*data):
            result.extend([
                st.mean(values),
                st.stdev(values)
            ])

        summary.append(result)

        print(f"{energy} J | Sleep={sleep} | "
              f"Lifetime={result[2]:.6f} s | "
              f"SD={result[3]:.6f} s | "
              f"Energy={result[6]:.6f} J | "
              f"Rx={result[8]:.1f}")

metrics = [
    "Lifetime_s", "Remaining_J", "Consumed_J",
    "Rx", "Rx_bytes", "Alarms"
]

with open(folder / "battery-all-runs.csv",
          "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["Initial_J", "Sleep", "Run"] + metrics)
    writer.writerows(rows)

header = ["Initial_J", "Sleep"]

for metric in metrics:
    header.extend([metric + "_mean", metric + "_std"])

with open(folder / "battery-summary.csv",
          "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(header)
    writer.writerows(summary)

print("CSV files created successfully.")

import re
import csv
import statistics as st
from pathlib import Path

folder = Path("iot-results/energy-repeat")
rows = []
summary = []

for interval in [60, 300, 600]:
    for sleep in [0, 1]:
        data = []

        for run in range(1, 6):
            name = f"interval-{interval}s-sleep{sleep}-run{run}"
            text = (folder / f"{name}.log").read_text()

            energy = float(re.search(
                r"Consumed energy:\s*([\d.]+)",
                text).group(1))

            rx = int(re.search(
                r"Actual received packets:\s*(\d+)",
                text).group(1))

            alarms = int(re.search(
                r"Actual received alarms:\s*(\d+)",
                text).group(1))

            assert "BATTERY DEPLETED" not in text

            values = [energy, rx, alarms]
            data.append(values)
            rows.append([interval, sleep, run] + values)

        result = [interval, sleep]

        for values in zip(*data):
            result.extend([
                st.mean(values),
                st.stdev(values)
            ])

        summary.append(result)

        print(f"Interval={interval} s | Sleep={sleep} | "
              f"Energy={result[2]:.6f} J | "
              f"SD={result[3]:.6f} J | "
              f"Rx={result[4]:.1f}")

with open(folder / "interval-all-runs.csv",
          "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow([
        "Interval_s", "Sleep", "Run",
        "Energy_J", "Rx", "Alarms"
    ])
    writer.writerows(rows)

with open(folder / "interval-summary.csv",
          "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow([
        "Interval_s", "Sleep",
        "Energy_mean", "Energy_std",
        "Rx_mean", "Rx_std",
        "Alarms_mean", "Alarms_std"
    ])
    writer.writerows(summary)

print("CSV files created successfully.")

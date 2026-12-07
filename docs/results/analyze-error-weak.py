import re
import csv
import statistics as st
from pathlib import Path

folder = Path("iot-results")
models = ["default", "nist", "yans"]
rows = []

for model in models:
    for run in range(1, 6):
        text = (folder /
            f"error-weak-{model}-run{run}.log"
        ).read_text()

        expected = int(re.search(
            r"Expected packets \(without loss\):\s*(\d+)",
            text).group(1))

        tx = text.count("Sent: 64 bytes")

        rx = int(re.search(
            r"Actual received packets:\s*(\d+)",
            text).group(1))

        delays = [float(x) for x in re.findall(
            r"Delay:\s*([\d.eE+-]+)\s*ms", text)]

        energies = [float(x) for x in re.findall(
            r"Consumed energy:\s*([\d.eE+-]+)\s*J", text)]

        assert expected == tx == 1112
        assert 0 < rx <= tx
        assert len(delays) == rx
        assert len(energies) == 20

        rows.append([
            model, run, 6, tx, rx, tx-rx,
            100*rx/tx, st.mean(delays),
            st.mean(energies)
        ])

header = [
    "Model", "Run", "TxPower_dBm",
    "Tx", "Rx", "Lost", "PDR_pct",
    "Delay_ms", "Energy_J"
]

with open(folder / "error-weak-all-runs.csv",
          "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(header)
    writer.writerows(rows)

summary = []

print("\n===== ERROR MODEL RESULTS =====")

for model in models:
    data = [r for r in rows if r[0] == model]
    result = [model, 6]

    for i in range(3, 9):
        values = [r[i] for r in data]
        result.extend([
            st.mean(values),
            st.stdev(values)
        ])

    summary.append(result)

    print(f"\nModel: {model}")
    print(f"PDR: {result[8]:.6f} %")
    print(f"PDR std: {result[9]:.6f}")
    print(f"Delay: {result[10]:.6f} ms")
    print(f"Delay std: {result[11]:.6f}")
    print(f"Energy: {result[12]:.6f} J")
    print(f"Energy std: {result[13]:.6f}")

summary_header = ["Model", "TxPower_dBm"]

for name in header[3:]:
    summary_header.extend([
        name + "_mean", name + "_std"
    ])

with open(folder / "error-weak-summary.csv",
          "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(summary_header)
    writer.writerows(summary)

print("\nCSV files created successfully.")

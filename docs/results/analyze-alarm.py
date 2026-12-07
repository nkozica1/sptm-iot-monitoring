import re
import csv
import statistics as st
from pathlib import Path

folder = Path("iot-results/energy-repeat")
rows = []
summary = []

num = r"([\d.eE+-]+)"

for interval, sleep in [(60,0), (60,1), (300,1), (600,1)]:
    data = []

    for run in range(1, 6):
        name = f"alarm-{interval}s-sleep{sleep}-run{run}"
        text = (folder / f"{name}.log").read_text()

        detected = int(re.search(
            r"Detected alarms:\s*(\d+)",
            text).group(1))

        received = int(re.search(
            r"Actual received alarms:\s*(\d+)",
            text).group(1))

        energy = float(re.search(
            r"Consumed energy:\s*" + num,
            text).group(1))

        planned = int(re.search(
            r"Planned regular reports:\s*(\d+)",
            text).group(1))

        total = int(re.search(
            r"Received packets \(regular \+ alarms\):\s*(\d+)",
            text).group(1))

        regular = total - received

        tx = {}
        for sensor, seq, detection, sent in re.findall(
            r"ALARM TX \| Sensor: (\d+) \| Sequence: (\d+)"
            r" \| Detected: " + num +
            r" s \| Time: " + num + r" s",
            text
        ):
            tx[(sensor, seq)] = float(sent) - float(detection)

        network_delays = []
        response_times = []

        for sensor, seq, delay in re.findall(
            r"Sensor: (\d+) \| Sequence: (\d+)"
            r"[^\n]*?Type: ALARM \| Size:[^\n]*?"
            r"Delay:\s*" + num + r"\s*ms",
            text
        ):
            delay = float(delay)
            network_delays.append(delay)
            response_times.append(
                tx[(sensor, seq)] + delay / 1000
            )

        assert detected == received == 3
        assert regular == planned
        assert len(tx) == detected
        assert len(response_times) == received
        assert "BATTERY DEPLETED" not in text

        values = [
            detected,
            received,
            100 * received / detected,
            energy,
            regular,
            st.mean(network_delays),
            st.mean(response_times)
        ]

        data.append(values)
        rows.append([interval, sleep, run] + values)

    result = [interval, sleep]

    for values in zip(*data):
        result.extend([
            st.mean(values),
            st.stdev(values)
        ])

    summary.append(result)

    print(f"\nInterval={interval} s | Sleep={sleep}")
    print(f"Alarm delivery={result[6]:.2f}%")
    print(f"Energy={result[8]:.6f} J")
    print(f"Energy SD={result[9]:.6f} J")
    print(f"Regular packets={result[10]:.1f}")
    print(f"Network delay={result[12]:.6f} ms")
    print(f"Response time={result[14]:.6f} s")
    print(f"Response SD={result[15]:.6f} s")

metrics = [
    "Detected", "Received",
    "Alarm_delivery_pct", "Energy_J",
    "Regular_packets", "Network_delay_ms",
    "Response_time_s"
]

with open(folder / "alarm-all-runs.csv",
          "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(
        ["Interval_s", "Sleep", "Run"] + metrics
    )
    writer.writerows(rows)

header = ["Interval_s", "Sleep"]

for metric in metrics:
    header.extend([metric + "_mean", metric + "_std"])

with open(folder / "alarm-summary.csv",
          "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(header)
    writer.writerows(summary)

print("\nCSV files created successfully.")

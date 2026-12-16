import re
import csv
import statistics as st
from pathlib import Path

folder = Path("iot-results/security-repeat")
rows = []
num = r"([\d.eE+-]+)"

metrics = [
    "Detected",
    "Received",
    "Alarm_delivery_pct",
    "Received_packets",
    "Received_bytes",
    "Network_delay_ms",
    "Response_time_s",
    "Energy_J"
]

def get_int(text, label):
    return int(re.search(
        rf"^{re.escape(label)}\s*(\d+)",
        text, re.MULTILINE
    ).group(1))

for security in (0, 1):
    for run in range(1, 6):

        name = f"hmac{security}-run{run}"
        text = (folder / f"{name}.log").read_text()

        detected = get_int(text, "Detected alarms:")
        received = get_int(text, "Actual received alarms:")
        packets = get_int(text, "Received packets:")
        received_bytes = get_int(text, "Received bytes:")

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

        # Energija iz preciznijih CSV zapisa
        initial = {}
        remaining = {}
        final_time = {}

        with open(folder / f"{name}-energy.csv") as f:
            for record in csv.DictReader(f):
                sensor = int(record["SensorId"])
                energy = float(record["RemainingEnergy_J"])
                time = float(record["Time_s"])

                initial.setdefault(sensor, energy)
                remaining[sensor] = energy
                final_time[sensor] = time

        assert len(initial) == 3
        assert all(abs(t - 305) < 1e-6
                   for t in final_time.values())

        energy = sum(
            initial[s] - remaining[s] for s in initial
        )

        assert received <= detected
        assert len(network_delays) == received
        assert len(response_times) == received
        assert "BATTERY DEPLETED" not in text
        assert received_bytes == packets * (96 if security else 64)

        rows.append({
            "Security": security,
            "Run": run,
            "Detected": detected,
            "Received": received,
            "Alarm_delivery_pct":
                100 * received / detected if detected else None,
            "Received_packets": packets,
            "Received_bytes": received_bytes,
            "Network_delay_ms":
                st.mean(network_delays) if network_delays else None,
            "Response_time_s":
                st.mean(response_times) if response_times else None,
            "Energy_J": energy
        })

# Rezultati svih pojedinacnih izvrsavanja
with open(folder / "security-all-runs.csv", "w", newline="") as f:
    writer = csv.DictWriter(
        f, fieldnames=["Security", "Run"] + metrics
    )
    writer.writeheader()
    writer.writerows(rows)

# Srednje vrijednosti i uzoracke standardne devijacije
summary = []

for security in (0, 1):
    result = {"Security": security}
    selected = [r for r in rows if r["Security"] == security]

    print(f"\n===== HMAC={security} =====")

    for metric in metrics:
        values = [
            r[metric] for r in selected
            if r[metric] is not None
        ]

        mean = st.mean(values) if values else None
        sd = st.stdev(values) if len(values) > 1 else None

        result[metric + "_mean"] = mean
        result[metric + "_std"] = sd

        print(f"{metric}: mean={mean}, std={sd}")

    summary.append(result)

with open(folder / "security-summary.csv", "w", newline="") as f:
    writer = csv.DictWriter(
        f, fieldnames=list(summary[0].keys())
    )
    writer.writeheader()
    writer.writerows(summary)

# Razlike izmedju uparenih simulacija
print("\n===== PAIRED DIFFERENCES (HMAC ON - OFF) =====")

for metric in metrics:
    differences = []

    for run in range(1, 6):
        off = rows[run - 1][metric]
        on = rows[run + 4][metric]

        if off is not None and on is not None:
            differences.append(on - off)

    if differences:
        print(f"{metric}: mean difference={st.mean(differences):.9f}")

print("\nCSV files created successfully.")

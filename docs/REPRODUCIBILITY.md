# Experimental Reproducibility

## 1. Simulation environment

The experiments were performed using ns-3.42 on Ubuntu 24.04.

The module is located in:

    contrib/sptm-iot-monitoring

The required ns-3 patches and build instructions are described
in the main README.

All simulation and analysis commands below must be executed
from the ns-3 root directory.

The statistical evaluation uses five repetitions per
configuration, with RngRun values from 1 to 5.

The commands were recovered from terminal history or
reconstructed from the archived simulation logs, experimental
results and current source code.

## 2. Preparation

Create the directories used for generated results:

```bash
mkdir -p iot-results/energy-repeat
mkdir -p iot-results/security-repeat
mkdir -p iot-results/energy-validation

EX=contrib/sptm-iot-monitoring/examples
RES=contrib/sptm-iot-monitoring/docs/results

export NS_LOG="IoTSensorApp=level_info"
```

Run the experiments sequentially because several examples
write energy traces to fixed CSV filenames.

## 3. Battery lifetime

Parameters:

- Number of sensors: 1
- Initial energy: 20, 50 and 100 J
- Reporting interval: 60 s
- Simulation duration: 1000 s
- Sleep mode: disabled and enabled
- Repetitions: 5
- Total runs: 30

```bash
for energy in 20 50 100; do
    for sleep in 0 1; do
        for run in 1 2 3 4 5; do
            name="battery-${energy}J-sleep${sleep}-run${run}"

            ./ns3 run "$EX/iot-energy --numSensors=1 --initialEnergy=${energy} --interval=60 --duration=1000 --sleep=${sleep} --scalability=0 --RngRun=${run}" \
                > "iot-results/energy-repeat/${name}.log" 2>&1 || break 3

            cp energy.csv \
                "iot-results/energy-repeat/${name}.csv" || break 3
        done
    done
done
```

Statistical analysis:

```bash
python3 "$RES/analyze-battery.py"
```

Archived results:

- battery-all-runs.csv
- battery-summary.csv
- battery-energy-comparison.png

## 4. Reporting intervals

Parameters:

- Number of sensors: 1
- Initial energy: 1200 J
- Reporting intervals: 60, 300 and 600 s
- Simulation duration: 1205 s
- Sleep mode: disabled and enabled
- Repetitions: 5
- Total runs: 30

```bash
for interval in 60 300 600; do
    for sleep in 0 1; do
        for run in 1 2 3 4 5; do
            name="interval-${interval}s-sleep${sleep}-run${run}"

            ./ns3 run "$EX/iot-energy --numSensors=1 --initialEnergy=1200 --interval=${interval} --duration=1205 --sleep=${sleep} --scalability=0 --RngRun=${run}" \
                > "iot-results/energy-repeat/${name}.log" 2>&1 || break 3

            cp energy.csv \
                "iot-results/energy-repeat/${name}.csv" || break 3
        done
    done
done
```

Statistical analysis:

```bash
python3 "$RES/analyze-interval.py"
```

Archived results:

- interval-all-runs.csv
- interval-summary.csv
- energy-interval-comparison.png
- sleep-comparison.png

## 5. Alarm mechanism

Parameters:

- Number of sensors: 1
- Initial energy: 1200 J
- Pressure sampling interval: 5 s
- Simulation duration: 305 s
- Alarm threshold: 4 bar
- Configurations: 60 s without sleep; 60, 300 and 600 s with sleep
- Repetitions: 5
- Total runs: 20

```bash
for scenario in 60:0 60:1 300:1 600:1; do
    interval="${scenario%:*}"
    sleep="${scenario#*:}"

    for run in 1 2 3 4 5; do
        name="alarm-${interval}s-sleep${sleep}-run${run}"

        ./ns3 run "$EX/iot-alarm --numSensors=1 --initialEnergy=1200 --interval=${interval} --sampleInterval=5 --duration=305 --sleep=${sleep} --RngRun=${run}" \
            > "iot-results/energy-repeat/${name}.log" 2>&1 || break 2

        cp alarm-energy.csv \
            "iot-results/energy-repeat/${name}.csv" || break 2
    done
done
```

Statistical analysis:

```bash
python3 "$RES/analyze-alarm.py"
```

Archived results:

- alarm-all-runs.csv
- alarm-summary.csv

## 6. Scalability

Parameters:

- Number of sensors: 1, 5, 10, 20, 100 and 250
- Initial energy per sensor: 100 J
- Reporting interval: 1 s
- Simulation duration: 60 s
- Sleep mode: disabled
- Repetitions: 5
- Total runs: 30

Reconstructed simulation commands:

```bash
for sensors in 1 5 10 20 100 250; do
    for run in 1 2 3 4 5; do
        ./ns3 run "$EX/iot-energy --numSensors=${sensors} --initialEnergy=100 --interval=1 --duration=60 --sleep=0 --scalability=1 --RngRun=${run}" \
            > "iot-results/scalability-${sensors}-run${run}.log" 2>&1 || break 2
    done
done
```

Archived results:

- scalability-all-runs.csv
- scalability-summary.csv
- scalability-energy.png

## 7. Network experiments

The common configuration uses 20 sensors, 100 J initial
energy per sensor, a 60 s simulation duration and disabled
sleep mode.

The baseline configuration uses a reporting interval of
1 s, static mobility and no background traffic.

The five baseline results are reused from the scalability
experiment with 20 sensors.

The following seven additional configurations are evaluated:

| Scenario | Changed parameter |
|---|---|
| NIST | errorModel=nist |
| YANS | errorModel=yans |
| Constant velocity | mobility=velocity |
| Random walk | mobility=randomwalk |
| Background traffic | backgroundKbps=200 |
| Shorter reporting interval | interval=0.5 |
| Shortest reporting interval | interval=0.1 |

Each configuration uses five repetitions.

Total additional runs: 35.

Reconstructed simulation commands:

```bash
COMMON="--numSensors=20 --initialEnergy=100 --duration=60 --sleep=0 --scalability=1"

for run in 1 2 3 4 5; do
    for model in nist yans; do
        ./ns3 run "$EX/iot-energy $COMMON --interval=1 --errorModel=${model} --RngRun=${run}" \
            > "iot-results/error-${model}-run${run}.log" 2>&1 || break 2
    done
done

for run in 1 2 3 4 5; do
    for model in velocity randomwalk; do
        ./ns3 run "$EX/iot-energy $COMMON --interval=1 --mobility=${model} --RngRun=${run}" \
            > "iot-results/mobility-${model}-run${run}.log" 2>&1 || break 2
    done
done

for run in 1 2 3 4 5; do
    ./ns3 run "$EX/iot-energy $COMMON --interval=1 --backgroundKbps=200 --RngRun=${run}" \
        > "iot-results/congestion-run${run}.log" 2>&1 || break
done

for run in 1 2 3 4 5; do
    for interval in 0.5 0.1; do
        label="${interval/./}"

        ./ns3 run "$EX/iot-energy $COMMON --interval=${interval} --RngRun=${run}" \
            > "iot-results/interval-${label}-run${run}.log" 2>&1 || break 2
    done
done
```

Archived results:

- network-all-runs.csv
- network-summary.csv

## 8. Network congestion

The offered aggregate background traffic rates are
0, 4, 6 and 8 Mbps.

The backgroundKbps parameter specifies the offered rate
per sensor. With 20 sensors, the corresponding values
are 0, 200, 300 and 400 kbps.

The 0 Mbps and 4 Mbps results are reused from the
baseline and network experiments.

Only the 6 Mbps and 8 Mbps configurations require
additional runs.

Total additional runs: 10.

```bash
for rate in 6 8; do
    kbps=$((rate * 1000 / 20))

    for run in 1 2 3 4 5; do
        ./ns3 run "$EX/iot-energy --numSensors=20 --initialEnergy=100 --interval=1 --duration=60 --sleep=0 --scalability=1 --backgroundKbps=${kbps} --RngRun=${run}" \
            > "iot-results/congestion-${rate}mbps-run${run}.log" 2>&1 || break 2
    done
done
```

Archived results:

- congestion-all-runs.csv
- congestion-summary.csv
- congestion.gnuplot
- slika3.png

## 9. Error models at reduced transmission power

Parameters:

- Number of sensors: 20
- Initial energy: 100 J
- Reporting interval: 1 s
- Simulation duration: 60 s
- Sleep mode: disabled
- Transmission power: 6 dBm
- Error models: default, NIST and YANS
- Repetitions: 5
- Total runs: 15

```bash
for model in default nist yans; do
    for run in 1 2 3 4 5; do
        ./ns3 run "$EX/iot-energy --numSensors=20 --initialEnergy=100 --interval=1 --duration=60 --sleep=0 --scalability=1 --errorModel=${model} --ns3::WifiPhy::TxPowerStart=6 --ns3::WifiPhy::TxPowerEnd=6 --RngRun=${run}" \
            > "iot-results/error-weak-${model}-run${run}.log" 2>&1 || break 2
    done
done
```

Statistical analysis:

```bash
python3 "$RES/analyze-error-weak.py"
```

Archived results:

- error-weak-all-runs.csv
- error-weak-summary.csv

## 10. HMAC security overhead

Parameters:

- Number of sensors: 3
- Initial energy per sensor: 1200 J
- Reporting interval: 60 s
- Simulation duration: 305 s
- Sleep mode: enabled
- Pressure sampling interval: 5 s
- Server request time: 20 s
- Security: disabled and enabled
- Repetitions: 5 paired runs
- Total runs: 10

Reconstructed simulation commands:

```bash
for security in 0 1; do
    for run in 1 2 3 4 5; do
        name="hmac${security}-run${run}"

        ./ns3 run "$EX/iot-secure --numSensors=3 --initialEnergy=1200 --interval=60 --duration=305 --sleep=1 --sampleInterval=5 --requestTime=20 --security=${security} --securityTest=0 --RngRun=${run}" \
            > "iot-results/security-repeat/${name}.log" 2>&1 || break 2

        cp secure-energy.csv \
            "iot-results/security-repeat/${name}-energy.csv" || break 2
    done
done
```

Statistical analysis and plotting:

```bash
python3 "$RES/analyze-security.py"
python3 "$RES/plot-security.py"
```

The archived raw HMAC logs and energy traces can also be
used directly without rerunning the simulations:

```bash
cp "$RES"/security-repeat-raw/* iot-results/security-repeat/

python3 "$RES/analyze-security.py"
python3 "$RES/plot-security.py"
```

Archived results:

- security-repeat-raw/
- security-all-runs.csv
- security-summary.csv
- slika_hmac_performanse.png

The energy comparison represents modeled Wi-Fi energy
consumption. The computational cost of HMAC processing
is not explicitly included.

## 11. Energy model validation

Reference: Kuaban et al. (2025), Figure 5.
DOI: 10.3390/s25103137.

The reference power profile was approximately digitized
from the published figure.

The equivalent energy model was calibrated using the
initial cycles and evaluated using separate later intervals.

```bash
./ns3 run "$EX/iot-energy-validation --voltage=3.7 --initialEnergy=26640 --sleepPower=1.8 --activePower=146.7 --activeTime=10.48 --period=24.17 --firstWake=20.58 --duration=210 --output=iot-results/energy-validation/kuaban-fig5-simulation.csv"

python3 "$RES/analyze-validation.py"
```

The validation and plotting scripts require NumPy
and Matplotlib.

The archived simulation output can also be used
without rerunning the validation example:

```bash
cp "$RES/kuaban-fig5-simulation.csv" \
    iot-results/energy-validation/

python3 "$RES/analyze-validation.py"
```

Archived results:

- kuaban-fig5-digitized.csv
- kuaban-fig5-simulation.csv
- validation-cycle-comparison.csv
- validation-summary.txt
- slika_validacija_profil.png
- slika_validacija_baterija.png

This validation concerns an equivalent sleep/active
energy model, not the complete Wi-Fi monitoring system.

## 12. Experimental run count

| Experiment | Unique statistical runs |
|---|---:|
| Battery lifetime | 30 |
| Reporting intervals | 30 |
| Alarm mechanism | 20 |
| Scalability | 30 |
| Additional network configurations | 35 |
| Additional congestion configurations | 10 |
| Reduced-power error models | 15 |
| HMAC security overhead | 10 |
| Total | 180 |

The archived all-runs CSV files contain 195 data rows.
Fifteen rows represent baseline or background traffic
results reused in multiple analyses.

Functional tests and energy validation are separate
from these 180 statistical runs.

## 13. Results and analysis limitations

The published experimental results are stored in
docs/results within the module repository.

The all-runs CSV files contain individual simulation
results. Summary CSV files contain aggregated statistics,
including means and standard deviations.

Dedicated Python analysis scripts are included for
battery lifetime, reporting intervals, alarms, reduced-power
error models, security and energy validation.

Scalability, general network and congestion experiments
include archived individual-run results and statistical
summaries. Separate automated log-processing scripts
for these three groups are not included.

Not all original raw logs are included in the repository.
The simulation commands can be used to regenerate them.

The reconstructed commands have not been rerun as a
complete experimental batch after the final documentation
and example organization changes.

The archived CSV files remain the reference results
reported in the project documentation.

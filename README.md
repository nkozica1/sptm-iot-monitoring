# IoT-Based Critical Infrastructure Monitoring in ns-3

University of Sarajevo<br>
Faculty of Electrical Engineering<br>
Department of Telecommunications<br>
71000 Sarajevo, Bosnia and Herzegovina

**Course:** Simulation of Processes in Telecommunication Networks<br>
**Study programme:** Master's degree in Telecommunications<br>
**Academic year:** 2026/2027

## Authors

- Kerim Đendušić
- Bakir Goran
- Nejra Kozica

## Project Overview

This project implements a custom ns-3 module,
`sptm-iot-monitoring`, for simulating an IoT network
used to monitor water pressure in critical water
supply infrastructure.

The main objectives are to evaluate energy efficiency,
battery lifetime, alarm delivery, network performance
and message authentication.

Sensor nodes periodically transmit pressure measurements
to a central monitoring server using UDP communication.
An alarm is generated when the measured pressure reaches
or exceeds 4 bar.

## System Architecture

```text
IoT Sensor 1 ----\
IoT Sensor 2 -----+--- Wi-Fi Access Point --- P2P --- Monitoring Server
      ...        /
IoT Sensor N ---/
```

The network consists of:

- Configurable number of IoT sensor nodes (1-250).
- IEEE 802.11g wireless communication.
- Wi-Fi access point.
- Point-to-point connection to the monitoring server.
- UDP-based application-layer communication.

The custom module contains four main components:

| Component | Description |
|---|---|
| IoTSensorApp | Pressure measurements, periodic reporting, alarms and responses |
| IoTSensorHeader | Custom 17-byte application header |
| IoTServerApp | Message reception, processing, statistics and requests |
| IoTSecurity | HMAC-SHA256 message authentication and integrity verification |

## Implemented Features

### IoT communication

- Periodic pressure measurements and UDP reporting.
- Custom packet header with sensor ID, sequence number,
  message type and timestamp.
- Measurement, alarm, request and response messages.
- Bidirectional communication between sensors and server.
- Packet reception and delay statistics.

### Energy management

- Battery energy monitoring using the ns-3 energy framework.
- Wi-Fi radio energy consumption modeling.
- Configurable initial battery energy.
- Wi-Fi PHY sleep and wake-up mechanisms.
- Independent pressure sampling.
- Alarm-triggered wake-up.
- Battery depletion and sensor shutdown.
- Comparison of operation with and without sleep mode.

### Security

- HMAC-SHA256 authentication.
- Message integrity verification.
- Sensor-specific authentication keys.
- Rejection of modified and unauthenticated messages.
- Sequence-based replay detection for measurement and
  alarm messages.
- Evaluation of communication and energy overhead.

### Network performance

- Scalability analysis with up to 250 sensors.
- Different reporting intervals.
- Wi-Fi error-rate models.
- Static and mobile network scenarios.
- Background UDP traffic and network congestion.
- Packet delivery ratio, packet loss, delay and energy analysis.

## Requirements

The project was developed and tested using:

- Ubuntu 24.04
- ns-3.42
- C++ compiler with ns-3.42 support
- CMake and Ninja
- OpenSSL development libraries
- Python 3
- NumPy and Matplotlib
- Gnuplot (for selected plots)

NetAnim and Wireshark can optionally be used for
network visualization and packet inspection.

## Installation

Start with a clean ns-3.42 installation.

Install the required system packages on Ubuntu:

```bash
sudo apt update

sudo apt install build-essential cmake ninja-build git patch \
    python3 python3-numpy python3-matplotlib \
    libssl-dev gnuplot
```

Navigate to the ns-3.42 root directory and clone the module:

```bash
git clone -b feature/iot-energy \
    https://github.com/nkozica1/sptm-iot-monitoring.git \
    contrib/sptm-iot-monitoring
```

### Required ns-3 patches

The repository includes three patches addressing issues
encountered during energy management, battery depletion
and scalability experiments.

| Patch | Purpose |
|---|---|
| ns3-42-energy-fix.patch | Energy-model shutdown event handling |
| ns3-42-memory-fix.patch | Removal of obsolete scheduled events |
| ns3-42-sleep-off-fix.patch | Support for the sleep-to-off PHY state transition |

Apply the patches from the ns-3 root directory in the
following order:

```bash
PATCH_DIR=contrib/sptm-iot-monitoring/docs

patch -p1 --dry-run < "$PATCH_DIR/ns3-42-energy-fix.patch"
patch -p1 < "$PATCH_DIR/ns3-42-energy-fix.patch"

patch -p1 --dry-run < "$PATCH_DIR/ns3-42-memory-fix.patch"
patch -p1 < "$PATCH_DIR/ns3-42-memory-fix.patch"

patch -p1 --dry-run < "$PATCH_DIR/ns3-42-sleep-off-fix.patch"
patch -p1 < "$PATCH_DIR/ns3-42-sleep-off-fix.patch"
```

Proceed with each patch only if its dry-run succeeds.
Do not apply the patches again if the corresponding
changes are already present.

The patch changes were verified in the development
environment. A separate clean-installation test has
not been performed.

### Build

From the ns-3 root directory:

```bash
./ns3 configure --enable-examples --enable-tests
./ns3 build
```

## Simulation Examples

All examples are registered in the module's CMake
configuration.

| Example | Purpose |
|---|---|
| iot-basic | Basic Wi-Fi IoT monitoring scenario |
| iot-sensor-test | Sensor application functional test |
| iot-server-test | Server application functional test |
| iot-energy | Energy, battery and network experiments |
| iot-alarm | Alarm generation and sleep/wake-up analysis |
| iot-query | Bidirectional request-response communication |
| iot-secure | Secure IoT communication and HMAC evaluation |
| iot-security-test | Controlled HMAC authentication tests |
| iot-energy-validation | Equivalent energy model validation |

### Basic monitoring scenario

```bash
EX=contrib/sptm-iot-monitoring/examples

./ns3 run "$EX/iot-basic --numSensors=3"
```

### Energy-efficient monitoring

```bash
./ns3 run "$EX/iot-energy --numSensors=1 --initialEnergy=100 --interval=60 --duration=1000 --sleep=1"
```

### Alarm mechanism

```bash
./ns3 run "$EX/iot-alarm --numSensors=1 --initialEnergy=1200 --interval=60 --sampleInterval=5 --duration=305 --sleep=1"
```

### Secure monitoring

```bash
./ns3 run "$EX/iot-secure --numSensors=3 --initialEnergy=1200 --interval=60 --sampleInterval=5 --duration=305 --sleep=1 --requestTime=20 --security=1"
```

The full example paths avoid ambiguity when copies of
the examples also exist in the ns-3 scratch directory.

## Testing

The module includes automated unit tests for:

- Custom header serialization and deserialization.
- Valid HMAC authentication.
- Rejection of modified packets.
- Rejection of packets authenticated with an incorrect key.
- Rejection of unsigned packets.

Run the registered test suite:

```bash
./test.py -s sptm-iot-monitoring
```

Run the standalone functional tests:

```bash
./ns3 run "$EX/iot-sensor-test"
./ns3 run "$EX/iot-server-test"
./ns3 run "$EX/iot-security-test"
```

The unit test suite and standalone functional tests
passed in the development environment.

## Experimental Evaluation

The statistical evaluation consists of 180 unique
simulation runs, with five repetitions per configuration
using RngRun values from 1 to 5.

| Experiment | Unique runs |
|---|---:|
| Battery lifetime | 30 |
| Reporting intervals | 30 |
| Alarm mechanism | 20 |
| Scalability | 30 |
| Additional network configurations | 35 |
| Additional congestion configurations | 10 |
| Reduced-power error models | 15 |
| HMAC security overhead | 10 |
| **Total** | **180** |

Baseline results are reused in related analyses and
are not counted twice.

Functional tests and energy model validation are
separate from the statistical experiments.

The archived results include individual-run CSV files,
statistical summaries, selected raw logs, energy traces,
plots and analysis scripts.

Detailed parameters, simulation commands and analysis
instructions are available in:

[Experimental Reproducibility](docs/REPRODUCIBILITY.md)

## Energy Model Validation

An equivalent sleep/active energy model was evaluated
against a published experimental power profile.

The main reference is Kuaban et al. (2025), Figure 5:

https://doi.org/10.3390/s25103137

The reference profile was approximately digitized
from the published figure. Model parameters were
estimated using the initial cycles and evaluated
using separate later intervals.

The validation compares power profiles and energy
consumption over selected time intervals.

![Energy model power profile](docs/results/slika_validacija_profil.png)

![Energy consumption comparison](docs/results/slika_validacija_baterija.png)

The validation concerns the equivalent energy model,
rather than the complete Wi-Fi monitoring system.

## Security Evaluation

HMAC-SHA256 increases the application packet size
from 64 to 96 bytes.

The security overhead was evaluated through five
paired simulation runs with authentication disabled
and enabled.

![HMAC performance comparison](docs/results/slika_hmac_performanse.png)

The energy results represent modeled Wi-Fi energy
consumption and do not explicitly include the
computational cost of HMAC processing.

## Repository Structure

```text
sptm-iot-monitoring/
├── model/              # Module implementation
├── helper/             # Module helper files
├── examples/           # Simulation scenarios
├── test/               # Automated unit tests
├── doc/                # ns-3 module documentation
├── docs/
│   ├── results/        # Experimental data, plots and scripts
│   ├── REPRODUCIBILITY.md
│   └── *.patch         # Required ns-3 patches
├── CMakeLists.txt
└── README.md
```

## Documentation

- [Module documentation](doc/sptm-iot-monitoring.rst)
- [Experimental reproducibility](docs/REPRODUCIBILITY.md)
- [Experimental results](docs/results/)

## Model Limitations

- Pressure measurements are generated within the simulation.
- The model does not simulate physical hydraulic processes.
- Energy consumption is primarily modeled at the Wi-Fi
  radio level.
- Sensor hardware and HMAC computational energy costs
  are not explicitly modeled.
- HMAC provides authentication and integrity, not encryption.
- Production-grade key distribution and management are
  outside the project scope.
- The reference energy profile was approximately digitized
  from a published figure.
- The complete experimental batch has not been repeated
  after the final documentation and example organization
  changes.

## Implementation Status

The module implementation, functional testing,
statistical evaluation and energy model validation
have been completed.

This repository was developed as an academic research
project at the Faculty of Electrical Engineering,
University of Sarajevo.

SPTM IoT Monitoring Module
--------------------------

Model Description
*****************

The sptm-iot-monitoring module implements an IoT-based water pressure
monitoring system for ns-3.42. The system models wireless sensors that
periodically transmit pressure measurements to a central server and
generate alarms when the pressure reaches or exceeds 4 bar.

Design
======

The module consists of four main components:

* ``IoTSensorApp``: pressure monitoring, periodic reporting,
  alarm generation and responses to server requests.
* ``IoTServerApp``: packet reception, message processing,
  authentication and collection of statistics.
* ``IoTSensorHeader``: a custom 17-byte header containing the
  sensor identifier, sequence number, message type and timestamp.
* ``IoTSecurity``: HMAC-SHA256 message authentication and integrity
  verification using OpenSSL.

The network topology consists of IEEE 802.11g wireless sensors,
a Wi-Fi access point and a server connected through a point-to-point
link. Application messages are transmitted using UDP.

Energy Management
=================

The simulation scenarios support battery energy monitoring,
Wi-Fi sleep and wake-up operation, alarm-triggered wake-up
and device shutdown when the configured energy threshold is reached.

Security
========

The security mechanism uses HMAC-SHA256 with a 32-byte
authentication tag. The server verifies message authenticity
and integrity. Sequence numbers are used for replay detection
of measurement and alarm messages.

Scope and Limitations
=====================

The model uses simulated pressure measurements rather than
measurements from physical sensors.

Energy consumption is evaluated using simulation models.
The computational energy cost of HMAC processing is not
explicitly modeled.

HMAC provides authentication and integrity but does not
provide message confidentiality. Production-grade key
distribution and management are outside the project scope.

The energy validation evaluates an equivalent sleep and
active power model rather than the complete wireless system.

Usage
*****

The module requires ns-3.42 and OpenSSL Crypto.
Installation instructions and required ns-3 patches are
described in the repository README.

Examples
========

* ``iot-basic``: basic wireless IoT monitoring topology.
* ``iot-sensor-test``: sensor application demonstration.
* ``iot-server-test``: sensor-server communication demonstration.
* ``iot-energy``: energy consumption and network experiments.
* ``iot-alarm``: alarm generation and wake-up behavior.
* ``iot-query``: bidirectional sensor-server communication.
* ``iot-secure``: authenticated IoT communication.
* ``iot-security-test``: HMAC authentication verification.
* ``iot-energy-validation``: equivalent energy model validation.

Output
======

The simulation scenarios provide packet statistics, transmission
delays, alarm counts and energy consumption data.

Experimental results, statistical summaries, analysis scripts
and generated figures are available in ``docs/results``.

Validation
**********

The module includes automated unit tests for custom header
serialization and deserialization, and HMAC-SHA256
authentication and integrity verification.

The security tests cover valid messages, modified messages,
incorrect keys and unsigned messages.

Experimental evaluation includes battery lifetime, reporting
intervals, alarm behavior, scalability, network conditions
and security overhead.

The equivalent energy model is evaluated against a published
reference power consumption profile using separate calibration
and evaluation intervals.

The unit tests can be executed from the ns-3 root directory::

    ./test.py -s sptm-iot-monitoring

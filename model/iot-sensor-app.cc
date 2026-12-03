
#include "iot-sensor-app.h"
#include "iot-sensor-header.h"
#include "iot-security.h" 

#include "ns3/log.h"
#include "ns3/packet.h"
#include "ns3/simulator.h"
#include "ns3/udp-socket-factory.h"
#include "ns3/inet-socket-address.h"

#include <vector>
#include <iostream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("IoTSensorApp");
NS_OBJECT_ENSURE_REGISTERED(IoTSensorApp);

TypeId
IoTSensorApp::GetTypeId()
{
    static TypeId tid = TypeId("ns3::IoTSensorApp")
        .SetParent<Application>()
        .SetGroupName("Applications")
        .AddConstructor<IoTSensorApp>();

    return tid;
}

IoTSensorApp::IoTSensorApp()
    : m_socket(nullptr),
      m_serverPort(0),
      m_interval(Seconds(1.0)),
      m_packetSize(64),
      m_sensorId(0),
      m_sequence(0),
      m_running(false)
{
}

IoTSensorApp::~IoTSensorApp()
{
}

void
IoTSensorApp::Setup(Ipv4Address serverAddress,
                    uint16_t serverPort,
                    Time interval,
                    uint32_t packetSize,
                    uint32_t sensorId)
{
    m_serverAddress = serverAddress;
    m_serverPort = serverPort;
    m_interval = interval;
    m_packetSize = packetSize;
    m_sensorId = sensorId;
}

void
IoTSensorApp::StartApplication()
{
    if (!m_powerAvailable)
    {
        return;
    }

    m_running = true;
    m_sequence = 0;

    if (!m_socket)
    {
        m_socket = Socket::CreateSocket(
            GetNode(),
            UdpSocketFactory::GetTypeId()
        );

        if (m_socket->Bind() == -1)
        {
            NS_FATAL_ERROR("IoT sensor: UDP Bind failed");
        }

        if (m_socket->Connect(
                InetSocketAddress(m_serverAddress,
                                  m_serverPort)) == -1)
        {
            NS_FATAL_ERROR("IoT sensor: UDP Connect failed");
        }
    }

    if (m_independentSampling)
    {
        m_socket->SetRecvCallback(
            MakeCallback(&IoTSensorApp::HandleRequest, this)
        );

        m_samplingStart = Simulator::Now();
        SamplePressure();
    }

    m_sendEvent = Simulator::ScheduleNow(
        &IoTSensorApp::SendPacket,
        this
    );
}

void
IoTSensorApp::StopApplication()
{
    m_running = false;

    Simulator::Cancel(m_sampleEvent);
    Simulator::Cancel(m_alarmEvent);
    Simulator::Cancel(m_wakeEvent);
    Simulator::Cancel(m_sleepEvent);

    if (m_independentSampling && !m_sleepRadio.IsNull())
    {
        m_sleepRadio();
    }

    if (m_sendEvent.IsPending())
    {
        Simulator::Cancel(m_sendEvent);
    }

    if (m_socket)
    {
        m_socket->Close();
        m_socket = nullptr;
    }
}

void
IoTSensorApp::SendPacket()
{
    if (!m_running || !m_socket)
    {
        return;
    }

    if (m_independentSampling)
    {
        KeepRadioAwake(Seconds(1));
        SendMeasurement(m_latestPressure, false);
    }
    else
    {
        uint32_t pressure = 3000 + (m_sequence % 5) * 400;
        SendMeasurement(pressure, pressure >= 4000);
    }

    ScheduleNextPacket();
}

void
IoTSensorApp::SendMeasurement(uint32_t pressureMilliBar,
                              bool isAlarm,
                              uint32_t requestId)
{
    if (!m_running || !m_socket || !m_powerAvailable)
    {
        return;
    }

    // Kreiranje IoT zaglavlja
    IoTSensorHeader header;

    header.SetSensorId(m_sensorId);
    header.SetSequence(
        requestId != 0 ? requestId : m_sequence
    );

    header.SetMessageType(
        requestId != 0
            ? IoTSensorHeader::RESPONSE
            : (isAlarm ? IoTSensorHeader::ALARM
                       : IoTSensorHeader::MEASUREMENT)
    );

    uint64_t timestampNs =
        static_cast<uint64_t>(
            Simulator::Now().GetNanoSeconds()
        );

    header.SetTimestamp(timestampNs);

    uint32_t headerSize = header.GetSerializedSize();

    // Potrebna su jos 4 bajta za vrijednost pritiska
    if (m_packetSize < headerSize + 4)
    {
        NS_FATAL_ERROR(
            "IoT sensor: PacketSize must be at least "
            << headerSize + 4 << " bytes"
        );
    }

    uint32_t payloadSize = m_packetSize - headerSize;

    // Simulirani podatak pritiska zapisujemo u
    // prva cetiri bajta payload-a (network byte order).
    std::vector<uint8_t> payload(payloadSize, 0);

    payload[0] = (pressureMilliBar >> 24) & 0xFF;
    payload[1] = (pressureMilliBar >> 16) & 0xFF;
    payload[2] = (pressureMilliBar >> 8) & 0xFF;
    payload[3] = pressureMilliBar & 0xFF;

    Ptr<Packet> packet =
        Create<Packet>(payload.data(), payloadSize);

    // Dodajemo nase IoT zaglavlje
    packet->AddHeader(header);

    if (!m_securityKey.empty())
    {
        IoTSecurity::Sign(packet, m_securityKey);
    }

    int sent = m_socket->Send(packet);

    if (sent >= 0)
    {
        NS_LOG_INFO(
            "Time: " << Simulator::Now().GetSeconds()
            << " s | Sensor: " << m_sensorId
            << " | Sequence: " << m_sequence
            << " | Pressure: "
            << pressureMilliBar / 1000.0
            << " bar | Type: "
            << (isAlarm ? "ALARM" : "MEASUREMENT")
            << " | Sent: " << sent << " bytes"
        );
    }
    else
    {
        NS_LOG_WARN(
            "Sensor " << m_sensorId
            << " failed to send packet "
            << m_sequence
        );
    }

    if (requestId == 0)
    {
        m_sequence++;
    }
}

void
IoTSensorApp::ScheduleNextPacket()
{
    if (m_running && m_interval.IsStrictlyPositive())
    {
        if (m_independentSampling &&
            !m_wakeRadio.IsNull() &&
            m_interval > Seconds(3))
        {
            m_wakeEvent = Simulator::Schedule(
                m_interval - Seconds(2),
                &IoTSensorApp::KeepRadioAwake,
                this,
                Seconds(3)
            );
        }

        m_sendEvent = Simulator::Schedule(
            m_interval,
            &IoTSensorApp::SendPacket,
            this
        );
    }
}

void
IoTSensorApp::EnableIndependentSampling(
    Time sampleInterval,
    Callback<void> wakeRadio,
    Callback<void> sleepRadio)
{
    m_independentSampling = true;
    m_sampleInterval = sampleInterval;
    m_wakeRadio = wakeRadio;
    m_sleepRadio = sleepRadio;
}

void
IoTSensorApp::SamplePressure()
{
    if (!m_running || !m_powerAvailable)
    {
        return;
    }

    m_latestPressure = ReadPressure();

    bool critical = m_latestPressure >= 4000;

    // Jedan alarm pri svakom novom prelasku praga.
    if (critical && !m_alarmActive)
    {
        m_detectedAlarms++;

        std::cout << "ALARM DETECTED | Sensor: "
                  << m_sensorId
                  << " | Time: "
                  << Simulator::Now().GetSeconds()
                  << " s | Pressure: "
                  << m_latestPressure / 1000.0
                  << " bar" << std::endl;

        Time delay = m_wakeRadio.IsNull()
                     ? Seconds(0) : Seconds(2);

        KeepRadioAwake(delay + Seconds(1));

        m_alarmEvent = Simulator::Schedule(
            delay,
            &IoTSensorApp::SendAlarm,
            this,
            m_latestPressure,
            Simulator::Now()
        );
    }

    m_alarmActive = critical;

    m_sampleEvent = Simulator::Schedule(
        m_sampleInterval,
        &IoTSensorApp::SamplePressure,
        this
    );
}

void
IoTSensorApp::SendAlarm(uint32_t pressure, Time detected)
{
    if (!m_running || !m_powerAvailable)
    {
        return;
    }

    std::cout << "ALARM TX | Sensor: "
              << m_sensorId
              << " | Sequence: " << m_sequence
              << " | Detected: " << detected.GetSeconds()
              << " s | Time: "
              << Simulator::Now().GetSeconds()
              << " s" << std::endl;

    SendMeasurement(pressure, true);
}

void
IoTSensorApp::KeepRadioAwake(Time hold)
{
    if (!m_running || !m_powerAvailable ||
        m_wakeRadio.IsNull())
    {
        return;
    }

    m_wakeRadio();

    Time until = Simulator::Now() + hold;

    if (until > m_awakeUntil)
    {
        Simulator::Cancel(m_sleepEvent);
        m_awakeUntil = until;

        m_sleepEvent = Simulator::Schedule(
            hold,
            &IoTSensorApp::SleepRadio,
            this
        );
    }
}

void
IoTSensorApp::SleepRadio()
{
    if (m_running && m_powerAvailable &&
        !m_sleepRadio.IsNull())
    {
        m_sleepRadio();
    }
}

void
IoTSensorApp::ShutdownForEnergy()
{
    m_powerAvailable = false;
    StopApplication();
}

uint32_t
IoTSensorApp::ReadPressure() const
{
    int64_t phase =
        (Simulator::Now() - m_samplingStart).GetNanoSeconds()
        % Seconds(120).GetNanoSeconds();

    return
        (phase >= Seconds(30).GetNanoSeconds() &&
         phase < Seconds(50).GetNanoSeconds())
        ? 4600 : 3200;
}

void
IoTSensorApp::HandleRequest(Ptr<Socket> socket)
{
    Address from;
    Ptr<Packet> packet;

    while ((packet = socket->RecvFrom(from)))
    {
        if (!m_running || !m_powerAvailable)
        {
            continue;
        }

        if (!InetSocketAddress::IsMatchingType(from))
        {
            continue;
        }

        InetSocketAddress sender =
            InetSocketAddress::ConvertFrom(from);

        if (sender.GetIpv4() != m_serverAddress ||
            sender.GetPort() != m_serverPort)
        {
            continue;
        }

        if (!m_securityKey.empty() &&
            !IoTSecurity::VerifyAndRemove(
                packet, m_securityKey))
        {
            m_rejectedAuthentication++;

            std::cout << "SECURITY REJECT | Sensor: "
                      << m_sensorId
                      << " | Invalid authentication"
                      << std::endl;

            continue;
        }

        IoTSensorHeader header;

        if (packet->GetSize() < header.GetSerializedSize())
        {
            continue;
        }

        packet->RemoveHeader(header);

        if (header.GetMessageType() != IoTSensorHeader::REQUEST ||
            header.GetSensorId() != m_sensorId ||
            header.GetSequence() == 0)
        {
            continue;
        }

        uint32_t requestId = header.GetSequence();

        // Novo ocitavanje trenutnog pritiska
        uint32_t pressure;

        if (!m_securityKey.empty())
        {
            if (requestId < m_lastRequestId)
            {
                std::cout << "OLD REQUEST REJECTED | Sensor: "
                          << m_sensorId << std::endl;
                continue;
            }

            if (requestId == m_lastRequestId)
            {
                // Ponovni zahtjev dobija prethodno
                // ocitanje, bez novog mjerenja.
                pressure = m_cachedResponsePressure;
            }
            else
            {
                pressure = ReadPressure();
                m_lastRequestId = requestId;
                m_cachedResponsePressure = pressure;
            }
        }
        else
        {
            pressure = ReadPressure();
        }

        KeepRadioAwake(Seconds(1));

        std::cout << "REQUEST RX | Sensor: "
                  << m_sensorId
                  << " | Request ID: " << requestId
                  << " | Time: "
                  << Simulator::Now().GetSeconds()
                  << " s" << std::endl;

        SendMeasurement(pressure, false, requestId);

        std::cout << "RESPONSE GENERATED | Sensor: "
                  << m_sensorId
                  << " | Pressure: " << pressure / 1000.0
                  << " bar | Time: "
                  << Simulator::Now().GetSeconds()
                  << " s" << std::endl;
    }
}

} // namespace ns3

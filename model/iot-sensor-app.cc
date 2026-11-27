
#include "iot-sensor-app.h"
#include "iot-sensor-header.h"

#include "ns3/log.h"
#include "ns3/packet.h"
#include "ns3/simulator.h"
#include "ns3/udp-socket-factory.h"
#include "ns3/inet-socket-address.h"

#include <vector>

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

    m_sendEvent = Simulator::ScheduleNow(
        &IoTSensorApp::SendPacket,
        this
    );
}

void
IoTSensorApp::StopApplication()
{
    m_running = false;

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

    // Simulirane vrijednosti pritiska vode.
    // Pet vrijednosti ponavlja se ciklicno:
    // 3.0, 3.4, 3.8, 4.2 i 4.6 bar.

    const uint32_t pressureMilliBar =
        3000 + (m_sequence % 5) * 400;

    // Kriticni prag: 4.0 bar
    const uint32_t thresholdMilliBar = 4000;

    bool isAlarm =
        pressureMilliBar >= thresholdMilliBar;

    // Kreiranje IoT zaglavlja
    IoTSensorHeader header;

    header.SetSensorId(m_sensorId);
    header.SetSequence(m_sequence);

    header.SetMessageType(
        isAlarm
            ? IoTSensorHeader::ALARM
            : IoTSensorHeader::MEASUREMENT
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

    m_sequence++;

    ScheduleNextPacket();
}

void
IoTSensorApp::ScheduleNextPacket()
{
    if (m_running && m_interval.IsStrictlyPositive())
    {
        m_sendEvent = Simulator::Schedule(
            m_interval,
            &IoTSensorApp::SendPacket,
            this
        );
    }
}

} // namespace ns3

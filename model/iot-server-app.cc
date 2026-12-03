
#include "iot-server-app.h"
#include "iot-sensor-header.h"
#include "iot-security.h" 

#include "ns3/log.h"
#include "ns3/packet.h"
#include "ns3/simulator.h"
#include "ns3/udp-socket-factory.h"
#include "ns3/inet-socket-address.h"

#include <iostream>
#include <cstdint>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("IoTServerApp");
NS_OBJECT_ENSURE_REGISTERED(IoTServerApp);

TypeId
IoTServerApp::GetTypeId()
{
    static TypeId tid = TypeId("ns3::IoTServerApp")
        .SetParent<Application>()
        .SetGroupName("Applications")
        .AddConstructor<IoTServerApp>();

    return tid;
}

IoTServerApp::IoTServerApp()
    : m_socket(nullptr),
      m_port(0),
      m_receivedPackets(0),
      m_receivedBytes(0),
      m_receivedAlarms(0)
{
}

IoTServerApp::~IoTServerApp()
{
}

void
IoTServerApp::Setup(uint16_t port)
{
    m_port = port;
}

void
IoTServerApp::StartApplication()
{
    if (!m_socket)
    {
        m_socket = Socket::CreateSocket(
            GetNode(),
            UdpSocketFactory::GetTypeId()
        );

        InetSocketAddress local(
            Ipv4Address::GetAny(),
            m_port
        );

        if (m_socket->Bind(local) == -1)
        {
            NS_FATAL_ERROR("IoT server: UDP Bind failed");
        }

        m_socket->SetRecvCallback(
            MakeCallback(&IoTServerApp::HandleRead, this)
        );
    }

    std::cout << "IoT server started on port "
              << m_port << std::endl;
}

void
IoTServerApp::StopApplication()
{
    if (m_socket)
    {
        m_socket->Close();
        m_socket = nullptr;
    }

    std::cout << "\n===== IOT SERVER RESULTS =====\n"
              << "Received packets: "
              << m_receivedPackets << "\n"
              << "Received bytes: "
              << m_receivedBytes << "\n"
              << "Received alarms: "
              << m_receivedAlarms << "\n"
              << "==============================\n";
}

void
IoTServerApp::HandleRead(Ptr<Socket> socket)
{
    Address from;
    Ptr<Packet> packet;

    while ((packet = socket->RecvFrom(from)))
    {
        uint32_t packetSize = packet->GetSize();

        if (!m_sensorKeys.empty())
        {
            IoTSensorHeader candidate;

            if (packetSize <
                candidate.GetSerializedSize() +
                4 + IoTSecurity::TAG_SIZE)
            {
                m_rejectedAuthentication++;

                std::cout << "SECURITY REJECT | "
                          << "Packet too small"
                          << std::endl;

                continue;
            }

            // ID se koristi samo za odabir kljuca.
            // Podaci jos nisu autentifikovani.
            packet->PeekHeader(candidate);

            auto key =
                m_sensorKeys.find(candidate.GetSensorId());

            if (key == m_sensorKeys.end() ||
                !IoTSecurity::VerifyAndRemove(
                    packet, key->second))
            {
                m_rejectedAuthentication++;

                std::cout << "SECURITY REJECT | Sensor: "
                          << candidate.GetSensorId()
                          << " | Invalid authentication"
                          << std::endl;

                continue;
            }
        }

        IoTSensorHeader header;

        // Paket mora sadrzavati zaglavlje i
        // najmanje 4 bajta za pritisak
        if (packet->GetSize() < header.GetSerializedSize() + 4)
        {
            NS_LOG_WARN("Received packet is too small");
            continue;
        }

        // Citanje IoT zaglavlja
        packet->RemoveHeader(header);

        uint32_t sensorId = header.GetSensorId();
        uint32_t sequence = header.GetSequence();
        uint8_t messageType = header.GetMessageType();

        // Citanje pritiska iz prva 4 bajta payload-a
        uint8_t pressureBytes[4];

        packet->CopyData(pressureBytes, 4);

        uint32_t pressureMilliBar =
            (static_cast<uint32_t>(pressureBytes[0]) << 24) |
            (static_cast<uint32_t>(pressureBytes[1]) << 16) |
            (static_cast<uint32_t>(pressureBytes[2]) << 8) |
            static_cast<uint32_t>(pressureBytes[3]);

        double pressureBar = pressureMilliBar / 1000.0;

        // Racunanje kasnjenja
        Time sendTime = NanoSeconds(header.GetTimestamp());
        Time delay = Simulator::Now() - sendTime;

        if (messageType != IoTSensorHeader::MEASUREMENT &&
            messageType != IoTSensorHeader::ALARM &&
            messageType != IoTSensorHeader::RESPONSE)
        {
            continue;
        }

        if (messageType == IoTSensorHeader::RESPONSE)
        {
            auto pending = m_pending.find(sensorId);
            auto peer = m_sensorAddresses.find(sensorId);

            if (pending == m_pending.end() ||
                pending->second.id != sequence ||
                peer == m_sensorAddresses.end() ||
                !(peer->second == from))
            {
                continue;
            }

            double responseTime =
                (Simulator::Now() - pending->second.created)
                .GetSeconds();

            std::cout << "REQUEST COMPLETED | Sensor: "
                      << sensorId
                      << " | Request ID: " << sequence
                      << " | Attempts: "
                      << pending->second.attempts
                      << " | Response time: "
                      << responseTime << " s"
                      << std::endl;

            m_receivedResponses++;
            m_pending.erase(pending);
        }
        else
        {
            if (!m_sensorKeys.empty())
            {
                auto last = m_lastSequence.find(sensorId);

                if (last != m_lastSequence.end() &&
                    sequence <= last->second)
                {
                    m_rejectedReplay++;

                    std::cout << "REPLAY REJECT | Sensor: "
                              << sensorId
                              << " | Sequence: "
                              << sequence
                              << std::endl;

                    continue;
                }

                m_lastSequence[sensorId] = sequence;
            }

            m_sensorAddresses[sensorId] = from;
        }

        // Evidencija paketa
        m_receivedPackets++;
        m_receivedBytes += packetSize;

        if (messageType == IoTSensorHeader::ALARM)
        {
            m_receivedAlarms++;
        }

        // Ispis rezultata
        std::cout
            << "Time: "
            << Simulator::Now().GetSeconds()
            << " s | Sensor: "
            << sensorId
            << " | Sequence: "
            << sequence
            << " | Pressure: "
            << pressureBar
            << " bar | Type: "
            << (messageType == IoTSensorHeader::ALARM
                    ? "ALARM"
                    : (messageType == IoTSensorHeader::RESPONSE
                        ? "RESPONSE" : "MEASUREMENT"))
            << " | Size: "
            << packetSize
            << " B | Delay: "
            << delay.GetSeconds() * 1000.0
            << " ms"
            << std::endl;

        // Ponovi zahtjev kada senzor ponovo komunicira
        if (messageType != IoTSensorHeader::RESPONSE)
        {
            SendPendingRequest(sensorId);
        }
    }
}

uint32_t
IoTServerApp::GetReceivedPackets() const
{
    return m_receivedPackets;
}

uint64_t
IoTServerApp::GetReceivedBytes() const
{
    return m_receivedBytes;
}

uint32_t
IoTServerApp::GetReceivedAlarms() const
{
    return m_receivedAlarms;
}

void
IoTServerApp::RequestMeasurement(uint32_t sensorId)
{
    if (m_pending.count(sensorId))
    {
        return;
    }

    m_pending.emplace(
        sensorId,
        PendingRequest{
            m_nextRequestId++,
            Simulator::Now(),
            0
        }
    );

    std::cout << "REQUEST CREATED | Sensor: "
              << sensorId
              << " | Time: "
              << Simulator::Now().GetSeconds()
              << " s" << std::endl;

    SendPendingRequest(sensorId);
}

void
IoTServerApp::SendPendingRequest(uint32_t sensorId)
{
    auto pending = m_pending.find(sensorId);
    auto peer = m_sensorAddresses.find(sensorId);

    if (!m_socket ||
        pending == m_pending.end() ||
        peer == m_sensorAddresses.end())
    {
        return;
    }

    IoTSensorHeader header;

    header.SetSensorId(sensorId);
    header.SetSequence(pending->second.id);
    header.SetMessageType(IoTSensorHeader::REQUEST);
    header.SetTimestamp(
        Simulator::Now().GetNanoSeconds()
    );

    Ptr<Packet> packet =
        Create<Packet>(64 - header.GetSerializedSize());

    packet->AddHeader(header);

    if (!m_sensorKeys.empty())
    {
        auto key = m_sensorKeys.find(sensorId);

        if (key == m_sensorKeys.end())
        {
            return;
        }

        IoTSecurity::Sign(packet, key->second);
    }

    int sent = m_socket->SendTo(
        packet, 0, peer->second
    );

    pending->second.attempts++;

    std::cout << "REQUEST TX | Sensor: "
              << sensorId
              << " | Request ID: "
              << pending->second.id
              << " | Attempt: "
              << pending->second.attempts
              << " | Time: "
              << Simulator::Now().GetSeconds()
              << " s | Socket accepted: "
              << (sent >= 0)
              << std::endl;
}

} // namespace ns3

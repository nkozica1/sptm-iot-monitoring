#include "ns3/energy-module.h"
#include "ns3/wifi-radio-energy-model-helper.h"
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/sptm-iot-monitoring-module.h"

#include <iostream>
#include <vector>
#include <string>
#include "ns3/iot-security.h"
#include "ns3/iot-sensor-header.h" 
#include <cmath>
#include <fstream>
#include <iomanip>

using namespace ns3;
using namespace ns3::energy;
NS_LOG_COMPONENT_DEFINE("IoTSecure");

static void
EnterSleep(Ptr<WifiPhy> phy, uint32_t sensorId)
{
    if (phy->IsStateOff() || phy->IsStateSleep())
    {
        return;
    }

    phy->SetSleepMode();

    std::cout << "SLEEP REQUEST | Sensor: "
              << sensorId
              << " | Time: "
              << Simulator::Now().GetSeconds()
              << " s" << std::endl;
}

static void
WakeUp(Ptr<WifiPhy> phy, uint32_t sensorId)
{
    if (phy->IsStateOff())
    {
        return;
    }

    if (phy->IsStateSleep())
    {
        phy->ResumeFromSleep();

        std::cout << "WAKE UP | Sensor: "
                  << sensorId
                  << " | Time: "
                  << Simulator::Now().GetSeconds()
                  << " s" << std::endl;
    }
}

static std::ofstream energyFile;

static void
RemainingEnergyTrace(uint32_t sensorId,
                     double oldValue,
                     double newValue)
{
    energyFile << Simulator::Now().GetSeconds()
               << "," << sensorId
               << "," << newValue
               << "\n";
}

static void
SwitchSensorOff(Ptr<WifiPhy> phy,
                uint32_t sensorId,
                Ptr<IoTSensorApp> sensor)
{
    phy->SetOffMode();
    sensor->ShutdownForEnergy();

    std::cout << "BATTERY DEPLETED | Sensor: "
              << sensorId
              << " | Time: "
              << Simulator::Now().GetSeconds()
              << " s | PHY OFF: "
              << phy->IsStateOff()
              << std::endl;
}

static void
OnEnergyDepleted(Ptr<WifiPhy> phy,
                 uint32_t sensorId,
                 Ptr<IoTSensorApp> sensor)
{
    Simulator::ScheduleNow(
        &SwitchSensorOff, phy, sensorId, sensor
    );
}


static Ptr<Packet>
MakeSecurityTestPacket(
    uint32_t sequence,
    uint8_t messageType,
    uint32_t pressure,
    const std::string& key)
{
    IoTSensorHeader header;

    header.SetSensorId(1000);
    header.SetSequence(sequence);
    header.SetMessageType(messageType);
    header.SetTimestamp(
        Simulator::Now().GetNanoSeconds()
    );

    std::vector<uint8_t> payload(47, 0);

    payload[0] = (pressure >> 24) & 0xFF;
    payload[1] = (pressure >> 16) & 0xFF;
    payload[2] = (pressure >> 8) & 0xFF;
    payload[3] = pressure & 0xFF;

    Ptr<Packet> packet =
        Create<Packet>(
            payload.data(),
            payload.size()
        );

    packet->AddHeader(header);

    if (!key.empty())
    {
        IoTSecurity::Sign(packet, key);
    }

    return packet;
}

static void
SendSecurityTestPacket(
    Ptr<Socket> socket,
    Ptr<Packet> packet,
    std::string label)
{
    int sent = socket->Send(packet);

    std::cout << "SECURITY TEST TX | "
              << label
              << " | Time: "
              << Simulator::Now().GetSeconds()
              << " s | Sent: "
              << sent << " B"
              << std::endl;
}

static void
CloseSecurityTestSocket(Ptr<Socket> socket)
{
    socket->Close();
}

static void
RunSecurityTest(
    Ptr<Node> node,
    Ipv4Address serverAddress)
{
    const std::string key =
        "SPTM-IOT-SECURITY-TEST-KEY";

    Ptr<Socket> socket =
        Socket::CreateSocket(
            node,
            UdpSocketFactory::GetTypeId()
        );

    NS_ABORT_MSG_IF(
        socket->Bind() == -1,
        "Test socket bind failed"
    );

    NS_ABORT_MSG_IF(
        socket->Connect(
            InetSocketAddress(serverAddress, 9000)
        ) == -1,
        "Test socket connect failed"
    );

    // 1. Ispravna autentifikovana poruka

    Ptr<Packet> valid =
        MakeSecurityTestPacket(
            1,
            IoTSensorHeader::MEASUREMENT,
            3200,
            key
        );

    // 2. Izmijenjena alarmna poruka

    Ptr<Packet> original =
        MakeSecurityTestPacket(
            2,
            IoTSensorHeader::ALARM,
            4600,
            key
        );

    std::vector<uint8_t> bytes(
        original->GetSize()
    );

    original->CopyData(
        bytes.data(),
        bytes.size()
    );

    // Promjena pritiska na 6000 mbar,
    // bez ponovnog izracunavanja HMAC-a.

    bytes[19] = 0x17;
    bytes[20] = 0x70;

    Ptr<Packet> modified =
        Create<Packet>(
            bytes.data(),
            bytes.size()
        );

    // 3. Poruka sa pogresnim kljucem

    Ptr<Packet> wrongKey =
        MakeSecurityTestPacket(
            3,
            IoTSensorHeader::ALARM,
            6000,
            "WRONG-TEST-KEY"
        );

    // 4. Poruka bez autentifikacije

    Ptr<Packet> unsignedPacket =
        MakeSecurityTestPacket(
            4,
            IoTSensorHeader::ALARM,
            6000,
            ""
        );

    SendSecurityTestPacket(
        socket,
        valid->Copy(),
        "VALID"
    );

    // Ponovno slanje potpuno iste poruke

    Simulator::Schedule(
        Seconds(1),
        &SendSecurityTestPacket,
        socket,
        valid->Copy(),
        std::string("REPLAY")
    );

    Simulator::Schedule(
        Seconds(2),
        &SendSecurityTestPacket,
        socket,
        modified,
        std::string("MODIFIED")
    );

    Simulator::Schedule(
        Seconds(3),
        &SendSecurityTestPacket,
        socket,
        wrongKey,
        std::string("WRONG KEY")
    );

    Simulator::Schedule(
        Seconds(4),
        &SendSecurityTestPacket,
        socket,
        unsignedPacket,
        std::string("UNSIGNED")
    );

    Simulator::Schedule(
        Seconds(5),
        &CloseSecurityTestSocket,
        socket
    );
}


int
main(int argc, char* argv[])
{
    // Broj senzora u pocetnom testu
    uint32_t numSensors = 3;
double initialEnergy = 1200.0;
    double interval = 60.0;
    double duration = 305.0;
    bool sleepEnabled = false;
    double sampleInterval = 5.0;
    double requestTime = 20.0;
    bool securityEnabled = true;
    bool securityTest = false;
    CommandLine cmd(__FILE__);
    cmd.AddValue("numSensors", "Broj IoT senzora", numSensors);
   cmd.AddValue("initialEnergy",
             "Pocetna energija baterije u J",
             initialEnergy);
    cmd.AddValue("interval", "Interval slanja u sekundama", interval);
    cmd.AddValue("duration", "Trajanje simulacije u sekundama", duration);
    cmd.AddValue("sleep",
                 "Enable Wi-Fi PHY sleep mode",
                 sleepEnabled);

    cmd.AddValue("sampleInterval",
                 "Interval mjerenja pritiska u sekundama",
                 sampleInterval);

    cmd.AddValue("requestTime",
                 "Vrijeme zahtjeva servera u sekundama",
                 requestTime);

    cmd.AddValue(
        "security",
        "Enable HMAC-SHA256 authentication",
        securityEnabled
    );

    cmd.AddValue(
        "securityTest",
        "Enable controlled security test messages",
        securityTest
    );

    cmd.Parse(argc, argv);

    NS_ABORT_MSG_IF(
        securityTest && (sleepEnabled || duration < 18),
        "Security test requires sleep=0 and duration>=18"
    );

    NS_ABORT_MSG_IF(
        !std::isfinite(requestTime) ||
        requestTime < 0.5 ||
        requestTime >= duration - 2.5,
        "Neispravno vrijeme zahtjeva"
    );

    NS_ABORT_MSG_IF(
        !std::isfinite(sampleInterval) ||
        sampleInterval <= 0 ||
        !Seconds(sampleInterval).IsStrictlyPositive(),
        "Neispravan interval uzorkovanja"
    );

    NS_ABORT_MSG_IF(
        sleepEnabled && interval <= 3.0,
        "Sleep mode requires interval > 3 seconds"
    );

    if (!std::isfinite(interval) || interval <= 0.0 ||
        !std::isfinite(duration) || duration <= 0.0 ||
        !std::isfinite(initialEnergy) || initialEnergy <= 0.0)
    {
        NS_FATAL_ERROR("Neispravni parametri simulacije");
    }

    if (numSensors == 0 || numSensors > 250)
    {
        NS_FATAL_ERROR("Broj senzora mora biti od 1 do 250");
    }

    Time reportInterval = Seconds(interval);
    Time sensorStop = Seconds(duration - 2.5);

    NS_ABORT_MSG_IF(
        !reportInterval.IsStrictlyPositive() ||
        sensorStop <= Seconds(2.0 + 0.1 * (numSensors - 1)),
        "Interval ili trajanje simulacije nisu odgovarajuci"
    );

    uint64_t expectedPackets = 0;

    // 1. Kreiranje cvorova
    NodeContainer sensors;
    sensors.Create(numSensors);

    NodeContainer apNode;
    apNode.Create(1);

    NodeContainer serverNode;
    serverNode.Create(1);

    // 2. Instalacija internet protokola
    InternetStackHelper internet;
    internet.Install(sensors);
    internet.Install(apNode);
    internet.Install(serverNode);

    // 3. Konfiguracija Wi-Fi kanala
    YansWifiChannelHelper channel =
        YansWifiChannelHelper::Default();

    YansWifiPhyHelper phy;
    phy.SetChannel(channel.Create());

    // IEEE 802.11g
    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211g);

    wifi.SetRemoteStationManager(
        "ns3::ConstantRateWifiManager",
        "DataMode", StringValue("ErpOfdmRate6Mbps"),
        "ControlMode", StringValue("ErpOfdmRate6Mbps")
    );

    WifiMacHelper mac;
    Ssid ssid = Ssid("sptm-iot");

    // 4. Instalacija Wi-Fi uredjaja na senzore
    mac.SetType(
        "ns3::StaWifiMac",
        "Ssid", SsidValue(ssid),
        "ActiveProbing", BooleanValue(false)
    );

    NetDeviceContainer staDevices =
        wifi.Install(phy, mac, sensors);

    // 5. Instalacija Wi-Fi pristupne tacke
    mac.SetType(
        "ns3::ApWifiMac",
        "Ssid", SsidValue(ssid)
    );

    NetDeviceContainer apDevice =
        wifi.Install(phy, mac, apNode);
// Energetski model senzorskih cvorova
BasicEnergySourceHelper battery;
battery.Set(
    "BasicEnergySourceInitialEnergyJ",
    DoubleValue(initialEnergy)
);


EnergySourceContainer sources =
    battery.Install(sensors);

WifiRadioEnergyModelHelper radioEnergy;

DeviceEnergyModelContainer energyModels =
    radioEnergy.Install(staDevices, sources);

    energyFile.open("secure-energy.csv");

    if (!energyFile.is_open())
    {
        NS_FATAL_ERROR("Cannot open energy.csv");
    }

    energyFile << std::setprecision(12);
    energyFile << "Time_s,SensorId,RemainingEnergy_J\n";

    for (uint32_t i = 0; i < numSensors; i++)
    {
        energyFile << 0.0 << "," << i + 1
                   << "," << initialEnergy << "\n";

        bool connected =
            sources.Get(i)->TraceConnectWithoutContext(
                "RemainingEnergy",
                MakeBoundCallback(
                    &RemainingEnergyTrace, i + 1
                )
            );

        NS_ABORT_MSG_IF(!connected,
                        "Energy trace connection failed");
    }

    // 6. Pozicije senzora
    MobilityHelper sensorMobility;

    sensorMobility.SetPositionAllocator(
        "ns3::GridPositionAllocator",
        "MinX", DoubleValue(0.0),
        "MinY", DoubleValue(0.0),
        "DeltaX", DoubleValue(5.0),
        "DeltaY", DoubleValue(5.0),
        "GridWidth", UintegerValue(3),
        "LayoutType", StringValue("RowFirst")
    );

    sensorMobility.SetMobilityModel(
        "ns3::ConstantPositionMobilityModel"
    );

    sensorMobility.Install(sensors);

    // Pozicija pristupne tacke
    MobilityHelper apMobility;

    Ptr<ListPositionAllocator> apPosition =
        CreateObject<ListPositionAllocator>();

    apPosition->Add(Vector(5.0, 5.0, 0.0));

    apMobility.SetPositionAllocator(apPosition);
    apMobility.SetMobilityModel(
        "ns3::ConstantPositionMobilityModel"
    );

    apMobility.Install(apNode);

    // 7. P2P veza izmedju AP-a i servera
    PointToPointHelper p2p;

    p2p.SetDeviceAttribute(
        "DataRate", StringValue("10Mbps")
    );

    p2p.SetChannelAttribute(
        "Delay", StringValue("2ms")
    );

    NetDeviceContainer p2pDevices =
        p2p.Install(apNode.Get(0), serverNode.Get(0));

    // 8. Dodjela IPv4 adresa
    Ipv4AddressHelper address;

    // Wi-Fi mreza
    address.SetBase("10.1.1.0", "255.255.255.0");

    address.Assign(staDevices);
    address.Assign(apDevice);

    // P2P mreza
    address.SetBase("10.1.2.0", "255.255.255.0");

    Ipv4InterfaceContainer p2pInterfaces =
        address.Assign(p2pDevices);

    // Omogucavanje rutiranja izmedju dvije mreze
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // 9. Kreiranje vlastite serverske aplikacije
    Ptr<IoTServerApp> server =
        CreateObject<IoTServerApp>();

    server->Setup(9000);

    serverNode.Get(0)->AddApplication(server);

    server->SetStartTime(Seconds(0.5));
    server->SetStopTime(Seconds(duration - 1.0));

    // 10. Kreiranje vlastitih senzorskih aplikacija
    for (uint32_t i = 0; i < numSensors; i++)
    {
        Ptr<IoTSensorApp> sensor =
            CreateObject<IoTSensorApp>();

        sensor->Setup(
            p2pInterfaces.GetAddress(1),
            9000,
            reportInterval,
            64,
            i + 1
        );

        if (securityEnabled)
        {
            std::string key =
                "SPTM-IOT-DEMO-KEY-" +
                std::to_string(i + 1);

            sensor->EnableSecurity(key);
            server->SetSensorKey(i + 1, key);
        }

        sensors.Get(i)->AddApplication(sensor);

        // Mali vremenski pomak izmedju senzora
        sensor->SetStartTime(
            Seconds(2.0 + 0.1 * i)
        );

        sensor->SetStopTime(sensorStop);

        Time sensorStart = Seconds(2.0 + 0.1 * i);

        int64_t windowNs =
            (sensorStop - sensorStart).GetNanoSeconds();

        expectedPackets +=
            1 + (windowNs - 1) / reportInterval.GetNanoSeconds();

        Ptr<WifiNetDevice> device =
            DynamicCast<WifiNetDevice>(staDevices.Get(i));

        Ptr<WifiPhy> sensorPhy = device->GetPhy();

        Ptr<WifiRadioEnergyModel> model =
            DynamicCast<WifiRadioEnergyModel>(
                energyModels.Get(i)
            );

        model->SetEnergyDepletionCallback(
            MakeBoundCallback(
                &OnEnergyDepleted,
                sensorPhy,
                i + 1,
                sensor
            )
        );

        if (sleepEnabled)
        {
            sensor->EnableIndependentSampling(
                Seconds(sampleInterval),
                MakeBoundCallback(&WakeUp, sensorPhy, i + 1),
                MakeBoundCallback(&EnterSleep, sensorPhy, i + 1)
            );
        }
        else
        {
            sensor->EnableIndependentSampling(
                Seconds(sampleInterval)
            );
        }
    }

    Simulator::Schedule(
        Seconds(requestTime),
        &IoTServerApp::RequestMeasurement,
        server,
        1u
    );

    if (securityTest)
    {
        if (securityEnabled)
        {
            server->SetSensorKey(
                1000,
                "SPTM-IOT-SECURITY-TEST-KEY"
            );
        }

        Simulator::Schedule(
            Seconds(10),
            &RunSecurityTest,
            sensors.Get(0),
            p2pInterfaces.GetAddress(1)
        );
    }

    // 11. Informacije o simulaciji
    std::cout << "\n===== IOT WIFI SIMULATION =====\n"
              << "Wi-Fi standard: IEEE 802.11g\n"
              << "Number of sensors: " << numSensors << "\n"
              << "Packet size: "
              << (securityEnabled ? 96 : 64)
              << " bytes\n"
              << "Interval: " << interval << " s\n"
              << "Sleep mode: "
              << (sleepEnabled ? "ENABLED" : "DISABLED")
              << "\n"
              << "Simulation duration: " << duration << " s\n"
              << "Initial energy: " << initialEnergy << " J\n"
              << "Pressure threshold: 4.0 bar\n"
              << "Server IP: "
              << p2pInterfaces.GetAddress(1) << "\n"
              << "===============================\n\n";

    // 12. Pokretanje simulacije
    Simulator::Stop(Seconds(duration));
    Simulator::Run();

    uint32_t sensorRejected = 0;

    for (uint32_t i = 0; i < numSensors; i++)
    {
        Ptr<IoTSensorApp> sensor =
            DynamicCast<IoTSensorApp>(
                sensors.Get(i)->GetApplication(0)
            );

        sensorRejected +=
            sensor->GetRejectedAuthentication();
    }

    std::cout << "\n===== SECURITY RESULTS =====\n"
              << "Security enabled: "
              << securityEnabled << "\n"
              << "Server authentication rejects: "
              << server->GetRejectedAuthentication()
              << "\nSensor authentication rejects: "
              << sensorRejected
              << "\nServer replay rejects: "
              << server->GetRejectedReplay()
              << "\n============================\n";

    std::cout << "\n===== QUERY RESULTS =====\n"
              << "Received responses: "
              << server->GetReceivedResponses()
              << "\nPending requests: "
              << server->GetPendingRequests()
              << std::endl;

    uint32_t detectedAlarms = 0;

    for (uint32_t i = 0; i < numSensors; i++)
    {
        Ptr<IoTSensorApp> sensor =
            DynamicCast<IoTSensorApp>(
                sensors.Get(i)->GetApplication(0)
            );

        detectedAlarms += sensor->GetDetectedAlarms();
    }

    std::cout << "Detected alarms: "
              << detectedAlarms << std::endl;

    std::cout
        << "\nPlanned regular reports: "
        << expectedPackets
        << "\nReceived packets (regular + alarms + responses): "
        << server->GetReceivedPackets()
        << "\nActual received alarms: "
        << server->GetReceivedAlarms()
        << std::endl;
std::cout << "\n===== ENERGY RESULTS =====\n";

for (uint32_t i = 0; i < numSensors; i++)
{
    double initial = sources.Get(i)->GetInitialEnergy();
    double remaining = sources.Get(i)->GetRemainingEnergy();

        energyFile << Simulator::Now().GetSeconds()
                   << "," << i + 1
                   << "," << remaining << "\n";

    std::cout << "Sensor " << i + 1
              << "\nInitial energy: " << initial << " J"
              << "\nRemaining energy: " << remaining << " J"
              << "\nConsumed energy: "
              << initial - remaining << " J\n\n";
}
    Simulator::Destroy();

    energyFile.close();

    return 0;
}


#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/sptm-iot-monitoring-module.h"

#include <iostream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("IoTBasic");

int
main(int argc, char* argv[])
{
    // Broj senzora u pocetnom testu
    uint32_t numSensors = 3;

    CommandLine cmd(__FILE__);
    cmd.AddValue("numSensors", "Broj IoT senzora", numSensors);
    cmd.Parse(argc, argv);

    if (numSensors == 0 || numSensors > 250)
    {
        NS_FATAL_ERROR("Broj senzora mora biti od 1 do 250");
    }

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
    server->SetStopTime(Seconds(8.0));

    // 10. Kreiranje vlastitih senzorskih aplikacija
    for (uint32_t i = 0; i < numSensors; i++)
    {
        Ptr<IoTSensorApp> sensor =
            CreateObject<IoTSensorApp>();

        sensor->Setup(
            p2pInterfaces.GetAddress(1),
            9000,
            Seconds(1.0),
            64,
            i + 1
        );

        sensors.Get(i)->AddApplication(sensor);

        // Mali vremenski pomak izmedju senzora
        sensor->SetStartTime(
            Seconds(2.0 + 0.5 * i / numSensors)
        );

        sensor->SetStopTime(Seconds(6.5));
    }

    // 11. Informacije o simulaciji
    std::cout << "\n===== IOT WIFI SIMULATION =====\n"
              << "Wi-Fi standard: IEEE 802.11g\n"
              << "Number of sensors: " << numSensors << "\n"
              << "Packet size: 64 bytes\n"
              << "Interval: 1 second\n"
              << "Pressure threshold: 4.0 bar\n"
              << "Server IP: "
              << p2pInterfaces.GetAddress(1) << "\n"
              << "===============================\n\n";

    // 12. Pokretanje simulacije
    Simulator::Stop(Seconds(9.0));
    Simulator::Run();

    std::cout
        << "\nExpected packets (without loss): "
        << numSensors * 5
        << "\nActual received packets: "
        << server->GetReceivedPackets()
        << "\nActual received alarms: "
        << server->GetReceivedAlarms()
        << std::endl;

    Simulator::Destroy();

    return 0;
}

#include "ns3/energy-module.h"
#include "ns3/applications-module.h"
#include "ns3/wifi-radio-energy-model-helper.h"
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/sptm-iot-monitoring-module.h"

#include <iostream>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <string>

using namespace ns3;
using namespace ns3::energy;
NS_LOG_COMPONENT_DEFINE("IoTBasic");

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
SwitchSensorOff(Ptr<WifiPhy> phy, uint32_t sensorId)
{
    phy->SetOffMode();

    std::cout << "BATTERY DEPLETED | Sensor: "
              << sensorId
              << " | Time: "
              << Simulator::Now().GetSeconds()
              << " s | PHY OFF: "
              << phy->IsStateOff()
              << std::endl;
}

static void
OnEnergyDepleted(Ptr<WifiPhy> phy, uint32_t sensorId)
{
    Simulator::ScheduleNow(
        &SwitchSensorOff, phy, sensorId
    );
}

int
main(int argc, char* argv[])
{
    // Broj senzora u pocetnom testu
    uint32_t numSensors = 3;
double initialEnergy = 20.0;
    double interval = 1.0;
    double duration = 9.0;
    bool sleepEnabled = false;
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

    bool scalability = false;
    cmd.AddValue("scalability", "Enable scalability scenario", scalability);
    std::string errorModel = "default";
    std::string mobilityModel = "static";

    cmd.AddValue("errorModel",
                 "Error model: default, nist, yans",
                 errorModel);

    cmd.AddValue("mobility",
                 "Mobility: static, velocity, randomwalk",
                 mobilityModel);

    uint32_t backgroundKbps = 0;

    cmd.AddValue("backgroundKbps",
                 "Background UDP rate per sensor in kbps",
                 backgroundKbps);

    cmd.Parse(argc, argv);

    NS_ABORT_MSG_IF(
        backgroundKbps > 0 &&
        (!scalability || sleepEnabled),
        "Background traffic requires scalability without sleep"
    );

    NS_ABORT_MSG_IF(
        errorModel != "default" &&
        errorModel != "nist" &&
        errorModel != "yans",
        "Invalid error model"
    );

    NS_ABORT_MSG_IF(
        mobilityModel != "static" &&
        mobilityModel != "velocity" &&
        mobilityModel != "randomwalk",
        "Invalid mobility model"
    );

    NS_ABORT_MSG_IF(
        mobilityModel != "static" && !scalability,
        "Mobility tests require scalability mode"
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

    if (errorModel == "nist")
    {
        phy.SetErrorRateModel("ns3::NistErrorRateModel");
    }
    else if (errorModel == "yans")
    {
        phy.SetErrorRateModel("ns3::YansErrorRateModel");
    }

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

    energyFile.open("energy.csv");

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

    for (uint32_t i = 0; i < numSensors; i++)
    {
        Ptr<WifiRadioEnergyModel> model =
            DynamicCast<WifiRadioEnergyModel>(
                energyModels.Get(i)
            );

        Ptr<WifiNetDevice> device =
            DynamicCast<WifiNetDevice>(
                staDevices.Get(i)
            );

        model->SetEnergyDepletionCallback(
            MakeBoundCallback(
                &OnEnergyDepleted,
                device->GetPhy(),
                i + 1
            )
        );
    }
    // 6. Pozicije senzora
    MobilityHelper sensorMobility;

    uint32_t scaleGridWidth = 1;
    while (scaleGridWidth * scaleGridWidth < numSensors)
    {
        scaleGridWidth++;
    }

    double scaleSpacing = 50.0 / scaleGridWidth;

    sensorMobility.SetPositionAllocator(
        "ns3::GridPositionAllocator",
        "MinX", DoubleValue(scalability ? (numSensors == 1 ? 20.0 : scaleSpacing / 2) : 0.0),
        "MinY", DoubleValue(scalability ? (numSensors == 1 ? 25.0 : scaleSpacing / 2) : 0.0),
        "DeltaX", DoubleValue(scalability ? scaleSpacing : 5.0),
        "DeltaY", DoubleValue(scalability ? scaleSpacing : 5.0),
        "GridWidth", UintegerValue(scalability ? scaleGridWidth : 3),
        "LayoutType", StringValue("RowFirst")
    );

    if (mobilityModel == "velocity")
    {
        sensorMobility.SetMobilityModel(
            "ns3::ConstantVelocityMobilityModel"
        );
    }
    else if (mobilityModel == "randomwalk")
    {
        sensorMobility.SetMobilityModel(
            "ns3::RandomWalk2dMobilityModel",
            "Bounds", RectangleValue(Rectangle(0, 50, 0, 50)),
            "Mode", StringValue("Time"),
            "Time", TimeValue(Seconds(5)),
            "Speed", StringValue(
                "ns3::ConstantRandomVariable[Constant=0.2]"
            )
        );
    }
    else
    {
        sensorMobility.SetMobilityModel(
            "ns3::ConstantPositionMobilityModel"
        );
    }

    sensorMobility.Install(sensors);

    if (mobilityModel == "velocity")
    {
        for (uint32_t i = 0; i < numSensors; i++)
        {
            Ptr<ConstantVelocityMobilityModel> model =
                sensors.Get(i)->GetObject<
                    ConstantVelocityMobilityModel>();

            Vector position = model->GetPosition();

            double vx = position.x < 25.0 ? 0.2 : -0.2;

            model->SetVelocity(Vector(vx, 0.0, 0.0));
        }
    }

    // Pozicija pristupne tacke
    MobilityHelper apMobility;

    Ptr<ListPositionAllocator> apPosition =
        CreateObject<ListPositionAllocator>();

    apPosition->Add(Vector(scalability ? 25.0 : 5.0,
                           scalability ? 25.0 : 5.0, 0.0));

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

        sensors.Get(i)->AddApplication(sensor);

        // Mali vremenski pomak izmedju senzora
        sensor->SetStartTime(
            Seconds(2.0 + (scalability ? 0.9 * i / numSensors : 0.1 * i))
        );

        sensor->SetStopTime(sensorStop);

        Time sensorStart = Seconds(2.0 + (scalability ? 0.9 * i / numSensors : 0.1 * i));

        int64_t windowNs =
            (sensorStop - sensorStart).GetNanoSeconds();

        expectedPackets +=
            1 + (windowNs - 1) / reportInterval.GetNanoSeconds();

        if (sleepEnabled)
        {
            Ptr<WifiNetDevice> device =
                DynamicCast<WifiNetDevice>(staDevices.Get(i));

            Ptr<WifiPhy> sensorPhy = device->GetPhy();

            for (Time reportTime = sensorStart;
                 reportTime < sensorStop;
                 reportTime += reportInterval)
            {
                if (reportTime > sensorStart)
                {
                    Simulator::Schedule(
                        reportTime - Seconds(2.0),
                        &WakeUp,
                        sensorPhy,
                        i + 1
                    );
                }

                if (reportTime + Seconds(1.0) < Seconds(duration))
                {
                    Simulator::Schedule(
                        reportTime + Seconds(1.0),
                        &EnterSleep,
                        sensorPhy,
                        i + 1
                    );
                }
            }
        }
    }

    // Background UDP traffic
    Ptr<PacketSink> backgroundSink;

    if (backgroundKbps > 0)
    {
        uint16_t backgroundPort = 9001;

        PacketSinkHelper sinkHelper(
            "ns3::UdpSocketFactory",
            InetSocketAddress(
                Ipv4Address::GetAny(), backgroundPort)
        );

        ApplicationContainer sinkApps =
            sinkHelper.Install(serverNode.Get(0));

        sinkApps.Start(Seconds(0.5));
        sinkApps.Stop(Seconds(duration - 1.0));

        backgroundSink =
            DynamicCast<PacketSink>(sinkApps.Get(0));

        OnOffHelper background(
            "ns3::UdpSocketFactory",
            InetSocketAddress(
                p2pInterfaces.GetAddress(1),
                backgroundPort)
        );

        background.SetConstantRate(
            DataRate(
                static_cast<uint64_t>(backgroundKbps) * 1000
            ),
            512
        );

        for (uint32_t i = 0; i < numSensors; i++)
        {
            ApplicationContainer apps =
                background.Install(sensors.Get(i));

            apps.Start(Seconds(3.0 + 0.01 * i));
            apps.Stop(sensorStop);
        }
    }

    // 11. Informacije o simulaciji
    std::cout << "\n===== IOT WIFI SIMULATION =====\n"
              << "Wi-Fi standard: IEEE 802.11g\n"
              << "Number of sensors: " << numSensors << "\n"
              << "Packet size: 64 bytes\n"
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
    std::cout << "Error model: " << errorModel << "\n"
              << "Mobility model: " << mobilityModel
              << std::endl;

    Simulator::Stop(Seconds(duration));
    Simulator::Run();

    std::cout << "Background offered rate: "
              << backgroundKbps * numSensors
              << " kbps\n";

    if (backgroundSink)
    {
        std::cout << "Background received bytes: "
                  << backgroundSink->GetTotalRx()
                  << std::endl;
    }

    std::cout
        << "\nExpected packets (without loss): "
        << expectedPackets
        << "\nActual received packets: "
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

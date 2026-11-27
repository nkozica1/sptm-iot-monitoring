
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/sptm-iot-monitoring-module.h"

#include <iostream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("IoTServerTest");

int
main(int argc, char* argv[])
{
    // Kreiranje dva cvora: senzor i server
    NodeContainer nodes;
    nodes.Create(2);

    // P2P veza
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("2ms"));

    NetDeviceContainer devices = p2p.Install(nodes);

    // Instalacija TCP/IP steka
    InternetStackHelper internet;
    internet.Install(nodes);

    // Dodjela IPv4 adresa
    Ipv4AddressHelper addresses;
    addresses.SetBase("10.1.1.0", "255.255.255.0");

    Ipv4InterfaceContainer interfaces =
        addresses.Assign(devices);

    // Serverska aplikacija na cvoru 1
    Ptr<IoTServerApp> server = CreateObject<IoTServerApp>();
    server->Setup(9000);

    nodes.Get(1)->AddApplication(server);

    server->SetStartTime(Seconds(0.5));
    server->SetStopTime(Seconds(6.5));

    // Senzorska aplikacija na cvoru 0
    Ptr<IoTSensorApp> sensor = CreateObject<IoTSensorApp>();

    sensor->Setup(
        interfaces.GetAddress(1),
        9000,
        Seconds(1.0),
        64,
        1
    );

    nodes.Get(0)->AddApplication(sensor);

    sensor->SetStartTime(Seconds(1.0));
    sensor->SetStopTime(Seconds(5.5));

    std::cout << "Starting IoT sensor-server test..."
              << std::endl;

    Simulator::Stop(Seconds(7.0));
    Simulator::Run();
    Simulator::Destroy();

    return 0;
}

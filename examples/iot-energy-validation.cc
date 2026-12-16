#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/energy-module.h"

#include <fstream>
#include <iomanip>
#include <cmath>

using namespace ns3;
using namespace ns3::energy;

static Ptr<EnergySource> source;
static Ptr<SimpleDeviceEnergyModel> device;
static std::ofstream output;

static double voltage;
static double currentPower;
static bool activeState;

static void
WriteSample()
{
    output << Simulator::Now().GetSeconds() << ","
           << (activeState ? "ACTIVE" : "SLEEP") << ","
           << currentPower << ","
           << source->GetRemainingEnergy() << "\n";
}

static void
SetPower(double powerMw, bool active)
{
    // Obracun energije prethodnog stanja
    source->UpdateEnergySource();

    // Prelazak u novo stanje: I = P / U
    device->SetCurrentA(powerMw / (1000.0 * voltage));

    currentPower = powerMw;
    activeState = active;

    WriteSample();
}

static void
Finish()
{
    source->UpdateEnergySource();
    WriteSample();

    device->SetCurrentA(0.0);
}

int
main(int argc, char* argv[])
{
    // Pocetna energija baterije:
    // 3.7 V * 2 Ah * 3600 s/h = 26640 J
    double initialEnergy = 26640.0;
    voltage = 3.7;

    // Privremeni parametri za provjeru rada koda.
    // Nisu eksperimentalna mjerenja iz referentnog rada.
    double sleepPower = 1.0;
    double activePower = 100.0;
    double activeTime = 5.0;
    double period = 20.0;
    double firstWake = 10.0;
    double duration = 50.0;

    std::string outputFile = "validation-profile.csv";

    CommandLine cmd(__FILE__);

    cmd.AddValue("voltage", "Supply voltage [V]", voltage);
    cmd.AddValue("initialEnergy", "Initial energy [J]", initialEnergy);
    cmd.AddValue("sleepPower", "Sleep power [mW]", sleepPower);
    cmd.AddValue("activePower", "Active power [mW]", activePower);
    cmd.AddValue("activeTime", "Active duration [s]", activeTime);
    cmd.AddValue("period", "Wake-up period [s]", period);
    cmd.AddValue("firstWake", "First wake-up [s]", firstWake);
    cmd.AddValue("duration", "Simulation duration [s]", duration);
    cmd.AddValue("output", "Output CSV file", outputFile);

    cmd.Parse(argc, argv);

    NS_ABORT_MSG_IF(
        !std::isfinite(voltage) || voltage <= 0 ||
        !std::isfinite(initialEnergy) || initialEnergy <= 0 ||
        !std::isfinite(sleepPower) || sleepPower < 0 ||
        !std::isfinite(activePower) || activePower < sleepPower ||
        !std::isfinite(activeTime) || activeTime <= 0 ||
        !std::isfinite(period) || period <= activeTime ||
        !std::isfinite(firstWake) || firstWake < 0 ||
        !std::isfinite(duration) || duration <= firstWake,
        "Invalid energy model parameters"
    );

    NodeContainer nodes;
    nodes.Create(1);

    BasicEnergySourceHelper battery;
    battery.Set("BasicEnergySourceInitialEnergyJ",
                DoubleValue(initialEnergy));
    battery.Set("BasicEnergySupplyVoltageV",
                DoubleValue(voltage));

    EnergySourceContainer sources = battery.Install(nodes);
    source = sources.Get(0);

    device = CreateObject<SimpleDeviceEnergyModel>();
    device->SetNode(nodes.Get(0));
    device->SetEnergySource(source);

    source->AppendDeviceEnergyModel(device);

    output.open(outputFile);
    NS_ABORT_MSG_IF(!output.is_open(), "Cannot open output file");

    output << std::setprecision(12);
    output << "Time_s,State,Power_mW,RemainingEnergy_J\n";

    Simulator::ScheduleNow(&SetPower, sleepPower, false);

    Time end = Seconds(duration);
    Time activeDuration = Seconds(activeTime);
    Time wakePeriod = Seconds(period);

    for (Time t = Seconds(firstWake); t < end; t += wakePeriod)
    {
        Simulator::Schedule(t, &SetPower, activePower, true);

        if (t + activeDuration < end)
        {
            Simulator::Schedule(t + activeDuration,
                                &SetPower, sleepPower, false);
        }
    }

    Simulator::Schedule(end, &Finish);
    Simulator::Stop(end);

    Simulator::Run();

    double remaining = source->GetRemainingEnergy();

    std::cout << std::setprecision(12)
              << "\n===== ENERGY VALIDATION =====\n"
              << "Initial energy: " << initialEnergy << " J\n"
              << "Remaining energy: " << remaining << " J\n"
              << "Consumed energy: "
              << initialEnergy - remaining << " J\n"
              << "Device energy: "
              << device->GetTotalEnergyConsumption() << " J\n";

    output.close();
    Simulator::Destroy();

    return 0;
}

#ifndef IOT_SENSOR_APP_H
#define IOT_SENSOR_APP_H

#include "ns3/application.h"
#include "ns3/callback.h"
#include "ns3/socket.h"
#include "ns3/event-id.h"
#include "ns3/ipv4-address.h"
#include "ns3/nstime.h"

#include <cstdint>
#include <string>

namespace ns3
{

class IoTSensorApp : public Application
{
public:
    static TypeId GetTypeId();

    IoTSensorApp();
    ~IoTSensorApp() override;

    void Setup(Ipv4Address serverAddress,
               uint16_t serverPort,
               Time interval,
               uint32_t packetSize,
               uint32_t sensorId);

    void EnableIndependentSampling(
        Time sampleInterval,
        Callback<void> wakeRadio = Callback<void>(),
        Callback<void> sleepRadio = Callback<void>());

    void ShutdownForEnergy();

    uint32_t GetDetectedAlarms() const
    {
        return m_detectedAlarms;
    }

    void EnableSecurity(const std::string& key)
    {
        m_securityKey = key;
    }

    uint32_t GetRejectedAuthentication() const
    {
        return m_rejectedAuthentication;
    }

private:
    std::string m_securityKey;
    uint32_t m_rejectedAuthentication = 0;
    uint32_t m_lastRequestId = 0;
    uint32_t m_cachedResponsePressure = 0;

    void StartApplication() override;
    void StopApplication() override;

    void SendPacket();
    void ScheduleNextPacket();

    Ptr<Socket> m_socket;
    EventId m_sendEvent;

    Ipv4Address m_serverAddress;
    uint16_t m_serverPort;

    Time m_interval;
    uint32_t m_packetSize;
    uint32_t m_sensorId;
    uint32_t m_sequence;

    void SamplePressure();
    void SendMeasurement(uint32_t pressureMilliBar,
                         bool isAlarm,
                         uint32_t requestId = 0);

    void HandleRequest(Ptr<Socket> socket);
    uint32_t ReadPressure() const;
    void SendAlarm(uint32_t pressure, Time detected);
    void KeepRadioAwake(Time hold);
    void SleepRadio();

    bool m_independentSampling = false;
    bool m_powerAvailable = true;
    bool m_alarmActive = false;

    uint32_t m_latestPressure = 3200;
    uint32_t m_detectedAlarms = 0;

    Time m_sampleInterval = Seconds(5);
    Time m_samplingStart;
    Time m_awakeUntil;

    EventId m_sampleEvent;
    EventId m_alarmEvent;
    EventId m_wakeEvent;
    EventId m_sleepEvent;

    Callback<void> m_wakeRadio;
    Callback<void> m_sleepRadio;

    bool m_running;
};

} // namespace ns3

#endif

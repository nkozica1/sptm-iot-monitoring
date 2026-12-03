
#ifndef IOT_SERVER_APP_H
#define IOT_SERVER_APP_H

#include "ns3/application.h"
#include "ns3/socket.h"

#include <cstdint>
#include <string>
#include <map>
#include "ns3/nstime.h"
#include "ns3/address.h" 

namespace ns3
{

class IoTServerApp : public Application
{
public:
    static TypeId GetTypeId();

    IoTServerApp();
    ~IoTServerApp() override;

    void Setup(uint16_t port);

    uint32_t GetReceivedPackets() const;
    uint64_t GetReceivedBytes() const;
    uint32_t GetReceivedAlarms() const;

    void RequestMeasurement(uint32_t sensorId);

    uint32_t GetReceivedResponses() const
    {
        return m_receivedResponses;
    }

    uint32_t GetPendingRequests() const
    {
        return m_pending.size();
    }

    void SetSensorKey(uint32_t sensorId,
                      const std::string& key)
    {
        m_sensorKeys[sensorId] = key;
    }

    uint32_t GetRejectedAuthentication() const
    {
        return m_rejectedAuthentication;
    }

    uint32_t GetRejectedReplay() const
    {
        return m_rejectedReplay;
    }

private:
    std::map<uint32_t, std::string> m_sensorKeys;
    std::map<uint32_t, uint32_t> m_lastSequence;

    uint32_t m_rejectedAuthentication = 0;
    uint32_t m_rejectedReplay = 0;

    void SendPendingRequest(uint32_t sensorId);

    struct PendingRequest
    {
        uint32_t id;
        Time created;
        uint32_t attempts = 0;
    };

    std::map<uint32_t, Address> m_sensorAddresses;
    std::map<uint32_t, PendingRequest> m_pending;

    uint32_t m_nextRequestId = 1;
    uint32_t m_receivedResponses = 0;
    void StartApplication() override;
    void StopApplication() override;

    void HandleRead(Ptr<Socket> socket);

    Ptr<Socket> m_socket;
    uint16_t m_port;

    uint32_t m_receivedPackets;
    uint64_t m_receivedBytes;
    uint32_t m_receivedAlarms;
};

} // namespace ns3

#endif

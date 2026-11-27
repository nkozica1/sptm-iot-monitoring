
#ifndef IOT_SERVER_APP_H
#define IOT_SERVER_APP_H

#include "ns3/application.h"
#include "ns3/socket.h"

#include <cstdint>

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

private:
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

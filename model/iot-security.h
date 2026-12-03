
#ifndef IOT_SECURITY_H
#define IOT_SECURITY_H

#include "ns3/packet.h"
#include <string>
#include <cstdint>

namespace ns3
{

class IoTSecurity
{
public:
    static constexpr uint32_t TAG_SIZE = 32;

    static void Sign(
        Ptr<Packet> packet,
        const std::string& key
    );

    static bool VerifyAndRemove(
        Ptr<Packet> packet,
        const std::string& key
    );
};

} // namespace ns3

#endif

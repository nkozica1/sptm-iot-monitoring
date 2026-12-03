
#ifndef IOT_SENSOR_HEADER_H
#define IOT_SENSOR_HEADER_H

#include "ns3/header.h"
#include <cstdint>

namespace ns3
{

class IoTSensorHeader : public Header
{
public:
    enum MessageType : uint8_t
    {
        MEASUREMENT = 0,
        ALARM = 1,
        REQUEST = 2,
        RESPONSE = 3
    };

    IoTSensorHeader();

    static TypeId GetTypeId();
    TypeId GetInstanceTypeId() const override;

    void SetSensorId(uint32_t sensorId);
    void SetSequence(uint32_t sequence);
    void SetMessageType(uint8_t type);
    void SetTimestamp(uint64_t timestampNs);

    uint32_t GetSensorId() const;
    uint32_t GetSequence() const;
    uint8_t GetMessageType() const;
    uint64_t GetTimestamp() const;

    uint32_t GetSerializedSize() const override;
    void Serialize(Buffer::Iterator start) const override;
    uint32_t Deserialize(Buffer::Iterator start) override;
    void Print(std::ostream& os) const override;

private:
    uint32_t m_sensorId;
    uint32_t m_sequence;
    uint8_t m_messageType;
    uint64_t m_timestampNs;
};

} // namespace ns3

#endif


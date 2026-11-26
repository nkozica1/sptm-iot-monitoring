
#include "iot-sensor-header.h"
#include "ns3/object.h"

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(IoTSensorHeader);

IoTSensorHeader::IoTSensorHeader()
    : m_sensorId(0),
      m_sequence(0),
      m_messageType(MEASUREMENT),
      m_timestampNs(0)
{
}

TypeId
IoTSensorHeader::GetTypeId()
{
    static TypeId tid = TypeId("ns3::IoTSensorHeader")
        .SetParent<Header>()
        .SetGroupName("Network")
        .AddConstructor<IoTSensorHeader>();

    return tid;
}

TypeId
IoTSensorHeader::GetInstanceTypeId() const
{
    return GetTypeId();
}

void
IoTSensorHeader::SetSensorId(uint32_t sensorId)
{
    m_sensorId = sensorId;
}

void
IoTSensorHeader::SetSequence(uint32_t sequence)
{
    m_sequence = sequence;
}

void
IoTSensorHeader::SetMessageType(uint8_t type)
{
    m_messageType = type;
}

void
IoTSensorHeader::SetTimestamp(uint64_t timestampNs)
{
    m_timestampNs = timestampNs;
}

uint32_t
IoTSensorHeader::GetSensorId() const
{
    return m_sensorId;
}

uint32_t
IoTSensorHeader::GetSequence() const
{
    return m_sequence;
}

uint8_t
IoTSensorHeader::GetMessageType() const
{
    return m_messageType;
}

uint64_t
IoTSensorHeader::GetTimestamp() const
{
    return m_timestampNs;
}

uint32_t
IoTSensorHeader::GetSerializedSize() const
{
    return 17;
}

void
IoTSensorHeader::Serialize(Buffer::Iterator start) const
{
    start.WriteHtonU32(m_sensorId);
    start.WriteHtonU32(m_sequence);
    start.WriteU8(m_messageType);
    start.WriteHtonU64(m_timestampNs);
}

uint32_t
IoTSensorHeader::Deserialize(Buffer::Iterator start)
{
    m_sensorId = start.ReadNtohU32();
    m_sequence = start.ReadNtohU32();
    m_messageType = start.ReadU8();
    m_timestampNs = start.ReadNtohU64();

    return GetSerializedSize();
}

void
IoTSensorHeader::Print(std::ostream& os) const
{
    os << "SensorId=" << m_sensorId
       << " Sequence=" << m_sequence
       << " Type=" << static_cast<uint32_t>(m_messageType)
       << " TimestampNs=" << m_timestampNs;
}

} // namespace ns3

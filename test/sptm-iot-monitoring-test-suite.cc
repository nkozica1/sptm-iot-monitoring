#include "ns3/iot-sensor-header.h"
#include "ns3/iot-security.h"
#include "ns3/packet.h"
#include "ns3/test.h"

#include <vector>
#include <string>

using namespace ns3;

// Test serialization and deserialization of the IoT header.
class IoTHeaderTestCase : public TestCase
{
public:
    IoTHeaderTestCase()
        : TestCase("IoT header serialization and deserialization")
    {
    }

private:
    void DoRun() override
    {
        IoTSensorHeader header;

        header.SetSensorId(7);
        header.SetSequence(123);
        header.SetMessageType(IoTSensorHeader::ALARM);
        header.SetTimestamp(123456789012ULL);

        NS_TEST_ASSERT_MSG_EQ(
            header.GetSerializedSize(), 17u,
            "Incorrect header size");

        Ptr<Packet> packet = Create<Packet>(47);
        packet->AddHeader(header);

        NS_TEST_ASSERT_MSG_EQ(
            packet->GetSize(), 64u,
            "Incorrect packet size");

        IoTSensorHeader decoded;

        uint32_t removed = packet->RemoveHeader(decoded);

        NS_TEST_ASSERT_MSG_EQ(
            removed, 17u,
            "Incorrect deserialized header size");

        NS_TEST_ASSERT_MSG_EQ(
            decoded.GetSensorId(), 7u,
            "Incorrect sensor ID");

        NS_TEST_ASSERT_MSG_EQ(
            decoded.GetSequence(), 123u,
            "Incorrect sequence number");

        NS_TEST_ASSERT_MSG_EQ(
            static_cast<uint32_t>(decoded.GetMessageType()),
            static_cast<uint32_t>(IoTSensorHeader::ALARM),
            "Incorrect message type");

        NS_TEST_ASSERT_MSG_EQ(
            decoded.GetTimestamp(), 123456789012ULL,
            "Incorrect timestamp");

        NS_TEST_ASSERT_MSG_EQ(
            packet->GetSize(), 47u,
            "Incorrect remaining payload size");
    }
};

// Test HMAC-SHA256 authentication and integrity.
class IoTSecurityTestCase : public TestCase
{
public:
    IoTSecurityTestCase()
        : TestCase("IoT HMAC-SHA256 authentication and integrity")
    {
    }

private:
    void DoRun() override
    {
        const std::string key = "SPTM-IOT-UNIT-TEST-KEY";

        Ptr<Packet> original = Create<Packet>(64);

        IoTSecurity::Sign(original, key);

        NS_TEST_ASSERT_MSG_EQ(
            original->GetSize(), 96u,
            "Incorrect authenticated packet size");

        // Valid message.
        Ptr<Packet> valid = original->Copy();

        bool accepted =
            IoTSecurity::VerifyAndRemove(valid, key);

        NS_TEST_ASSERT_MSG_EQ(
            accepted, true,
            "Valid message was rejected");

        NS_TEST_ASSERT_MSG_EQ(
            valid->GetSize(), 64u,
            "Authentication tag was not removed");

        // Modified message.
        std::vector<uint8_t> bytes(original->GetSize());

        original->CopyData(bytes.data(), bytes.size());

        bytes[20] ^= 0x01;

        Ptr<Packet> modified =
            Create<Packet>(bytes.data(), bytes.size());

        bool modifiedAccepted =
            IoTSecurity::VerifyAndRemove(modified, key);

        NS_TEST_ASSERT_MSG_EQ(
            modifiedAccepted, false,
            "Modified message was accepted");

        // Incorrect key.
        Ptr<Packet> wrongKey = original->Copy();

        bool wrongKeyAccepted =
            IoTSecurity::VerifyAndRemove(
                wrongKey, "INCORRECT-KEY");

        NS_TEST_ASSERT_MSG_EQ(
            wrongKeyAccepted, false,
            "Message with incorrect key was accepted");

        // Unsigned message.
        Ptr<Packet> unsignedPacket = Create<Packet>(64);

        bool unsignedAccepted =
            IoTSecurity::VerifyAndRemove(
                unsignedPacket, key);

        NS_TEST_ASSERT_MSG_EQ(
            unsignedAccepted, false,
            "Unsigned message was accepted");
    }
};

class SptmIotMonitoringTestSuite : public TestSuite
{
public:
    SptmIotMonitoringTestSuite()
        : TestSuite("sptm-iot-monitoring", Type::UNIT)
    {
        AddTestCase(
            new IoTHeaderTestCase,
            TestCase::Duration::QUICK);

        AddTestCase(
            new IoTSecurityTestCase,
            TestCase::Duration::QUICK);
    }
};

static SptmIotMonitoringTestSuite g_sptmIotMonitoringTestSuite;

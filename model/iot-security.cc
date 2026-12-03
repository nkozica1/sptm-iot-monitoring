
#include "iot-security.h"

#include "ns3/abort.h"

#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <openssl/crypto.h>

#include <vector>

namespace ns3
{

void
IoTSecurity::Sign(
    Ptr<Packet> packet,
    const std::string& key)
{
    NS_ABORT_MSG_IF(key.empty(), "Empty HMAC key");

    std::vector<uint8_t> data(packet->GetSize());

    packet->CopyData(data.data(), data.size());

    unsigned char tag[EVP_MAX_MD_SIZE];
    unsigned int tagLength = 0;

    unsigned char* result = HMAC(
        EVP_sha256(),
        key.data(),
        static_cast<int>(key.size()),
        data.data(),
        data.size(),
        tag,
        &tagLength
    );

    NS_ABORT_MSG_IF(
        result == nullptr || tagLength != TAG_SIZE,
        "HMAC calculation failed"
    );

    packet->AddAtEnd(
        Create<Packet>(tag, TAG_SIZE)
    );
}

bool
IoTSecurity::VerifyAndRemove(
    Ptr<Packet> packet,
    const std::string& key)
{
    if (key.empty() ||
        packet->GetSize() <= TAG_SIZE)
    {
        return false;
    }

    std::vector<uint8_t> data(packet->GetSize());

    packet->CopyData(data.data(), data.size());

    uint32_t messageSize =
        packet->GetSize() - TAG_SIZE;

    unsigned char expected[EVP_MAX_MD_SIZE];
    unsigned int tagLength = 0;

    unsigned char* result = HMAC(
        EVP_sha256(),
        key.data(),
        static_cast<int>(key.size()),
        data.data(),
        messageSize,
        expected,
        &tagLength
    );

    if (result == nullptr || tagLength != TAG_SIZE)
    {
        return false;
    }

    if (CRYPTO_memcmp(
            expected,
            data.data() + messageSize,
            TAG_SIZE) != 0)
    {
        return false;
    }

    packet->RemoveAtEnd(TAG_SIZE);

    return true;
}

} // namespace ns3


#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/iot-security.h"

#include <iostream>
#include <vector>

using namespace ns3;

int
main()
{
    const std::string key =
        "SPTM-IOT-TEST-KEY";

    Ptr<Packet> original = Create<Packet>(64);

    std::cout << "Original packet size: "
              << original->GetSize()
              << " B\n";

    IoTSecurity::Sign(original, key);

    std::cout << "Authenticated packet size: "
              << original->GetSize()
              << " B\n\n";

    // Test 1: Ispravna poruka

    Ptr<Packet> valid = original->Copy();

    bool test1 =
        IoTSecurity::VerifyAndRemove(valid, key);

    std::cout << "TEST 1 - Valid message: "
              << (test1 ? "ACCEPTED" : "REJECTED")
              << "\n";

    // Test 2: Izmijenjena poruka

    std::vector<uint8_t> bytes(
        original->GetSize()
    );

    original->CopyData(
        bytes.data(),
        bytes.size()
    );

    bytes[20] ^= 0x01;

    Ptr<Packet> modified =
        Create<Packet>(
            bytes.data(),
            bytes.size()
        );

    bool test2 =
        IoTSecurity::VerifyAndRemove(
            modified, key
        );

    std::cout << "TEST 2 - Modified message: "
              << (test2 ? "ACCEPTED" : "REJECTED")
              << "\n";

    // Test 3: Pogresan kljuc

    Ptr<Packet> wrongKey = original->Copy();

    bool test3 =
        IoTSecurity::VerifyAndRemove(
            wrongKey,
            "INCORRECT-KEY"
        );

    std::cout << "TEST 3 - Wrong key: "
              << (test3 ? "ACCEPTED" : "REJECTED")
              << "\n";

    // Test 4: Poruka bez autentifikacije

    Ptr<Packet> unsignedPacket =
        Create<Packet>(64);

    bool test4 =
        IoTSecurity::VerifyAndRemove(
            unsignedPacket, key
        );

    std::cout << "TEST 4 - Unsigned message: "
              << (test4 ? "ACCEPTED" : "REJECTED")
              << "\n";

    bool success =
        test1 &&
        !test2 &&
        !test3 &&
        !test4 &&
        valid->GetSize() == 64;

    std::cout << "\nOVERALL RESULT: "
              << (success ? "PASS" : "FAIL")
              << std::endl;

    return success ? 0 : 1;
}

#include "test_tmcu.h"
#include "tmcu_shunt.h"
#include "params.h"
#include "mock_can.h"

using namespace std;

static void TestTMCUDecode()
{
    MockCan can;
    TMCU::Initialize(&can);

    // J1939_MCU_PackSummary: Voltage=350.0V, Current=-50.0A
    uint8_t data[8] = {0x00, 0x00, 0xAC, 0x0D, 0x0E, 0xFE, 0x00, 0x00};
    TMCU::DecodeCAN(0x14ff21d0, (uint32_t*)data);

    ASSERT(TMCU::Voltage == 350.0f);
    ASSERT(TMCU::Current == -50.0f);
}

static void TestTMCURequest()
{
    MockCan can;
    TMCU::Initialize(&can);
    TMCU::SendRequest();

    ASSERT(can.GetLastId() == 0x14ebd0d8);
    ASSERT(can.GetLastData()[0] == 0x21); // PGN LSB
    ASSERT(can.GetLastData()[1] == 0xFF); // PGN MSB
    ASSERT(can.GetLastData()[2] == 0x0A); // Rate
    ASSERT(can.GetLastData()[3] == 0xFF); // Repeat
}

static void TestTMCUReset()
{
    TMCU::Voltage = 123.4f;
    TMCU::Current = 56.7f;
    TMCU::last_rx = 12345;

    TMCU::Reset();

    ASSERT(TMCU::Voltage == 0.0f);
    ASSERT(TMCU::Current == 0.0f);
    ASSERT(TMCU::last_rx == 0);
}

void TMCUTest::RunTest()
{
    TestTMCUDecode();
    TestTMCURequest();
    TestTMCUReset();
}

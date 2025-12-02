#include "tmcu_shunt.h"
#include "params.h"
#include <libopencm3/stm32/rtc.h>

float TMCU::Voltage = 0.0f;
float TMCU::Current = 0.0f;
uint32_t TMCU::last_rx = 0;
static CanHardware* can_bus = nullptr;
static int tmcu_req_counter = 0;

void TMCU::Initialize(CanHardware* can)
{
    can_bus = can;
    can_bus->RegisterUserMessage(0x14ff21d0); // J1939_MCU_PackSummary
}

void TMCU::SendRequest()
{
    if (!can_bus) return;
    uint8_t bytes[8];
    bytes[0] = 0x21; // PGN LSB for PackSummary
    bytes[1] = 0xFF; // PGN MSB for PackSummary
    bytes[2] = 0x0A; // Rate: 10 * 50ms = 500ms
    bytes[3] = 0xFF; // Repeat: indefinite
    bytes[4] = 0x00;
    bytes[5] = 0x00;
    bytes[6] = 0x00;
    bytes[7] = 0x00;
    can_bus->Send(0x14ebd0d8, (uint32_t*)bytes, 8);
}

void TMCU::DecodeCAN(int id, uint32_t data[2])
{
    if (id == 0x14ff21d0) {
        uint8_t* bytes = (uint8_t*)data;
        uint16_t raw_voltage = (bytes[3] << 8) | bytes[2];
        int16_t raw_current = (bytes[5] << 8) | bytes[4];
        Voltage = raw_voltage * 0.1f;
        Current = raw_current * 0.1f;
        last_rx = rtc_get_counter_val();
    }
}

void TMCU::Task100ms()
{
    int opmode = Param::GetInt(Param::opmode);
    if (opmode == MOD_RUN || opmode == MOD_CHARGE) {
        tmcu_req_counter++;
        if (tmcu_req_counter >= 50) { // 50 * 100ms = 5 seconds
            SendRequest();
            tmcu_req_counter = 0;
        }
    } else {
        tmcu_req_counter = 0; // reset counter when not in run/charge
    }
}

void TMCU::Reset()
{
    Voltage = 0.0f;
    Current = 0.0f;
    last_rx = 0;
    tmcu_req_counter = 0;
}

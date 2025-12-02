/*
 * This file is part of the ZombieVerter project.
 *
 * Copyright (C) 2024 Damien Maguire
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "tmcu_shunt.h"
#include "my_math.h"

float TMCU_Shunt::Voltage = 0;
float TMCU_Shunt::Amperes = 0;
float TMCU_Shunt::Temperature = 0;
float TMCU_Shunt::KW = 0;
float TMCU_Shunt::KWh = 0;
float TMCU_Shunt::Ah = 0;
float TMCU_Shunt::SOC = 0;
float TMCU_Shunt::DCL = 0;
float TMCU_Shunt::CCL = 0;
uint8_t TMCU_Shunt::requestCounter = 0;

// J1939 PGNs and their corresponding message IDs (from DBC file)
#define J1939_READ_REQUEST_ID       0x95eb0d8
#define J1939_PACK_SUMMARY_ID       0x95ff21d0
#define J1939_THERM_SUMMARY_ID      0x95ff22d0
#define J1939_SOC_SUMMARY_ID        0x95ff25d0
#define J1939_CL_SUMMARY_ID         0x95ff23d0

// PGNs for ReadRequest message
#define PGN_PACK_SUMMARY            0xff21
#define PGN_THERM_SUMMARY           0xff22
#define PGN_SOC_SUMMARY             0xff25
#define PGN_CL_SUMMARY              0xff23

void TMCU_Shunt::RegisterCanMessages(CanHardware* can)
{
    can->RegisterUserMessage(J1939_PACK_SUMMARY_ID);
    can->RegisterUserMessage(J1939_THERM_SUMMARY_ID);
    can->RegisterUserMessage(J1939_SOC_SUMMARY_ID);
    can->RegisterUserMessage(J1939_CL_SUMMARY_ID);
}

void TMCU_Shunt::DecodeCAN(int id, uint32_t data[2])
{
    switch (id)
    {
        case J1939_PACK_SUMMARY_ID:
            handlePackSummary(data);
            break;
        case J1939_THERM_SUMMARY_ID:
            handleThermSummary(data);
            break;
        case J1939_SOC_SUMMARY_ID:
            handleSOCSummary(data);
            break;
        case J1939_CL_SUMMARY_ID:
            handleCLSummary(data);
            break;
        default:
            break;
    }
}

void TMCU_Shunt::Task100Ms(CanHardware* can)
{
    // Send ReadRequest messages every 1 second (10 * 100ms tasks)
    if (requestCounter % 10 == 0)
    {
        uint8_t bytes[8];
        uint16_t pgn;

        // Request Pack Summary (Voltage, Current)
        pgn = PGN_PACK_SUMMARY;
        bytes[0] = pgn & 0xFF;
        bytes[1] = (pgn >> 8) & 0xFF;
        bytes[2] = 0x0a; // Rate: 500ms (10 * 50ms ticks)
        bytes[3] = 0xff; // Repeat Count: Indefinite
        bytes[4] = 0x00;
        bytes[5] = 0x00;
        bytes[6] = 0x00;
        bytes[7] = 0x00;
        can->Send(J1939_READ_REQUEST_ID, (uint32_t*)bytes, 8);

        // Request Therm Summary (Temperature)
        pgn = PGN_THERM_SUMMARY;
        bytes[0] = pgn & 0xFF;
        bytes[1] = (pgn >> 8) & 0xFF;
        bytes[2] = 0x0a; // Rate: 500ms
        bytes[3] = 0xff; // Repeat Count: Indefinite
        can->Send(J1939_READ_REQUEST_ID, (uint32_t*)bytes, 8);

        // Request SOC Summary (SOC)
        pgn = PGN_SOC_SUMMARY;
        bytes[0] = pgn & 0xFF;
        bytes[1] = (pgn >> 8) & 0xFF;
        bytes[2] = 0x0a; // Rate: 500ms
        bytes[3] = 0xff; // Repeat Count: Indefinite
        can->Send(J1939_READ_REQUEST_ID, (uint32_t*)bytes, 8);

        // Request CL Summary (DCL, CCL)
        pgn = PGN_CL_SUMMARY;
        bytes[0] = pgn & 0xFF;
        bytes[1] = (pgn >> 8) & 0xFF;
        bytes[2] = 0x0a; // Rate: 500ms
        bytes[3] = 0xff; // Repeat Count: Indefinite
        can->Send(J1939_READ_REQUEST_ID, (uint32_t*)bytes, 8);
    }
    requestCounter++;
}

void TMCU_Shunt::handlePackSummary(uint32_t data[2])
{
    uint8_t* bytes = (uint8_t*)data;
    Voltage = ((bytes[1] << 8) | bytes[0]) * 0.1f; // MCU_PackVoltage: 16|16@1+ (0.1,0) [0|0] "volts"
    Amperes = ((int16_t)((bytes[3] << 8) | bytes[2])) * 0.1f; // MCU_PackCurrent: 32|16@1- (0.1,0) [0|0] "amps"
    KW = (Voltage * Amperes) / 1000.0f;
}

void TMCU_Shunt::handleThermSummary(uint32_t data[2])
{
    uint8_t* bytes = (uint8_t*)data;
    // MCU_ThLowest: 16|8@1- (1,0) [-128|127] "C"
    // MCU_ThHighest: 24|8@1- (1,0) [-128|127] "C"
    // We'll use the highest temperature for simplicity
    Temperature = MAX((int8_t)bytes[1], (int8_t)bytes[2]);
}

void TMCU_Shunt::handleSOCSummary(uint32_t data[2])
{
    uint8_t* bytes = (uint8_t*)data;
    SOC = bytes[0]; // MCU_SOC: 8|8@1+ (1,0) [0|100] "%"
    KWh = ((bytes[2] << 8) | bytes[1]) * 0.1f; // MCU_PackCurKwh: 16|16@1+ (0.1,0) [0|0] "kWh"
    // MCU_PackMaxKwh: 32|16@1+ (0.1,0) [0|0] "kWh" - not directly used for now
}

void TMCU_Shunt::handleCLSummary(uint32_t data[2])
{
    uint8_t* bytes = (uint8_t*)data;
    DCL = ((bytes[1] << 8) | bytes[0]); // MCU_DCL: 0|16@1+ (1,0) [0|0] "A"
    CCL = ((bytes[3] << 8) | bytes[2]); // MCU_CCL: 16|16@1+ (1,0) [0|0] "A"
}

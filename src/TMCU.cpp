/*
 * This file is part of the ZombieVerter project.
 *
 * Copyright (C) 2024 Gemini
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

#include "TMCU.h"
#include "params.h"
#include "my_math.h"

void TMCU::SetCanInterface(CanHardware* c)
{
    can = c;
    // Register J1939 PGNs (Parameter Group Numbers)
    // The DBC file uses extended CAN IDs, which are typically 29-bit.
    // The IDs in the DBC are already the full 29-bit values.
    can->RegisterUserMessage(0x9400); // J1939_MCU_Summary (also contains DCLMax, CCLMax, CellRMean)
    can->RegisterUserMessage(0x9401); // J1939_MCU_ThermSummary
    can->RegisterUserMessage(0x9402); // J1939_MCU_CellSummary
    can->RegisterUserMessage(0x9404); // J1939_MCU_SOCSummary
    can->RegisterUserMessage(0x9405); // J1939_MCU_CLSummary
}

bool TMCU::BMSDataValid()
{
    return timeoutCounter > 0;
}

bool TMCU::ChargeAllowed()
{
    if (!BMSDataValid()) return false;

    // Refuse to charge if the voltage or temperature is out of range.
    if (highestCellV > Param::GetFloat(Param::BMS_VmaxLimit)) return false;
    if (lowestCellV < Param::GetFloat(Param::BMS_VminLimit)) return false;
    if (thMax > Param::GetFloat(Param::BMS_TmaxLimit)) return false;
    if (thMin < Param::GetFloat(Param::BMS_TminLimit)) return false;

    // Refuse to charge if CCL is zero or negative
    if (ccl <= 0) return false;

    return true;
}

float TMCU::MaxChargeCurrent()
{
    if (!ChargeAllowed()) return 0;
    return ccl; // CCL is already in Amps
}

void TMCU::DecodeCAN(int id, uint8_t * data)
{
    uint8_t* bytes = (uint8_t*)data;

    timeoutCounter = Param::GetInt(Param::BMS_Timeout) * 10; // Reset timeout

    switch (id)
    {
        case 0x9400: // J1939_MCU_Summary (also contains DCLMax, CCLMax, CellRMean)
            // MCU_DCLMax : 32|16@1+ (1,0) [0|0] "A"
            // MCU_CCLMax : 48|16@1+ (1,0) [0|0] "A"
            // MCU_CellRMean : 32|16@1+ (0.1,0) [0|0] "mOhm"
            // MCU_ChargeState : 32|8@1+ (1,0) [0|16] ""
            // MCU_PlugState : 40|8@1+ (1,0) [0|16] ""
            // MCU_FaultWord : 48|16@1+ (1,0) [0|0] ""

            // Note: The DBC has conflicting signal definitions for the same bytes.
            // Prioritizing ChargeState, PlugState, and FaultWord as they are more critical for BMS summary.
            // DCLMax, CCLMax, CellRMean are also present but might be overwritten or need careful handling.
            // For now, we'll focus on the summary data.

            chargeState = (bytes[4] & 0xFF); // Byte 4
            plugState = (bytes[5] & 0xFF);   // Byte 5
            faultWord = (bytes[6] | (bytes[7] << 8)); // Bytes 6-7

            // If we need DCLMax, CCLMax, CellRMean, we'd need to decide which signals to prioritize
            // or if they are sent in different messages. Assuming summary is the primary use for 0x9400.
            break;

        case 0x9401: // J1939_MCU_ThermSummary
            // MCU_ThLowest : 16|8@1- (1,0) [-128|127] "C"
            // MCU_ThHighest : 24|8@1- (1,0) [-128|127] "C"
            // MCU_ThMin : 48|8@1- (1,0) [-128|127] "C"
            // MCU_ThMax : 56|8@1- (1,0) [-128|127] "C"
            thLowest = (int8_t)bytes[2];
            thHighest = (int8_t)bytes[3];
            thMin = (int8_t)bytes[6];
            thMax = (int8_t)bytes[7];
            break;

        case 0x9402: // J1939_MCU_CellSummary
            // MCU_LowestCellV : 16|16@1+ (0.1,0) [0|0] "mV"
            // MCU_MeanCellV : 32|16@1+ (0.1,0) [0|0] "mV"
            // MCU_HighestCellV : 48|16@1+ (0.1,0) [0|0] "mV"
            lowestCellV = ((float)(bytes[2] | (bytes[3] << 8))) * 0.1f;
            meanCellV = ((float)(bytes[4] | (bytes[5] << 8))) * 0.1f;
            highestCellV = ((float)(bytes[6] | (bytes[7] << 8))) * 0.1f;
            break;

        case 0x9403: // J1939_MCU_PackSummary
            // MCU_PackVoltage : 16|16@1+ (0.1,0) [0|0] "volts"
            // MCU_PackCurrent : 32|16@1- (0.1,0) [0|0] "amps"
            packVoltage = ((float)(bytes[2] | (bytes[3] << 8))) * 0.1f;
            packCurrent = ((float)((int16_t)(bytes[4] | (bytes[5] << 8)))) * 0.1f; // Signed
            break;

        case 0x9404: // J1939_MCU_SOCSummary
            // MCU_SOC : 8|8@1+ (1,0) [0|100] "%"
            // MCU_PackCurKwh : 16|16@1+ (0.1,0) [0|0] "kWh"
            // MCU_PackMaxKwh : 32|16@1+ (0.1,0) [0|0] "kWh"
            soc = bytes[1];
            packCurKwh = ((float)(bytes[2] | (bytes[3] << 8))) * 0.1f;
            packMaxKwh = ((float)(bytes[4] | (bytes[5] << 8))) * 0.1f;
            break;

        case 0x9405: // J1939_MCU_CLSummary
            // MCU_DCL : 0|16@1+ (1,0) [0|0] "A"
            // MCU_CCL : 16|16@1+ (1,0) [0|0] "A"
            dcl = ((float)(bytes[0] | (bytes[1] << 8)));
            ccl = ((float)(bytes[2] | (bytes[3] << 8)));
            break;

        default:
            break;
    }
}

void TMCU::Task100Ms()
{
    if (timeoutCounter > 0)
    {
        timeoutCounter--;
    }

    // Update informational parameters
    Param::SetInt(Param::BMS_ChargeLim, MaxChargeCurrent());
    Param::SetFloat(Param::BMS_Vmin, lowestCellV);
    Param::SetFloat(Param::BMS_Vmax, highestCellV);
    Param::SetFloat(Param::BMS_Tmin, thMin);
    Param::SetFloat(Param::BMS_Tmax, thMax);
    Param::SetFloat(Param::SOC, soc);
    Param::SetFloat(Param::udc, packVoltage);
    Param::SetFloat(Param::idc, packCurrent);
    Param::SetFloat(Param::KWh, packCurKwh);
    Param::SetInt(Param::BMS_MaxInput, ccl); // Max charge current
    Param::SetInt(Param::BMS_MaxOutput, dcl); // Max discharge current
}

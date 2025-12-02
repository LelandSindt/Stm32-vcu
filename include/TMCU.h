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
 * MERCHANTABILITY and FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TMCU_H
#define TMCU_H

#include "bms.h"
#include "canhardware.h"
#include <stdint.h>

class TMCU: public BMS
{
public:
    void SetCanInterface(CanHardware* c) override;
    void DecodeCAN(int id, uint8_t * data) override;
    float MaxChargeCurrent() override;
    void Task100Ms() override;

private:
    bool BMSDataValid();
    bool ChargeAllowed();

    // Data from J1939_MCU_PackSummary (0x9400)
    float packVoltage; // MCU_PackVoltage (0.1V/bit)
    float packCurrent; // MCU_PackCurrent (0.1A/bit, signed)

    // Data from J1939_MCU_CellSummary (0x9402)
    float lowestCellV;  // MCU_LowestCellV (0.1mV/bit)
    float meanCellV;    // MCU_MeanCellV (0.1mV/bit)
    float highestCellV; // MCU_HighestCellV (0.1mV/bit)

    // Data from J1939_MCU_ThermSummary (0x9401)
    int8_t thLowest;   // MCU_ThLowest (1C/bit, signed)
    int8_t thHighest;  // MCU_ThHighest (1C/bit, signed)
    int8_t thMin;      // MCU_ThMin (1C/bit, signed)
    int8_t thMax;      // MCU_ThMax (1C/bit, signed)

    // Data from J1939_MCU_SOCSummary (0x9404)
    uint8_t soc;        // MCU_SOC (1%/bit)
    float packCurKwh;   // MCU_PackCurKwh (0.1kWh/bit)
    float packMaxKwh;   // MCU_PackMaxKwh (0.1kWh/bit)

    // Data from J1939_MCU_CLSummary (0x9405)
    float dcl; // MCU_DCL (1A/bit)
    float ccl; // MCU_CCL (1A/bit)

    // Data from J1939_MCU_Summary (0x9400)
    uint8_t chargeState; // MCU_ChargeState
    uint8_t plugState;   // MCU_PlugState
    uint16_t faultWord;  // MCU_FaultWord

    int timeoutCounter;
};

#endif // TMCU_H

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

#ifndef TMCU_SHUNT_H
#define TMCU_SHUNT_H

#include <stdint.h>
#include "canhardware.h"
#include "params.h"

class TMCU_Shunt
{
public:
    static void RegisterCanMessages(CanHardware* can);
    static void DecodeCAN(int id, uint32_t data[2]);
    static void Task100Ms(CanHardware* can);

    static float Voltage;
    static float Amperes;
    static float Temperature;
    static float KW;
    static float KWh;
    static float Ah;
    static float SOC;
    static float DCL;
    static float CCL;

private:
    static void handlePackSummary(uint32_t data[2]);
    static void handleThermSummary(uint32_t data[2]);
    static void handleSOCSummary(uint32_t data[2]);
    static void handleCLSummary(uint32_t data[2]);

    static uint8_t requestCounter;
};

#endif // TMCU_SHUNT_H

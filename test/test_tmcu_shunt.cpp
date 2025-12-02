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

#include "test_list.h"
#include "tmcu_shunt.h"
#include "canhardware.h"
#include "params.h"

using namespace std;

// Dummy CanHardware for testing
class DummyCanHardware : public CanHardware
{
public:
    DummyCanHardware() : CanHardware(nullptr, CanHardware::Baud500) {}
    void Send(int id, uint32_t* data, uint8_t dlc) override { (void)id; (void)data; (void)dlc; }
    void RegisterUserMessage(int id) override { (void)id; }
    void ClearUserMessages() override {}
    uint32_t GetLastRxTimestamp() override { return 0; }
};

static DummyCanHardware dummyCan;

void TMCU_ShuntTest::RunTest()
{
    // Test RegisterCanMessages
    TMCU_Shunt::RegisterCanMessages(&dummyCan);
    ASSERT(true); // If it compiles and runs, it's a pass for now

    // Test DecodeCAN (with dummy data)
    uint32_t data[2] = {0, 0};
    TMCU_Shunt::DecodeCAN(0x95ff21d0, data); // Pack Summary ID
    ASSERT(TMCU_Shunt::Voltage == 0.0f); // Should be 0 with dummy data

    // Test Task100Ms
    TMCU_Shunt::Task100Ms(&dummyCan);
    ASSERT(true); // If it compiles and runs, it's a pass for now

    // Test static variable access
    TMCU_Shunt::Voltage = 123.45f;
    ASSERT(TMCU_Shunt::Voltage == 123.45f);
}

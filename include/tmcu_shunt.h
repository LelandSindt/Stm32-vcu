#ifndef TMCU_SHUNT_H
#define TMCU_SHUNT_H

#include <stdint.h>
#include "canhardware.h"

class TMCU
{
public:
    static void Initialize(CanHardware* can);
    static void SendRequest();
    static void DecodeCAN(int id, uint32_t data[2]);
    static void Task100ms();
    static void Reset();

    static float Voltage;
    static float Current;
    static uint32_t last_rx;
};

#endif // TMCU_SHUNT_H

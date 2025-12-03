/*
 * ToDo ... update this header?
 * This library supports ISA Scale IVT Modular current/voltage sensor device.
 * These devices measure current, up to three voltages, and provide temperature
 * compensation.
 *
 * This library was written by Jack Rickard of EVtv - http://www.evtv.me
 * copyright 2014
 *
 * You are licensed to use this library for any purpose, commercial or private,
 * without restriction.
 */

#include "my_fp.h"
#include "my_math.h"
#include "params.h"
#include "stm32_can.h"
#include <tmcu.h>

uint16_t framecount = 0;
bool firstframe = true;

int32_t TMCU::Amperes;
//int32_t TMCU::Ah;
//int32_t TMCU::KW;
//int32_t TMCU::KWh;
int32_t TMCU::Voltage = 0;
//int32_t TMCU::Voltage2 = 0;
//int32_t TMCU::Voltage3 = 0;
//int32_t TMCU::Temperature;

#define FLASH_DELAY 8000000
static void delay(void) // delay used for isa setup fumction. probably much
                        // better ways but its used only once.......
{
  int i;
  for (i = 0; i < FLASH_DELAY; i++) /* Wait a bit. */
    __asm__("nop");
}

void TMCU::DecodeCAN(int id, uint32_t data[2]) {
  switch (id) {
  case 0xXXX:
    TMCU::handleXXX(data); // MCU PackSummary
    break;
  }
}

void TMCU::RegisterCanMessages(CanHardware *can) {
  can->RegisterUserMessage(0xXXX); // MCU PackSummary 
}

void TMCU::initialize(CanHardware *can) {

  //Todo:  figure out what needs to be done to initialize the TMCU... 
  uint8_t bytes[8];

  firstframe = false;
  STOP(can);
  delay();
  for (int i = 0; i < 9; i++) {
    bytes[0] = (0x20 + i);
    bytes[1] = 0x42;
    bytes[2] = 0x00;
    bytes[3] = 0x64;
    bytes[4] = 0x00;
    bytes[5] = 0x00;
    bytes[6] = 0x00;
    bytes[7] = 0x00;

    can->Send(0x411, (uint32_t *)bytes, 8);
    delay();

    sendSTORE(can);
    delay();
  }
  START(can);
  delay();
}


/********* Private functions *******/

void TMCU::handleXXX(uint32_t data[2]) // Amperes and Voltage 

{

  //Todo:  figure out how to parse Amperes and Voltage... 
  uint8_t *bytes =
      (uint8_t *)data; // arrgghhh this converts the two 32bit array into bytes.
                       // See comments are useful:)
  Amperes =
      ((bytes[5] << 24) | (bytes[4] << 16) | (bytes[3] << 8) | (bytes[2]));
}


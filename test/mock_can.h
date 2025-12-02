#ifndef MOCK_CAN_H_INCLUDED
#define MOCK_CAN_H_INCLUDED

#include "canhardware.h"
#include <iostream>

class MockCan : public CanHardware
{
public:
    MockCan() : last_id(0) {}
    virtual int Send(uint32_t id, const void* data, uint8_t dlc) {
        last_id = id;
        for (int i = 0; i < dlc; i++) {
            last_data[i] = ((uint8_t*)data)[i];
        }
        return 0;
    }
    virtual int RegisterUserMessage(uint32_t id) { return 0; }
    virtual void ClearUserMessages() {}
    virtual void AddCallback(ICanCallback* cb) {}
    virtual uint32_t GetLastRxTimestamp() { return 0; }

    uint32_t GetLastId() { return last_id; }
    const uint8_t* GetLastData() { return last_data; }

private:
    uint32_t last_id;
    uint8_t last_data[8];
};

#endif // MOCK_CAN_H_INCLUDED

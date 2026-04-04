#pragma once

#include <stdint.h>

class MCP251863
{
public:
    MCP251863(uint8_t index, uint8_t cs_pin, uint8_t standby_pin, uint8_t power_pin);

    bool begin();
    void sendMessage(uint32_t id, const uint8_t *data, uint8_t len);
    void receiveMessages();

private:
    bool initialize();

    uint8_t _index;
    uint8_t _cs_pin;
    uint8_t _standby_pin;
    uint8_t _power_pin;
};

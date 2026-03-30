#pragma once

#include <stdint.h>

class MCP251863_CAN
{
public:
    explicit MCP251863_CAN(uint8_t index);

    bool begin();
    void sendMessage(uint32_t id, const uint8_t *data, uint8_t len);
    void receiveMessages();

private:
    bool initialize();

    uint8_t _index;
};

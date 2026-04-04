#ifndef MCP251863_H
#define MCP251863_H

#include <stdint.h>
#include "hardware/spi.h"

class MCP251863
{
public:
    // One-time bus setup: call after constructing instances, before initialize().
    static void setup(spi_inst_t *spi_port, uint pin_miso, uint pin_sck, uint pin_mosi, uint8_t clk_pin);

    MCP251863(uint8_t index, uint8_t cs_pin, uint8_t standby_pin, uint8_t power_pin);

    bool initialize();
    void sendMessage(uint32_t id, const uint8_t *data, uint8_t len);
    void receiveMessages();

private:

    uint8_t _index;
    uint8_t _cs_pin;
    uint8_t _standby_pin;
    uint8_t _power_pin;
};

#endif // MCP251863_H

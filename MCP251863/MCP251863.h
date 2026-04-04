#pragma once

#include <stdint.h>
#include "hardware/spi.h"
#include "canfdspi/SpiDevice.hpp"
#include "canfdspi/CanFdSpi.hpp"

class MCP251863 {
public:
    MCP251863(spi_inst_t* port, uint cs_pin, uint standby_pin, uint power_pin);

    bool begin();
    void sendMessage(uint32_t id, const uint8_t* data, uint8_t len);
    void receiveMessages();

private:
    bool initialize();

    canfdspi::SpiDevice _spiDevice;
    canfdspi::CanFdSpi  _can;
    uint _standby_pin;
    uint _power_pin;
};

#pragma once

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <stdint.h>

#define SPI_DEFAULT_BUFFER_LENGTH 96

namespace canfdspi {

class SpiDevice {
public:
    // One-time SPI bus init (spi_init, pin mux). Call once before creating devices.
    static void initBus(spi_inst_t* port, uint pin_miso, uint pin_sck, uint pin_mosi);

    SpiDevice(spi_inst_t* port, uint pin_cs);

    int8_t transfer(uint8_t* tx, uint8_t* rx, uint16_t size);

private:
    spi_inst_t* _port;
    uint        _cs;
};

} // namespace canfdspi

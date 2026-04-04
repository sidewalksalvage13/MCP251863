#ifndef CAN_H
#define CAN_H

#include <stdio.h>
#include "pico/stdlib.h"
#include "MCP251863/MCP251863.h"

// SPI pins (spi0)
#define PIN_MISO 12 //RX
#define PIN_CS   6
#define PIN_SCK  14
#define PIN_MOSI 15 //TX

#define SPI_PORT spi1

#define PEDAL_MESSAGE_ID 0xE7
#define MIN_PEDAL_VALUE 0x140
#define MAX_PEDAL_VALUE 0xCCD
const uint16_t PEDAL_VALUE_RANGE = MAX_PEDAL_VALUE - MIN_PEDAL_VALUE;

class Can
{
    private:
        uint16_t pedal_position = 0;
        MCP251863* mcp251863;

    public:
        Can();
        void read();
        void print_status();
        float get_last_reading();
};

#endif
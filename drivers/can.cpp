#include "can.h"

Can::Can()
{
    mcp251863 = new MCP251863(0, PIN_CS, CAN0_STBY, CAN0_ENABLE),
    MCP251863::setup(SPI_PORT, PIN_MISO, PIN_SCK, PIN_MOSI, CAN_CLK);
    mcp251863->initialize();
    mcp251863->addFilter(0x0E7, 0x7FF);
}

void Can::read()
{
    if (mcp251863->hasNewMessage()) {
        uint8_t buf[8];
        uint8_t len;
        if (mcp251863->getLatestMessage(0x0E7, buf, &len)) {
            pedal_position = ((buf[0] << 4) | (buf[1] >> 4));
        }
    }
}

void Can::print_status()
{
    double inches = (double)(pedal_position - 0x140) / 1856;
    float percent = get_last_reading();
    printf("Last read Pedal Position Raw: %3X - Inches: %1.2f - Percent: %1.3f\n", pedal_position, inches, percent);
}

float Can::get_last_reading()
{
    return (float)(pedal_position - MIN_PEDAL_VALUE) / PEDAL_VALUE_RANGE;
}
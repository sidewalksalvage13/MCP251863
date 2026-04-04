#include "SpiDevice.hpp"

namespace canfdspi {

void SpiDevice::initBus(spi_inst_t* port, uint pin_miso, uint pin_sck, uint pin_mosi)
{
    // MCP251863 requires SPI mode 0,0 (CPOL=0, CPHA=0), MSB first.
    spi_init(port, 1000 * 1000);
    spi_set_format(port, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_set_function(pin_miso, GPIO_FUNC_SPI);
    gpio_set_function(pin_sck,  GPIO_FUNC_SPI);
    gpio_set_function(pin_mosi, GPIO_FUNC_SPI);
}

SpiDevice::SpiDevice(spi_inst_t* port, uint pin_cs)
    : _port(port)
    , _cs(pin_cs)
{
    gpio_init(_cs);
    gpio_set_dir(_cs, GPIO_OUT);
    gpio_put(_cs, 1);
}

int8_t SpiDevice::transfer(uint8_t* tx, uint8_t* rx, uint16_t size)
{
    gpio_put(_cs, 0);
    spi_write_read_blocking(_port, tx, rx, size);
    gpio_put(_cs, 1);
    return 0;
}

} // namespace canfdspi

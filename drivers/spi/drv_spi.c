/*******************************************************************************
  SPI Driver: Implementation (Raspberry Pi Pico SDK)

  Implements DRV_SPI_Initialize(), DRV_SPI_RegisterCS(), and
  DRV_SPI_TransferData() using the Pico SDK hardware_spi library.
  CS is driven manually via GPIO so that the Microchip CAN driver controls
  the transaction boundaries correctly.
*******************************************************************************/

#include "drv_spi.h"

#define CS_PIN_UNREGISTERED 0xFF

static spi_inst_t *s_spi_port;
static uint s_cs_pins[SPI_MAX_DEVICES];

void DRV_SPI_Initialize(spi_inst_t *spi_port, uint pin_miso, uint pin_sck, uint pin_mosi)
{
    s_spi_port = spi_port;

    for (int i = 0; i < SPI_MAX_DEVICES; i++)
        s_cs_pins[i] = CS_PIN_UNREGISTERED;

    // MCP251863 requires SPI mode 0,0 (CPOL=0, CPHA=0), MSB first.
    // 1 MHz is a safe starting speed; raise to up to 10 MHz if needed.
    spi_init(s_spi_port, 1000 * 1000);
    spi_set_format(s_spi_port, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_set_function(pin_miso, GPIO_FUNC_SPI);
    gpio_set_function(pin_sck,  GPIO_FUNC_SPI);
    gpio_set_function(pin_mosi, GPIO_FUNC_SPI);
}

void DRV_SPI_RegisterCS(uint8_t deviceIndex, uint pin_cs)
{
    if (deviceIndex >= SPI_MAX_DEVICES)
        return;

    s_cs_pins[deviceIndex] = pin_cs;

    gpio_init(pin_cs);
    gpio_set_dir(pin_cs, GPIO_OUT);
    gpio_put(pin_cs, 1);
}

int8_t DRV_SPI_TransferData(uint8_t spiSlaveDeviceIndex,
                            uint8_t *SpiTxData,
                            uint8_t *SpiRxData,
                            uint16_t spiTransferSize)
{
    if (spiSlaveDeviceIndex >= SPI_MAX_DEVICES)
        return -1;

    uint cs_pin = s_cs_pins[spiSlaveDeviceIndex];
    if (cs_pin == CS_PIN_UNREGISTERED)
        return -1;

    gpio_put(cs_pin, 0);
    spi_write_read_blocking(s_spi_port, SpiTxData, SpiRxData, spiTransferSize);
    gpio_put(cs_pin, 1);

    return 0;
}

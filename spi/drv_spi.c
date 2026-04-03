/*******************************************************************************
  SPI Driver: Implementation (Raspberry Pi Pico SDK)

  Implements DRV_SPI_Initialize() and DRV_SPI_TransferData() using the
  Pico SDK hardware_spi library. CS is driven manually via GPIO so that
  the Microchip CAN driver controls the transaction boundaries correctly.
*******************************************************************************/

#include "drv_spi.h"

static spi_inst_t *s_spi_port;
static uint s_cs0;
static uint s_cs1;

void DRV_SPI_Initialize(spi_inst_t *spi_port, uint pin_miso, uint pin_sck, uint pin_mosi, uint pin_cs0, uint pin_cs1)
{
    s_spi_port = spi_port;
    s_cs0 = pin_cs0;
    s_cs1 = pin_cs1;

    // MCP251863 requires SPI mode 0,0 (CPOL=0, CPHA=0), MSB first.
    // 1 MHz is a safe starting speed; raise to up to 10 MHz if needed.
    spi_init(s_spi_port, 1000 * 1000);
    spi_set_format(s_spi_port, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_set_function(pin_miso, GPIO_FUNC_SPI);
    gpio_set_function(pin_sck,  GPIO_FUNC_SPI);
    gpio_set_function(pin_mosi, GPIO_FUNC_SPI);

    // CS lines are active-low, software-controlled
    gpio_init(pin_cs0);
    gpio_set_dir(pin_cs0, GPIO_OUT);
    gpio_put(pin_cs0, 1);

    gpio_init(pin_cs1);
    gpio_set_dir(pin_cs1, GPIO_OUT);
    gpio_put(pin_cs1, 1);
}

int8_t DRV_SPI_TransferData(uint8_t spiSlaveDeviceIndex,
                            uint8_t *SpiTxData,
                            uint8_t *SpiRxData,
                            uint16_t spiTransferSize)
{
    uint cs_pin = (spiSlaveDeviceIndex == 0) ? s_cs0 : s_cs1;

    gpio_put(cs_pin, 0);
    spi_write_read_blocking(s_spi_port, SpiTxData, SpiRxData, spiTransferSize);
    gpio_put(cs_pin, 1);

    return 0;
}

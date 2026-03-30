/*******************************************************************************
  SPI Driver: Implementation (Raspberry Pi Pico SDK)

  Implements DRV_SPI_Initialize() and DRV_SPI_TransferData() using the
  Pico SDK hardware_spi library. CS is driven manually via GPIO so that
  the Microchip CAN driver controls the transaction boundaries correctly.
*******************************************************************************/

#include "drv_spi.h"

void DRV_SPI_Initialize(void)
{
    // MCP251863 requires SPI mode 0,0 (CPOL=0, CPHA=0), MSB first.
    // 1 MHz is a safe starting speed; raise to up to 10 MHz if needed.
    spi_init(SPI_PORT, 1000 * 1000);
    spi_set_format(SPI_PORT, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_set_function(PIN_MISO, GPIO_FUNC_SPI);
    gpio_set_function(PIN_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);

    // CS lines are active-low, software-controlled
    gpio_init(PIN_CS0);
    gpio_set_dir(PIN_CS0, GPIO_OUT);
    gpio_put(PIN_CS0, 1);

    gpio_init(PIN_CS1);
    gpio_set_dir(PIN_CS1, GPIO_OUT);
    gpio_put(PIN_CS1, 1);
}

int8_t DRV_SPI_TransferData(uint8_t spiSlaveDeviceIndex,
                             uint8_t *SpiTxData,
                             uint8_t *SpiRxData,
                             uint16_t spiTransferSize)
{
    uint cs_pin = (spiSlaveDeviceIndex == 0) ? PIN_CS0 : PIN_CS1;

    gpio_put(cs_pin, 0);
    spi_write_read_blocking(SPI_PORT, SpiTxData, SpiRxData, spiTransferSize);
    gpio_put(cs_pin, 1);

    return 0;
}

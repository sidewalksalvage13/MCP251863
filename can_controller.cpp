#include <stdio.h>
#include <tusb.h>
#include "pico/stdlib.h"
#include "drivers/MCP251863/MCP251863.h"

// ---------------------------------------------------------------------------
// Hardware configuration
// ---------------------------------------------------------------------------

#define SPI_PORT            spi1
#define DRV_CANFDSPI_INDEX_0    0
#define DRV_CANFDSPI_INDEX_1    1

#define PIN_CAN_CLK         13
#define PIN_SPI_MISO        12
#define PIN_SPI_SCK         14
#define PIN_SPI_MOSI        15
#define PIN_CAN0_CS         6
#define PIN_CAN0_STANDBY    4
#define PIN_CAN0_POWER      8
#define PIN_CAN1_CS         11
#define PIN_CAN1_STANDBY    5
#define PIN_CAN1_POWER      7

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int main()
{
    stdio_init_all();

    while(!tud_cdc_connected())
    {
        sleep_ms(100);
    }
    printf("Connected\n");

    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, true);
    gpio_put(PICO_DEFAULT_LED_PIN, true);

    MCP251863 can[2] = {
        MCP251863(DRV_CANFDSPI_INDEX_0, PIN_CAN0_CS, PIN_CAN0_STANDBY, PIN_CAN0_POWER),
        MCP251863(DRV_CANFDSPI_INDEX_1, PIN_CAN1_CS, PIN_CAN1_STANDBY, PIN_CAN1_POWER)
    };

    MCP251863::setup(SPI_PORT, PIN_SPI_MISO, PIN_SPI_SCK, PIN_SPI_MOSI, PIN_CAN_CLK);

    can[DRV_CANFDSPI_INDEX_0].initialize();
    can[DRV_CANFDSPI_INDEX_0].addFilter(0x0E7, 0x7FF);

    can[DRV_CANFDSPI_INDEX_1].initialize();

    while (true) {
        can[DRV_CANFDSPI_INDEX_0].receiveMessages();
        can[DRV_CANFDSPI_INDEX_1].receiveMessages();
    }
}


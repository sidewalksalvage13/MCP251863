#include <stdio.h>
#include <tusb.h>
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "spi/drv_spi.h"
#include "MCP251863/MCP251863_CAN.h"

// ---------------------------------------------------------------------------
// Forward declarations
// ---------------------------------------------------------------------------

static void setup_can_clock(void);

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

    gpio_init(4);
    gpio_set_dir(4, true);
    gpio_put(4, false);

    gpio_init(8);
    gpio_set_dir(8, true);
    gpio_put(8, true);

    // Output 4 MHz clock on GPIO13 (GPOUT0) for the MCP251863 clock input.
    // Must be set up before SPI so the chip's oscillator is running first.
    setup_can_clock();
    sleep_ms(10);  // allow clock to stabilise

    // Initialise SPI hardware
    DRV_SPI_Initialize();

    MCP251863_CAN can[2] = {
        MCP251863_CAN(DRV_CANFDSPI_INDEX_0),
        MCP251863_CAN(DRV_CANFDSPI_INDEX_1)
    };

    can[DRV_CANFDSPI_INDEX_0].begin();
    can[DRV_CANFDSPI_INDEX_1].begin();

    while (true) {
        can[DRV_CANFDSPI_INDEX_0].receiveMessages();
        can[DRV_CANFDSPI_INDEX_1].receiveMessages();
    }
}

// ---------------------------------------------------------------------------
// Clock output: 4 MHz on GPIO13 via GPOUT0
// ---------------------------------------------------------------------------

static void setup_can_clock(void)
{
    uint32_t sys_hz = clock_get_hz(clk_sys);
    float    div    = (float)sys_hz / 4000000.0f;
    clock_gpio_init(13, CLOCKS_CLK_GPOUT0_CTRL_AUXSRC_VALUE_CLK_SYS, div);
}

#include <stdio.h>
#include <tusb.h>
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "drivers/spi/drv_spi.h"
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

    // Output 4 MHz clock on GPIO13 (GPOUT0) for the MCP251863 clock input.
    // Must be set up before SPI so the chip's oscillator is running first.
    setup_can_clock();
    sleep_ms(10);  // allow clock to stabilise

    // Initialise SPI hardware
    DRV_SPI_Initialize(SPI_PORT, PIN_SPI_MISO, PIN_SPI_SCK, PIN_SPI_MOSI);

    MCP251863 can[2] = {
        MCP251863(DRV_CANFDSPI_INDEX_0, PIN_CAN0_CS, PIN_CAN0_STANDBY, PIN_CAN0_POWER),
        MCP251863(DRV_CANFDSPI_INDEX_1, PIN_CAN1_CS, PIN_CAN1_STANDBY, PIN_CAN1_POWER)
    };

    can[DRV_CANFDSPI_INDEX_0].initialize();
    can[DRV_CANFDSPI_INDEX_1].initialize();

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
    clock_gpio_init(PIN_CAN_CLK, CLOCKS_CLK_GPOUT0_CTRL_AUXSRC_VALUE_CLK_SYS, div);
}

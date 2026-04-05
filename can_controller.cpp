#include <stdio.h>
#include <tusb.h>
#include "pico/stdlib.h"
#include "drivers/can.h"
#include "core/state_machine.h"
#include "core/idle.h"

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


    Can can = Can();

    State_Machine sm = State_Machine(new Idle(&can));

    while (true) {
        sm.run();
    }
}


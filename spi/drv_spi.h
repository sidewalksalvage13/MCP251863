/*******************************************************************************
  SPI Driver: Header File (Raspberry Pi Pico SDK implementation)

  Replaces the Microchip ASF-based drv_spi.h for use with the RP2040/RP2350
  Pico SDK. Implements the same interface expected by drv_canfdspi_api.c.
*******************************************************************************/

#ifndef _DRV_SPI_H
#define _DRV_SPI_H

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <stdint.h>

// ---------------------------------------------------------------------------
// Hardware pin mapping - adjust to match your wiring
// ---------------------------------------------------------------------------
#define SPI_PORT    spi1
#define PIN_MISO    12
#define PIN_CS0     6   // CS for CAN controller 0 (INDEX_0)
#define PIN_CS1     11  // CS for CAN controller 1 (INDEX_1)
#define PIN_SCK     14
#define PIN_MOSI    15

// ---------------------------------------------------------------------------
// Constants expected by drv_canfdspi_api.c
// ---------------------------------------------------------------------------

// Index selects which CS line to assert (single device = index 0)
#define DRV_CANFDSPI_INDEX_0        0
#define DRV_CANFDSPI_INDEX_1        1

// Size of the shared SPI transfer buffers in drv_canfdspi_api.c
#define SPI_DEFAULT_BUFFER_LENGTH   96

// No-operation placeholder (used in original Microchip driver)
#define Nop() __asm volatile("nop")

// ---------------------------------------------------------------------------
// Function declarations
// ---------------------------------------------------------------------------

#ifdef __cplusplus
extern "C" {
#endif

//! Initialise SPI peripheral and GPIO pins
void DRV_SPI_Initialize(void);

//! Perform a full-duplex SPI transfer (CS asserted for the duration)
int8_t DRV_SPI_TransferData(uint8_t spiSlaveDeviceIndex,
                             uint8_t *SpiTxData,
                             uint8_t *SpiRxData,
                             uint16_t spiTransferSize);

#ifdef __cplusplus
}
#endif

#endif  // _DRV_SPI_H

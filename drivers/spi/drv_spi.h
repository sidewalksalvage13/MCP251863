// drv_spi.h — SPI bus driver for the RP2040
//
// Wraps the Pico SDK SPI peripheral. Supports up to SPI_MAX_DEVICES devices
// on a single shared bus, each with its own chip-select pin managed via
// DRV_SPI_RegisterCS(). All devices on the bus share the same MISO/SCK/MOSI
// lines and run at the fixed baud rate configured in DRV_SPI_Initialize().

#ifndef _DRV_SPI_H
#define _DRV_SPI_H

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <stdint.h>

// Size of the shared SPI transfer buffers in drv_canfdspi_api.c
#define SPI_DEFAULT_BUFFER_LENGTH   96

// Maximum number of SPI devices (chip-select lines) supported
#define SPI_MAX_DEVICES             4

// ---------------------------------------------------------------------------
// Function declarations
// ---------------------------------------------------------------------------

#ifdef __cplusplus
extern "C" {
#endif

//! Initialise SPI peripheral and GPIO data pins (MISO, SCK, MOSI).
//! Call DRV_SPI_RegisterCS() for each device after this.
void DRV_SPI_Initialize(spi_inst_t *spi_port, uint pin_miso, uint pin_sck, uint pin_mosi);

//! Register a chip-select pin for the given device index.
//! Configures the GPIO and deasserts (drives high) the pin.
void DRV_SPI_RegisterCS(uint8_t deviceIndex, uint pin_cs);

//! Perform a full-duplex SPI transfer (CS asserted for the duration)
int8_t DRV_SPI_TransferData(uint8_t spiSlaveDeviceIndex,
                             uint8_t *SpiTxData,
                             uint8_t *SpiRxData,
                             uint16_t spiTransferSize);

#ifdef __cplusplus
}
#endif

#endif  // _DRV_SPI_H

// MCP251863.h — driver for the Microchip MCP251863 CAN FD controller
//
// The MCP251863 is an SPI-attached CAN FD controller. This driver operates
// it in classic CAN mode at 500 kbps with a 4 MHz external clock (supplied
// by the RP2040 clock output) driving an internal 10x PLL to 40 MHz.
//
// Typical initialisation sequence:
//   1. Construct one MCP251863 per device.
//   2. Call MCP251863::setup() once to start the clock output and SPI bus.
//   3. Call initialize() on each instance.
//   4. Optionally call addFilter() on each instance to restrict accepted IDs.
//      Without any addFilter() calls the device accepts all frames.

#ifndef MCP251863_H
#define MCP251863_H

#include <stdint.h>
#include "hardware/spi.h"

class MCP251863
{
private:
    uint8_t _index;         // SPI device index (used to select the correct CS)
    uint8_t _cs_pin;        // GPIO pin number for this device's chip select
    uint8_t _standby_pin;   // GPIO pin that drives the transceiver standby line
    uint8_t _power_pin;     // GPIO pin that enables power to the transceiver
    uint8_t _next_filter;   // Next hardware filter slot to assign (0–31)

public:
    // One-time bus setup: starts the 4 MHz clock output on clk_pin and
    // initialises the SPI peripheral. Call after constructing all instances
    // but before calling initialize() on any of them.
    static void setup(spi_inst_t *spi_port, uint pin_miso, uint pin_sck, uint pin_mosi, uint8_t clk_pin);

    // Construct a device handle. No hardware access occurs here.
    MCP251863(uint8_t index, uint8_t cs_pin, uint8_t standby_pin, uint8_t power_pin);

    // Bring up this device: configures GPIO, verifies SPI comms, sets up the
    // oscillator/PLL, bit timing, TX queue, RX FIFO, and switches to classic
    // CAN mode. Returns false if the oscillator or mode transition times out.
    bool initialize();

    // Add a standard-frame ID filter. Slots are assigned sequentially starting
    // at 0; the first call replaces the default accept-all filter.
    // mask bits: 1 = must match, 0 = don't care.
    // Must be called after initialize(). Returns false if all 32 slots are used.
    bool addFilter(uint32_t id, uint32_t mask);

    // Transmit a standard CAN frame. id is the 11-bit CAN ID; data/len are
    // the payload (max 8 bytes). Skips silently if the TX queue is full.
    void sendMessage(uint32_t id, const uint8_t *data, uint8_t len);

    // Drain the HW RX FIFO and print every received frame to stdout.
    void receiveMessages();

    // Returns true if at least one message is waiting in the HW FIFO.
    // Does not consume any messages.
    bool hasNewMessage();

    // Drains the HW FIFO and returns the latest message matching the given
    // CAN ID. dataOut must point to a caller-supplied buffer of at least 8
    // bytes. Returns false if no matching message was found. This method
    // consumes all messages in the FIFO — use instead of receiveMessages(),
    // not alongside it.
    bool getLatestMessage(uint32_t id, uint8_t *dataOut, uint8_t *lenOut);
};

#endif // MCP251863_H

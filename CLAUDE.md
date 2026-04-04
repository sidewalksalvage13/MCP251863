# MCP251863 CAN FD Driver Project

## Overview

Raspberry Pi Pico 2 (RP2350) project that communicates with two MCP251863 dual CAN FD controllers over SPI. Uses Pico SDK 2.2.0, CMake build system, C++17.

## Architecture

- `can_controller.cpp` — Entry point. Sets up 4 MHz clock output, initializes SPI bus, creates two `MCP251863` instances, polls for received CAN messages.
- `MCP251863/` — High-level wrapper class. Handles power/standby GPIO, configures CAN for 500 kbps classic mode, provides `sendMessage()` and `receiveMessages()`.
- `canfdspi/` — Low-level C++ driver for MCP251Xfd chips (converted from Microchip's flat C API):
  - `SpiDevice.hpp/cpp` — SPI transport. `initBus()` (static, once) + per-device `transfer()`.
  - `CanFdSpi.hpp` — Main controller class declaration + inline TXQ/TEF wrappers.
  - `CanFdSpi_types.hpp` — All enums, structs, unions (hardware register layouts). Config structs have default constructors matching hardware reset values.
  - `CanFdSpi_registers.hpp` — Register addresses, register union types, reset value arrays.
  - `CanFdSpi_spi.cpp` — Low-level SPI register access (read/write byte/word/array/CRC).
  - `CanFdSpi_config.cpp` — Configure, operation mode, low power.
  - `CanFdSpi_tx.cpp` — Transmit FIFO/queue + TX events.
  - `CanFdSpi_rx.cpp` — Receive FIFO, filters + RX events.
  - `CanFdSpi_tef.cpp` — Transmit Event FIFO + TEF events.
  - `CanFdSpi_bittime.cpp` — Oscillator + bit-time configuration tables (40/20/10 MHz).
  - `CanFdSpi_gpio.cpp` — GPIO pin control.
  - `CanFdSpi_util.cpp` — Error handling, ECC, CRC, timestamps, DLC utilities.

Everything in `canfdspi/` lives in `namespace canfdspi`.

## Key Design Decisions

- No `CANFDSPI_MODULE_ID index` parameter — each `CanFdSpi` owns a `SpiDevice&` reference.
- Single-value output params use references (`T&`), array params stay as pointers (`T*`).
- Config struct defaults come from hardware reset value arrays (`canControlResetValues[]`, etc.), not hardcoded.
- TX and RX FIFOs share identical register layouts — some methods intentionally cross-call (e.g., `transmitChannelReset()` delegates to `receiveChannelReset()`).
- Bitfield unions (`REG_CiCON`, `REG_CiFIFOCON`, etc.) are kept as plain C-style `typedef union` — no `enum class` to avoid cast noise with hardware registers.

## Build

CMake-based Pico SDK project. Board target: `pico2`. USB stdio enabled, UART disabled.

```
C:\Users\lukea/.pico-sdk/ninja/v1.12.1/ninja.exe -C C:\code-ae\MCP251863/build
```

Requires Pico SDK toolchain (ninja, arm-none-eabi-gcc) — installed via VS Code Pico extension at `~/.pico-sdk/`.

## Hardware

- SPI1 bus: MISO=12, SCK=14, MOSI=15
- CAN0: CS=6, Standby=4, Power=8
- CAN1: CS=11, Standby=5, Power=7
- 4 MHz clock output on GPIO13 (GPOUT0) feeds MCP251863 oscillator input, with 10x PLL to 40 MHz internal.

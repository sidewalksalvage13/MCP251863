#include "CanFdSpi.hpp"
#include "CanFdSpi_registers.hpp"

namespace canfdspi {

// *****************************************************************************
// Section: GPIO

int8_t CanFdSpi::gpioModeConfigure(GPIO_PIN_MODE gpio0, GPIO_PIN_MODE gpio1)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_IOCON + 3;
    REG_IOCON iocon;
    iocon.word = 0;

    spiTransferError = readByte(a, iocon.byte[3]);
    if (spiTransferError) {
        return -1;
    }

    iocon.bF.PinMode0 = gpio0;
    iocon.bF.PinMode1 = gpio1;

    spiTransferError = writeByte(a, iocon.byte[3]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::gpioDirectionConfigure(GPIO_PIN_DIRECTION gpio0, GPIO_PIN_DIRECTION gpio1)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_IOCON;
    REG_IOCON iocon;
    iocon.word = 0;

    spiTransferError = readByte(a, iocon.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    iocon.bF.TRIS0 = gpio0;
    iocon.bF.TRIS1 = gpio1;

    spiTransferError = writeByte(a, iocon.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::gpioStandbyControlEnable()
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_IOCON;
    REG_IOCON iocon;
    iocon.word = 0;

    spiTransferError = readByte(a, iocon.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    iocon.bF.XcrSTBYEnable = 1;

    spiTransferError = writeByte(a, iocon.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::gpioStandbyControlDisable()
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_IOCON;
    REG_IOCON iocon;
    iocon.word = 0;

    spiTransferError = readByte(a, iocon.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    iocon.bF.XcrSTBYEnable = 0;

    spiTransferError = writeByte(a, iocon.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::gpioInterruptPinsOpenDrainConfigure(GPIO_OPEN_DRAIN_MODE mode)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_IOCON + 3;
    REG_IOCON iocon;
    iocon.word = 0;

    spiTransferError = readByte(a, iocon.byte[3]);
    if (spiTransferError) {
        return -1;
    }

    iocon.bF.INTPinOpenDrain = mode;

    spiTransferError = writeByte(a, iocon.byte[3]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::gpioTransmitPinOpenDrainConfigure(GPIO_OPEN_DRAIN_MODE mode)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_IOCON + 3;
    REG_IOCON iocon;
    iocon.word = 0;

    spiTransferError = readByte(a, iocon.byte[3]);
    if (spiTransferError) {
        return -1;
    }

    iocon.bF.TXCANOpenDrain = mode;

    spiTransferError = writeByte(a, iocon.byte[3]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::gpioPinSet(GPIO_PIN_POS pos, GPIO_PIN_STATE latch)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_IOCON + 1;
    REG_IOCON iocon;
    iocon.word = 0;

    spiTransferError = readByte(a, iocon.byte[1]);
    if (spiTransferError) {
        return -1;
    }

    switch (pos) {
        case GPIO_PIN_0:
            iocon.bF.LAT0 = latch;
            break;
        case GPIO_PIN_1:
            iocon.bF.LAT1 = latch;
            break;
        default:
            return -1;
            break;
    }

    spiTransferError = writeByte(a, iocon.byte[1]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::gpioPinRead(GPIO_PIN_POS pos, GPIO_PIN_STATE& state)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_IOCON + 2;
    REG_IOCON iocon;
    iocon.word = 0;

    spiTransferError = readByte(a, iocon.byte[2]);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    switch (pos) {
        case GPIO_PIN_0:
            state = (GPIO_PIN_STATE) iocon.bF.GPIO0;
            break;
        case GPIO_PIN_1:
            state = (GPIO_PIN_STATE) iocon.bF.GPIO1;
            break;
        default:
            return -1;
            break;
    }

    return spiTransferError;
}

int8_t CanFdSpi::gpioClockOutputConfigure(GPIO_CLKO_MODE mode)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_IOCON + 3;
    REG_IOCON iocon;
    iocon.word = 0;

    spiTransferError = readByte(a, iocon.byte[3]);
    if (spiTransferError) {
        return -1;
    }

    iocon.bF.SOFOutputEnable = mode;

    spiTransferError = writeByte(a, iocon.byte[3]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

} // namespace canfdspi

#include "CanFdSpi.hpp"
#include "CanFdSpi_registers.hpp"

namespace canfdspi {

// *****************************************************************************
// Section: Transmit Event FIFO
// *****************************************************************************

int8_t CanFdSpi::tefStatusGet(CAN_TEF_FIFO_STATUS& status)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    REG_CiTEFSTA ciTefSta;
    ciTefSta.word = 0;
    a = cREGADDR_CiTEFSTA;

    spiTransferError = readByte(a, ciTefSta.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    status = (CAN_TEF_FIFO_STATUS) (ciTefSta.byte[0] & CAN_TEF_FIFO_STATUS_MASK);

    return spiTransferError;
}

int8_t CanFdSpi::tefMessageGet(CAN_TEF_MSGOBJ& tefObj)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;
    uint32_t fifoReg[3];
    uint8_t n = 0;

    // Get FIFO registers
    a = cREGADDR_CiTEFCON;

    spiTransferError = readWordArray(a, fifoReg, 3);
    if (spiTransferError) {
        return -1;
    }

    // Get control
    REG_CiTEFCON ciTefCon;
    ciTefCon.word = fifoReg[0];

    // Get status
    REG_CiTEFSTA ciTefSta;
    ciTefSta.word = fifoReg[1];

    // Get address
    REG_CiFIFOUA ciTefUa;
    ciTefUa.word = fifoReg[2];
#ifdef USERADDRESS_TIMES_FOUR
    a = 4 * ciTefUa.bF.UserAddress;
#else
    a = ciTefUa.bF.UserAddress;
#endif
    a += cRAMADDR_START;

    // Number of bytes to read
    n = 8; // 8 header bytes

    if (ciTefCon.bF.TimeStampEnable) {
        n += 4; // Add 4 time stamp bytes
    }

    // Read rxObj using one access
    uint8_t ba[12];

    spiTransferError = readByteArray(a, ba, n);
    if (spiTransferError) {
        return -2;
    }

    // Assign message header
    REG_t myReg;

    myReg.byte[0] = ba[0];
    myReg.byte[1] = ba[1];
    myReg.byte[2] = ba[2];
    myReg.byte[3] = ba[3];
    tefObj.word[0] = myReg.word;

    myReg.byte[0] = ba[4];
    myReg.byte[1] = ba[5];
    myReg.byte[2] = ba[6];
    myReg.byte[3] = ba[7];
    tefObj.word[1] = myReg.word;

    if (ciTefCon.bF.TimeStampEnable) {
        myReg.byte[0] = ba[8];
        myReg.byte[1] = ba[9];
        myReg.byte[2] = ba[10];
        myReg.byte[3] = ba[11];
        tefObj.word[2] = myReg.word;
    } else {
        tefObj.word[2] = 0;
    }

    // Set UINC
    spiTransferError = tefUpdate();
    if (spiTransferError) {
        return -3;
    }

    return spiTransferError;
}

int8_t CanFdSpi::tefReset()
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Set FRESET
    a = cREGADDR_CiTEFCON + 1;
    REG_CiTEFCON ciTefCon;
    ciTefCon.word = 0;
    ciTefCon.bF.FRESET = 1;

    // Write byte
    spiTransferError = writeByte(a, ciTefCon.byte[1]);

    return spiTransferError;
}

int8_t CanFdSpi::tefUpdate()
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Set UINC
    a = cREGADDR_CiTEFCON + 1;
    REG_CiTEFCON ciTefCon;
    ciTefCon.word = 0;
    ciTefCon.bF.UINC = 1;

    // Write byte
    spiTransferError = writeByte(a, ciTefCon.byte[1]);

    return spiTransferError;
}

int8_t CanFdSpi::tefConfigure(CAN_TEF_CONFIG& config)
{
    int8_t spiTransferError = 0;

    // Setup FIFO
    REG_CiTEFCON ciTefCon;
    ciTefCon.word = canFifoResetValues[0];

    ciTefCon.bF.FifoSize = config.FifoSize;
    ciTefCon.bF.TimeStampEnable = config.TimeStampEnable;

    spiTransferError = writeWord(cREGADDR_CiTEFCON, ciTefCon.word);

    return spiTransferError;
}

// *****************************************************************************
// Section: TEF Events
// *****************************************************************************

int8_t CanFdSpi::tefEventGet(CAN_TEF_FIFO_EVENT& flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt flags
    REG_CiTEFSTA ciTefSta;
    ciTefSta.word = 0;
    a = cREGADDR_CiTEFSTA;

    spiTransferError = readByte(a, ciTefSta.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    flags = (CAN_TEF_FIFO_EVENT) (ciTefSta.byte[0] & CAN_TEF_FIFO_ALL_EVENTS);

    return spiTransferError;
}

int8_t CanFdSpi::tefEventEnable(CAN_TEF_FIFO_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt Enables
    a = cREGADDR_CiTEFCON;
    REG_CiTEFCON ciTefCon;
    ciTefCon.word = 0;

    spiTransferError = readByte(a, ciTefCon.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    ciTefCon.byte[0] |= (flags & CAN_TEF_FIFO_ALL_EVENTS);

    spiTransferError = writeByte(a, ciTefCon.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::tefEventDisable(CAN_TEF_FIFO_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt Enables
    a = cREGADDR_CiTEFCON;
    REG_CiTEFCON ciTefCon;
    ciTefCon.word = 0;

    spiTransferError = readByte(a, ciTefCon.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    ciTefCon.byte[0] &= ~(flags & CAN_TEF_FIFO_ALL_EVENTS);

    spiTransferError = writeByte(a, ciTefCon.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::tefEventOverflowClear()
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt Flags
    REG_CiTEFSTA ciTefSta;
    ciTefSta.word = 0;
    a = cREGADDR_CiTEFSTA;

    spiTransferError = readByte(a, ciTefSta.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    ciTefSta.byte[0] &= ~(CAN_TEF_FIFO_OVERFLOW_EVENT);

    spiTransferError = writeByte(a, ciTefSta.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

} // namespace canfdspi

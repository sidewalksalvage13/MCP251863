#include "CanFdSpi.hpp"
#include "CanFdSpi_registers.hpp"

namespace canfdspi {

// *****************************************************************************
// Section: CAN Receive — Filters
// *****************************************************************************

int8_t CanFdSpi::filterObjectConfigure(CAN_FILTER filter,
        CAN_FILTEROBJ_ID& id)
{
    uint16_t a;
    REG_CiFLTOBJ fObj;
    int8_t spiTransferError = 0;

    // Setup
    fObj.word = 0;
    fObj.bF = id;
    a = cREGADDR_CiFLTOBJ + (filter * CiFILTER_OFFSET);

    spiTransferError = writeWord(a, fObj.word);

    return spiTransferError;
}

int8_t CanFdSpi::filterMaskConfigure(CAN_FILTER filter,
        CAN_MASKOBJ_ID& mask)
{
    uint16_t a;
    REG_CiMASK mObj;
    int8_t spiTransferError = 0;

    // Setup
    mObj.word = 0;
    mObj.bF = mask;
    a = cREGADDR_CiMASK + (filter * CiFILTER_OFFSET);

    spiTransferError = writeWord(a, mObj.word);

    return spiTransferError;
}

int8_t CanFdSpi::filterToFifoLink(CAN_FILTER filter,
        CAN_FIFO_CHANNEL channel, bool enable)
{
    uint16_t a;
    REG_CiFLTCON_BYTE fCtrl;
    int8_t spiTransferError = 0;

    // Enable
    if (enable) {
        fCtrl.bF.Enable = 1;
    } else {
        fCtrl.bF.Enable = 0;
    }

    // Link
    fCtrl.bF.BufferPointer = channel;
    a = cREGADDR_CiFLTCON + filter;

    spiTransferError = writeByte(a, fCtrl.byte);

    return spiTransferError;
}

int8_t CanFdSpi::filterEnable(CAN_FILTER filter)
{
    uint16_t a;
    REG_CiFLTCON_BYTE fCtrl;
    int8_t spiTransferError = 0;

    a = cREGADDR_CiFLTCON + filter;

    spiTransferError = readByte(a, fCtrl.byte);
    if (spiTransferError) {
        return -1;
    }

    fCtrl.bF.Enable = 1;

    spiTransferError = writeByte(a, fCtrl.byte);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::filterDisable(CAN_FILTER filter)
{
    uint16_t a;
    REG_CiFLTCON_BYTE fCtrl;
    int8_t spiTransferError = 0;

    a = cREGADDR_CiFLTCON + filter;

    spiTransferError = readByte(a, fCtrl.byte);
    if (spiTransferError) {
        return -1;
    }

    fCtrl.bF.Enable = 0;

    spiTransferError = writeByte(a, fCtrl.byte);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::deviceNetFilterCountSet(CAN_DNET_FILTER_SIZE dnfc)
{
    uint8_t d = 0;
    int8_t spiTransferError = 0;

    // Read CiCON byte 0
    spiTransferError = readByte(cREGADDR_CiCON, d);
    if (spiTransferError) {
        return -1;
    }

    d &= 0x1f;
    d |= dnfc;

    spiTransferError = writeByte(cREGADDR_CiCON, d);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

// *****************************************************************************
// Section: CAN Receive — FIFO
// *****************************************************************************

int8_t CanFdSpi::receiveChannelConfigure(CAN_FIFO_CHANNEL channel,
        CAN_RX_FIFO_CONFIG& config)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    if (channel == CAN_TXQUEUE_CH0) {
        return -100;
    }

    // Setup FIFO
    REG_CiFIFOCON ciFifoCon;
    ciFifoCon.word = canFifoResetValues[0];

    ciFifoCon.rxBF.TxEnable = 0;
    ciFifoCon.rxBF.FifoSize = config.FifoSize;
    ciFifoCon.rxBF.PayLoadSize = config.PayLoadSize;
    ciFifoCon.rxBF.RxTimeStampEnable = config.RxTimeStampEnable;

    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);

    spiTransferError = writeWord(a, ciFifoCon.word);

    return spiTransferError;
}

int8_t CanFdSpi::receiveChannelStatusGet(CAN_FIFO_CHANNEL channel,
        CAN_RX_FIFO_STATUS& status)
{
    uint16_t a;
    REG_CiFIFOSTA ciFifoSta;
    int8_t spiTransferError = 0;

    ciFifoSta.word = 0;
    a = cREGADDR_CiFIFOSTA + (channel * CiFIFO_OFFSET);

    spiTransferError = readByte(a, ciFifoSta.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    status = (CAN_RX_FIFO_STATUS) (ciFifoSta.byte[0] & 0x0F);

    return spiTransferError;
}

int8_t CanFdSpi::receiveMessageGet(CAN_FIFO_CHANNEL channel,
        CAN_RX_MSGOBJ& rxObj, uint8_t* rxd, uint8_t nBytes)
{
    uint8_t n = 0;
    uint8_t i = 0;
    uint16_t a;
    uint32_t fifoReg[3];
    REG_CiFIFOCON ciFifoCon;
    REG_CiFIFOSTA ciFifoSta;
    REG_CiFIFOUA ciFifoUa;
    int8_t spiTransferError = 0;

    // Get FIFO registers
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);

    spiTransferError = readWordArray(a, fifoReg, 3);
    if (spiTransferError) {
        return -1;
    }

    // Check that it is a receive buffer
    ciFifoCon.word = fifoReg[0];
    if (ciFifoCon.txBF.TxEnable) {
        return -2;
    }

    // Get Status
    ciFifoSta.word = fifoReg[1];

    // Get address
    ciFifoUa.word = fifoReg[2];
#ifdef USERADDRESS_TIMES_FOUR
    a = 4 * ciFifoUa.bF.UserAddress;
#else
    a = ciFifoUa.bF.UserAddress;
#endif
    a += cRAMADDR_START;

    // Number of bytes to read
    n = nBytes + 8; // Add 8 header bytes

    if (ciFifoCon.rxBF.RxTimeStampEnable) {
        n += 4; // Add 4 time stamp bytes
    }

    // Make sure we read a multiple of 4 bytes from RAM
    if (n % 4) {
        n = (n + 3) & ~3;
    }

    // Read rxObj using one access
    uint8_t ba[MAX_MSG_SIZE];

    if (n > MAX_MSG_SIZE) {
        n = MAX_MSG_SIZE;
    }

    spiTransferError = readByteArray(a, ba, n);
    if (spiTransferError) {
        return -3;
    }

    // Assign message header
    REG_t myReg;

    myReg.byte[0] = ba[0];
    myReg.byte[1] = ba[1];
    myReg.byte[2] = ba[2];
    myReg.byte[3] = ba[3];
    rxObj.word[0] = myReg.word;

    myReg.byte[0] = ba[4];
    myReg.byte[1] = ba[5];
    myReg.byte[2] = ba[6];
    myReg.byte[3] = ba[7];
    rxObj.word[1] = myReg.word;

    if (ciFifoCon.rxBF.RxTimeStampEnable) {
        myReg.byte[0] = ba[8];
        myReg.byte[1] = ba[9];
        myReg.byte[2] = ba[10];
        myReg.byte[3] = ba[11];
        rxObj.word[2] = myReg.word;

        // Assign message data
        for (i = 0; i < nBytes; i++) {
            rxd[i] = ba[i + 12];
        }
    } else {
        rxObj.word[2] = 0;

        // Assign message data
        for (i = 0; i < nBytes; i++) {
            rxd[i] = ba[i + 8];
        }
    }

    // UINC channel
    spiTransferError = receiveChannelUpdate(channel);
    if (spiTransferError) {
        return -4;
    }

    return spiTransferError;
}

int8_t CanFdSpi::receiveChannelReset(CAN_FIFO_CHANNEL channel)
{
    uint16_t a = 0;
    REG_CiFIFOCON ciFifoCon;
    int8_t spiTransferError = 0;

    // Address and data
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET) + 1; // Byte that contains FRESET
    ciFifoCon.word = 0;
    ciFifoCon.rxBF.FRESET = 1;

    spiTransferError = writeByte(a, ciFifoCon.byte[1]);

    return spiTransferError;
}

int8_t CanFdSpi::receiveChannelUpdate(CAN_FIFO_CHANNEL channel)
{
    uint16_t a = 0;
    REG_CiFIFOCON ciFifoCon;
    int8_t spiTransferError = 0;
    ciFifoCon.word = 0;

    // Set UINC
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET) + 1; // Byte that contains FRESET
    ciFifoCon.rxBF.UINC = 1;

    // Write byte
    spiTransferError = writeByte(a, ciFifoCon.byte[1]);

    return spiTransferError;
}

// *****************************************************************************
// Section: RX FIFO Events
// *****************************************************************************

int8_t CanFdSpi::receiveChannelEventGet(CAN_FIFO_CHANNEL channel,
        CAN_RX_FIFO_EVENT& flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    if (channel == CAN_TXQUEUE_CH0) return -100;

    // Read Interrupt flags
    REG_CiFIFOSTA ciFifoSta;
    ciFifoSta.word = 0;
    a = cREGADDR_CiFIFOSTA + (channel * CiFIFO_OFFSET);

    spiTransferError = readByte(a, ciFifoSta.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    flags = (CAN_RX_FIFO_EVENT) (ciFifoSta.byte[0] & CAN_RX_FIFO_ALL_EVENTS);

    return spiTransferError;
}

int8_t CanFdSpi::receiveEventGet(uint32_t& rxif)
{
    int8_t spiTransferError = 0;

    spiTransferError = readWord(cREGADDR_CiRXIF, rxif);

    return spiTransferError;
}

int8_t CanFdSpi::receiveEventOverflowGet(uint32_t& rxovif)
{
    int8_t spiTransferError = 0;

    spiTransferError = readWord(cREGADDR_CiRXOVIF, rxovif);

    return spiTransferError;
}

int8_t CanFdSpi::receiveChannelIndexGet(CAN_FIFO_CHANNEL channel, uint8_t& idx)
{
    return transmitChannelIndexGet(channel, idx);
}

int8_t CanFdSpi::receiveChannelEventEnable(CAN_FIFO_CHANNEL channel,
        CAN_RX_FIFO_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    if (channel == CAN_TXQUEUE_CH0) return -100;

    // Read Interrupt Enables
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);
    REG_CiFIFOCON ciFifoCon;
    ciFifoCon.word = 0;

    spiTransferError = readByte(a, ciFifoCon.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    ciFifoCon.byte[0] |= (flags & CAN_RX_FIFO_ALL_EVENTS);

    spiTransferError = writeByte(a, ciFifoCon.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::receiveChannelEventDisable(CAN_FIFO_CHANNEL channel,
        CAN_RX_FIFO_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    if (channel == CAN_TXQUEUE_CH0) return -100;

    // Read Interrupt Enables
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);
    REG_CiFIFOCON ciFifoCon;
    ciFifoCon.word = 0;

    spiTransferError = readByte(a, ciFifoCon.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    ciFifoCon.byte[0] &= ~(flags & CAN_RX_FIFO_ALL_EVENTS);

    spiTransferError = writeByte(a, ciFifoCon.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::receiveChannelEventOverflowClear(CAN_FIFO_CHANNEL channel)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    if (channel == CAN_TXQUEUE_CH0) return -100;

    // Read Interrupt Flags
    REG_CiFIFOSTA ciFifoSta;
    ciFifoSta.word = 0;
    a = cREGADDR_CiFIFOSTA + (channel * CiFIFO_OFFSET);

    spiTransferError = readByte(a, ciFifoSta.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    ciFifoSta.byte[0] &= ~(CAN_RX_FIFO_OVERFLOW_EVENT);

    spiTransferError = writeByte(a, ciFifoSta.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

} // namespace canfdspi

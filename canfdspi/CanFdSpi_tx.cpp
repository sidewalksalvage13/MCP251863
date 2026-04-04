#include "CanFdSpi.hpp"
#include "CanFdSpi_registers.hpp"

namespace canfdspi {

// *****************************************************************************
// Section: CAN Transmit
// *****************************************************************************

int8_t CanFdSpi::transmitChannelConfigure(CAN_FIFO_CHANNEL channel,
        CAN_TX_FIFO_CONFIG& config)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Setup FIFO
    REG_CiFIFOCON ciFifoCon;
    ciFifoCon.word = canFifoResetValues[0];

    ciFifoCon.txBF.TxEnable = 1;
    ciFifoCon.txBF.FifoSize = config.FifoSize;
    ciFifoCon.txBF.PayLoadSize = config.PayLoadSize;
    ciFifoCon.txBF.TxAttempts = config.TxAttempts;
    ciFifoCon.txBF.TxPriority = config.TxPriority;
    ciFifoCon.txBF.RTREnable = config.RTREnable;

    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);

    spiTransferError = writeWord(a, ciFifoCon.word);

    return spiTransferError;
}

int8_t CanFdSpi::transmitQueueConfigure(CAN_TX_QUEUE_CONFIG& config)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Setup FIFO
    REG_CiTXQCON ciFifoCon;
    ciFifoCon.word = canFifoResetValues[0];

    ciFifoCon.txBF.TxEnable = 1;
    ciFifoCon.txBF.FifoSize = config.FifoSize;
    ciFifoCon.txBF.PayLoadSize = config.PayLoadSize;
    ciFifoCon.txBF.TxAttempts = config.TxAttempts;
    ciFifoCon.txBF.TxPriority = config.TxPriority;

    a = cREGADDR_CiTXQCON;
    spiTransferError = writeWord(a, ciFifoCon.word);

    return spiTransferError;
}

int8_t CanFdSpi::transmitChannelLoad(CAN_FIFO_CHANNEL channel,
        CAN_TX_MSGOBJ& txObj, const uint8_t* txd, uint32_t txdNumBytes, bool flush)
{
    uint16_t a;
    uint32_t fifoReg[3];
    uint32_t dataBytesInObject;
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

    // Check that it is a transmit buffer
    ciFifoCon.word = fifoReg[0];
    if (!ciFifoCon.txBF.TxEnable) {
        return -2;
    }

    // Check that DLC is big enough for data
    dataBytesInObject = dlcToDataBytes((CAN_DLC) txObj.bF.ctrl.DLC);
    if (dataBytesInObject < txdNumBytes) {
        return -3;
    }

    // Get status
    ciFifoSta.word = fifoReg[1];

    // Get address
    ciFifoUa.word = fifoReg[2];
#ifdef USERADDRESS_TIMES_FOUR
    a = 4 * ciFifoUa.bF.UserAddress;
#else
    a = ciFifoUa.bF.UserAddress;
#endif
    a += cRAMADDR_START;

    uint8_t txBuffer[MAX_MSG_SIZE];

    txBuffer[0] = txObj.byte[0];
    txBuffer[1] = txObj.byte[1];
    txBuffer[2] = txObj.byte[2];
    txBuffer[3] = txObj.byte[3];

    txBuffer[4] = txObj.byte[4];
    txBuffer[5] = txObj.byte[5];
    txBuffer[6] = txObj.byte[6];
    txBuffer[7] = txObj.byte[7];

    uint8_t i;
    for (i = 0; i < txdNumBytes; i++) {
        txBuffer[i + 8] = txd[i];
    }

    // Make sure we write a multiple of 4 bytes to RAM
    uint16_t n = 0;
    uint8_t j = 0;

    if (txdNumBytes % 4) {
        // Need to add bytes
        n = 4 - (txdNumBytes % 4);
        i = txdNumBytes + 8;

        for (j = 0; j < n; j++) {
            txBuffer[i + 8 + j] = 0;
        }
    }

    spiTransferError = writeByteArray(a, txBuffer, txdNumBytes + 8 + n);
    if (spiTransferError) {
        return -4;
    }

    // Set UINC and TXREQ
    spiTransferError = transmitChannelUpdate(channel, flush);
    if (spiTransferError) {
        return -5;
    }

    return spiTransferError;
}

int8_t CanFdSpi::transmitChannelFlush(CAN_FIFO_CHANNEL channel)
{
    uint8_t d = 0;
    uint16_t a = 0;
    int8_t spiTransferError = 0;

    // Address of TXREQ
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);
    a += 1;

    // Set TXREQ
    d = 0x02;

    spiTransferError = writeByte(a, d);

    return spiTransferError;
}

int8_t CanFdSpi::transmitChannelStatusGet(CAN_FIFO_CHANNEL channel,
        CAN_TX_FIFO_STATUS& status)
{
    uint16_t a = 0;
    uint32_t sta = 0;
    uint32_t fifoReg[2];
    REG_CiFIFOSTA ciFifoSta;
    REG_CiFIFOCON ciFifoCon;
    int8_t spiTransferError = 0;

    // Get FIFO registers
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);

    spiTransferError = readWordArray(a, fifoReg, 2);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    ciFifoCon.word = fifoReg[0];
    ciFifoSta.word = fifoReg[1];

    // Update status
    sta = ciFifoSta.byte[0];

    if (ciFifoCon.txBF.TxRequest) {
        sta |= CAN_TX_FIFO_TRANSMITTING;
    }

    status = (CAN_TX_FIFO_STATUS) (sta & CAN_TX_FIFO_STATUS_MASK);

    return spiTransferError;
}

int8_t CanFdSpi::transmitChannelReset(CAN_FIFO_CHANNEL channel)
{
    return receiveChannelReset(channel);
}

int8_t CanFdSpi::transmitChannelUpdate(CAN_FIFO_CHANNEL channel, bool flush)
{
    uint16_t a;
    REG_CiFIFOCON ciFifoCon;
    int8_t spiTransferError = 0;

    // Set UINC
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET) + 1; // Byte that contains FRESET
    ciFifoCon.word = 0;
    ciFifoCon.txBF.UINC = 1;

    // Set TXREQ
    if (flush) {
        ciFifoCon.txBF.TxRequest = 1;
    }

    spiTransferError = writeByte(a, ciFifoCon.byte[1]);
    if (spiTransferError) {
        return -1;
    }

    return spiTransferError;
}

int8_t CanFdSpi::transmitRequestSet(CAN_TXREQ_CHANNEL txreq)
{
    int8_t spiTransferError = 0;

    // Write TXREQ register
    uint32_t w = txreq;

    spiTransferError = writeWord(cREGADDR_CiTXREQ, w);

    return spiTransferError;
}

int8_t CanFdSpi::transmitRequestGet(uint32_t& txreq)
{
    int8_t spiTransferError = 0;

    spiTransferError = readWord(cREGADDR_CiTXREQ, txreq);

    return spiTransferError;
}

int8_t CanFdSpi::transmitChannelAbort(CAN_FIFO_CHANNEL channel)
{
    uint16_t a;
    uint8_t d;
    int8_t spiTransferError = 0;

    // Address
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);
    a += 1; // byte address of TXREQ

    // Clear TXREQ
    d = 0x00;

    spiTransferError = writeByte(a, d);

    return spiTransferError;
}

int8_t CanFdSpi::transmitAbortAll()
{
    uint8_t d;
    int8_t spiTransferError = 0;

    // Read CiCON byte 3
    spiTransferError = readByte((cREGADDR_CiCON + 3), d);
    if (spiTransferError) {
        return -1;
    }

    d |= 0x8;

    spiTransferError = writeByte((cREGADDR_CiCON + 3), d);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::transmitBandWidthSharingSet(CAN_TX_BANDWITH_SHARING txbws)
{
    uint8_t d = 0;
    int8_t spiTransferError = 0;

    // Read CiCON byte 3
    spiTransferError = readByte((cREGADDR_CiCON + 3), d);
    if (spiTransferError) {
        return -1;
    }

    d &= 0x0f;
    d |= (txbws << 4);

    spiTransferError = writeByte((cREGADDR_CiCON + 3), d);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

// *****************************************************************************
// Section: TX FIFO Events
// *****************************************************************************

int8_t CanFdSpi::transmitChannelEventGet(CAN_FIFO_CHANNEL channel,
        CAN_TX_FIFO_EVENT& flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt flags
    REG_CiFIFOSTA ciFifoSta;
    ciFifoSta.word = 0;
    a = cREGADDR_CiFIFOSTA + (channel * CiFIFO_OFFSET);

    spiTransferError = readByte(a, ciFifoSta.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    flags = (CAN_TX_FIFO_EVENT) (ciFifoSta.byte[0] & CAN_TX_FIFO_ALL_EVENTS);

    return spiTransferError;
}

int8_t CanFdSpi::transmitEventGet(uint32_t& txif)
{
    int8_t spiTransferError = 0;

    spiTransferError = readWord(cREGADDR_CiTXIF, txif);

    return spiTransferError;
}

int8_t CanFdSpi::transmitEventAttemptGet(uint32_t& txatif)
{
    int8_t spiTransferError = 0;

    spiTransferError = readWord(cREGADDR_CiTXATIF, txatif);

    return spiTransferError;
}

int8_t CanFdSpi::transmitChannelIndexGet(CAN_FIFO_CHANNEL channel, uint8_t& idx)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read index
    REG_CiFIFOSTA ciFifoSta;
    ciFifoSta.word = 0;
    a = cREGADDR_CiFIFOSTA + (channel * CiFIFO_OFFSET);

    spiTransferError = readWord(a, ciFifoSta.word);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    idx = ciFifoSta.txBF.FifoIndex;

    return spiTransferError;
}

int8_t CanFdSpi::transmitChannelEventEnable(CAN_FIFO_CHANNEL channel,
        CAN_TX_FIFO_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt Enables
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);
    REG_CiFIFOCON ciFifoCon;
    ciFifoCon.word = 0;

    spiTransferError = readByte(a, ciFifoCon.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    ciFifoCon.byte[0] |= (flags & CAN_TX_FIFO_ALL_EVENTS);

    spiTransferError = writeByte(a, ciFifoCon.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::transmitChannelEventDisable(CAN_FIFO_CHANNEL channel,
        CAN_TX_FIFO_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt Enables
    a = cREGADDR_CiFIFOCON + (channel * CiFIFO_OFFSET);
    REG_CiFIFOCON ciFifoCon;
    ciFifoCon.word = 0;

    spiTransferError = readByte(a, ciFifoCon.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    ciFifoCon.byte[0] &= ~(flags & CAN_TX_FIFO_ALL_EVENTS);

    spiTransferError = writeByte(a, ciFifoCon.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::transmitChannelEventAttemptClear(CAN_FIFO_CHANNEL channel)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt Enables
    a = cREGADDR_CiFIFOSTA + (channel * CiFIFO_OFFSET);
    REG_CiFIFOSTA ciFifoSta;
    ciFifoSta.word = 0;

    spiTransferError = readByte(a, ciFifoSta.byte[0]);
    if (spiTransferError) {
        return -1;
    }

    ciFifoSta.byte[0] &= ~CAN_TX_FIFO_ATTEMPTS_EXHAUSTED_EVENT;

    spiTransferError = writeByte(a, ciFifoSta.byte[0]);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

} // namespace canfdspi

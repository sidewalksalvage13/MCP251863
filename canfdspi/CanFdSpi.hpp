#pragma once

#include "SpiDevice.hpp"
#include "CanFdSpi_types.hpp"

namespace canfdspi {

class CanFdSpi {
public:
    explicit CanFdSpi(SpiDevice& spi);

    // -----------------------------------------------------------------------
    // SPI Access
    // -----------------------------------------------------------------------

    int8_t reset();

    int8_t readByte(uint16_t address, uint8_t& rxd);
    int8_t writeByte(uint16_t address, uint8_t txd);

    int8_t readWord(uint16_t address, uint32_t& rxd);
    int8_t writeWord(uint16_t address, uint32_t txd);

    int8_t readHalfWord(uint16_t address, uint16_t& rxd);
    int8_t writeHalfWord(uint16_t address, uint16_t txd);

    int8_t readByteArray(uint16_t address, uint8_t* rxd, uint16_t nBytes);
    int8_t writeByteArray(uint16_t address, const uint8_t* txd, uint16_t nBytes);

    int8_t writeByteSafe(uint16_t address, uint8_t txd);
    int8_t writeWordSafe(uint16_t address, uint32_t txd);

    int8_t readByteArrayWithCRC(uint16_t address, uint8_t* rxd, uint16_t nBytes,
                                bool fromRam, bool& crcIsCorrect);
    int8_t writeByteArrayWithCRC(uint16_t address, const uint8_t* txd, uint16_t nBytes,
                                 bool fromRam);

    int8_t readWordArray(uint16_t address, uint32_t* rxd, uint16_t nWords);
    int8_t writeWordArray(uint16_t address, const uint32_t* txd, uint16_t nWords);

    // -----------------------------------------------------------------------
    // Configuration
    // -----------------------------------------------------------------------

    int8_t configure(CAN_CONFIG& config);
    int8_t operationModeSelect(CAN_OPERATION_MODE opMode);
    CAN_OPERATION_MODE operationModeGet();
    int8_t lowPowerModeEnable();
    int8_t lowPowerModeDisable();

    // -----------------------------------------------------------------------
    // Transmit
    // -----------------------------------------------------------------------

    int8_t transmitChannelConfigure(CAN_FIFO_CHANNEL channel, CAN_TX_FIFO_CONFIG& config);
    int8_t transmitQueueConfigure(CAN_TX_QUEUE_CONFIG& config);
    int8_t transmitChannelLoad(CAN_FIFO_CHANNEL channel, CAN_TX_MSGOBJ& txObj,
                               const uint8_t* txd, uint32_t txdNumBytes, bool flush);
    int8_t transmitChannelFlush(CAN_FIFO_CHANNEL channel);
    int8_t transmitChannelStatusGet(CAN_FIFO_CHANNEL channel, CAN_TX_FIFO_STATUS& status);
    int8_t transmitChannelReset(CAN_FIFO_CHANNEL channel);
    int8_t transmitChannelUpdate(CAN_FIFO_CHANNEL channel, bool flush);
    int8_t transmitRequestSet(CAN_TXREQ_CHANNEL txreq);
    int8_t transmitRequestGet(uint32_t& txreq);
    int8_t transmitChannelAbort(CAN_FIFO_CHANNEL channel);
    int8_t transmitAbortAll();
    int8_t transmitBandWidthSharingSet(CAN_TX_BANDWITH_SHARING txbws);

    // TX Queue inline wrappers
    inline int8_t transmitQueueLoad(CAN_TX_MSGOBJ& txObj,
                                    const uint8_t* txd, uint32_t n, bool flush) {
        return transmitChannelLoad(CAN_TXQUEUE_CH0, txObj, txd, n, flush);
    }
    inline int8_t transmitQueueFlush() {
        return transmitChannelFlush(CAN_TXQUEUE_CH0);
    }
    inline int8_t transmitQueueStatusGet(CAN_TX_FIFO_STATUS& status) {
        return transmitChannelStatusGet(CAN_TXQUEUE_CH0, status);
    }
    inline int8_t transmitQueueReset() {
        return transmitChannelReset(CAN_TXQUEUE_CH0);
    }
    inline int8_t transmitQueueUpdate(bool flush) {
        return transmitChannelUpdate(CAN_TXQUEUE_CH0, flush);
    }
    inline int8_t transmitQueueAbort() {
        return transmitChannelAbort(CAN_TXQUEUE_CH0);
    }

    // -----------------------------------------------------------------------
    // Receive
    // -----------------------------------------------------------------------

    int8_t filterObjectConfigure(CAN_FILTER filter, CAN_FILTEROBJ_ID& id);
    int8_t filterMaskConfigure(CAN_FILTER filter, CAN_MASKOBJ_ID& mask);
    int8_t filterToFifoLink(CAN_FILTER filter, CAN_FIFO_CHANNEL channel, bool enable);
    int8_t filterEnable(CAN_FILTER filter);
    int8_t filterDisable(CAN_FILTER filter);
    int8_t deviceNetFilterCountSet(CAN_DNET_FILTER_SIZE dnfc);

    int8_t receiveChannelConfigure(CAN_FIFO_CHANNEL channel, CAN_RX_FIFO_CONFIG& config);
    int8_t receiveChannelStatusGet(CAN_FIFO_CHANNEL channel, CAN_RX_FIFO_STATUS& status);
    int8_t receiveMessageGet(CAN_FIFO_CHANNEL channel, CAN_RX_MSGOBJ& rxObj,
                             uint8_t* rxd, uint8_t nBytes);
    int8_t receiveChannelReset(CAN_FIFO_CHANNEL channel);
    int8_t receiveChannelUpdate(CAN_FIFO_CHANNEL channel);

    // -----------------------------------------------------------------------
    // Transmit Event FIFO (TEF)
    // -----------------------------------------------------------------------

    int8_t tefConfigure(CAN_TEF_CONFIG& config);
    int8_t tefStatusGet(CAN_TEF_FIFO_STATUS& status);
    int8_t tefMessageGet(CAN_TEF_MSGOBJ& tefObj);
    int8_t tefReset();
    int8_t tefUpdate();

    // -----------------------------------------------------------------------
    // Module Events
    // -----------------------------------------------------------------------

    int8_t moduleEventGet(CAN_MODULE_EVENT& flags);
    int8_t moduleEventEnable(CAN_MODULE_EVENT flags);
    int8_t moduleEventDisable(CAN_MODULE_EVENT flags);
    int8_t moduleEventClear(CAN_MODULE_EVENT flags);
    int8_t moduleEventRxCodeGet(CAN_RXCODE& rxCode);
    int8_t moduleEventTxCodeGet(CAN_TXCODE& txCode);
    int8_t moduleEventFilterHitGet(CAN_FILTER& filterHit);
    int8_t moduleEventIcodeGet(CAN_ICODE& icode);

    // -----------------------------------------------------------------------
    // TX FIFO Events
    // -----------------------------------------------------------------------

    int8_t transmitChannelEventGet(CAN_FIFO_CHANNEL channel, CAN_TX_FIFO_EVENT& flags);
    int8_t transmitEventGet(uint32_t& txif);
    int8_t transmitEventAttemptGet(uint32_t& txatif);
    int8_t transmitChannelIndexGet(CAN_FIFO_CHANNEL channel, uint8_t& idx);
    int8_t transmitChannelEventEnable(CAN_FIFO_CHANNEL channel, CAN_TX_FIFO_EVENT flags);
    int8_t transmitChannelEventDisable(CAN_FIFO_CHANNEL channel, CAN_TX_FIFO_EVENT flags);
    int8_t transmitChannelEventAttemptClear(CAN_FIFO_CHANNEL channel);

    // TX Queue event wrappers
    inline int8_t transmitQueueEventGet(CAN_TX_FIFO_EVENT& flags) {
        return transmitChannelEventGet(CAN_TXQUEUE_CH0, flags);
    }
    inline int8_t transmitQueueIndexGet(uint8_t& idx) {
        return transmitChannelIndexGet(CAN_TXQUEUE_CH0, idx);
    }
    inline int8_t transmitQueueEventEnable(CAN_TX_FIFO_EVENT flags) {
        return transmitChannelEventEnable(CAN_TXQUEUE_CH0, flags);
    }
    inline int8_t transmitQueueEventDisable(CAN_TX_FIFO_EVENT flags) {
        return transmitChannelEventDisable(CAN_TXQUEUE_CH0, flags);
    }
    inline int8_t transmitQueueEventAttemptClear() {
        return transmitChannelEventAttemptClear(CAN_TXQUEUE_CH0);
    }

    // -----------------------------------------------------------------------
    // RX FIFO Events
    // -----------------------------------------------------------------------

    int8_t receiveChannelEventGet(CAN_FIFO_CHANNEL channel, CAN_RX_FIFO_EVENT& flags);
    int8_t receiveEventGet(uint32_t& rxif);
    int8_t receiveEventOverflowGet(uint32_t& rxovif);
    int8_t receiveChannelIndexGet(CAN_FIFO_CHANNEL channel, uint8_t& idx);
    int8_t receiveChannelEventEnable(CAN_FIFO_CHANNEL channel, CAN_RX_FIFO_EVENT flags);
    int8_t receiveChannelEventDisable(CAN_FIFO_CHANNEL channel, CAN_RX_FIFO_EVENT flags);
    int8_t receiveChannelEventOverflowClear(CAN_FIFO_CHANNEL channel);

    // -----------------------------------------------------------------------
    // TEF Events
    // -----------------------------------------------------------------------

    int8_t tefEventGet(CAN_TEF_FIFO_EVENT& flags);
    int8_t tefEventEnable(CAN_TEF_FIFO_EVENT flags);
    int8_t tefEventDisable(CAN_TEF_FIFO_EVENT flags);
    int8_t tefEventOverflowClear();

    // -----------------------------------------------------------------------
    // Error Handling
    // -----------------------------------------------------------------------

    int8_t errorCountTransmitGet(uint8_t& tec);
    int8_t errorCountReceiveGet(uint8_t& rec);
    int8_t errorStateGet(CAN_ERROR_STATE& flags);
    int8_t errorCountStateGet(uint8_t& tec, uint8_t& rec, CAN_ERROR_STATE& flags);
    int8_t busDiagnosticsGet(CAN_BUS_DIAGNOSTIC& bd);
    int8_t busDiagnosticsClear();

    // -----------------------------------------------------------------------
    // ECC
    // -----------------------------------------------------------------------

    int8_t eccEnable();
    int8_t eccDisable();
    int8_t eccEventGet(CAN_ECC_EVENT& flags);
    int8_t eccParitySet(uint8_t parity);
    int8_t eccParityGet(uint8_t& parity);
    int8_t eccErrorAddressGet(uint16_t& address);
    int8_t eccEventEnable(CAN_ECC_EVENT flags);
    int8_t eccEventDisable(CAN_ECC_EVENT flags);
    int8_t eccEventClear(CAN_ECC_EVENT flags);

    // -----------------------------------------------------------------------
    // CRC
    // -----------------------------------------------------------------------

    int8_t crcEventEnable(CAN_CRC_EVENT flags);
    int8_t crcEventDisable(CAN_CRC_EVENT flags);
    int8_t crcEventClear(CAN_CRC_EVENT flags);
    int8_t crcEventGet(CAN_CRC_EVENT& flags);
    int8_t crcValueGet(uint16_t& crc);

    // -----------------------------------------------------------------------
    // Time Stamp
    // -----------------------------------------------------------------------

    int8_t timeStampEnable();
    int8_t timeStampDisable();
    int8_t timeStampGet(uint32_t& ts);
    int8_t timeStampSet(uint32_t ts);
    int8_t timeStampModeConfigure(CAN_TS_MODE mode);
    int8_t timeStampPrescalerSet(uint16_t ps);

    // -----------------------------------------------------------------------
    // Oscillator and Bit Time
    // -----------------------------------------------------------------------

    int8_t oscillatorEnable();
    int8_t oscillatorControlSet(CAN_OSC_CTRL ctrl);
    int8_t oscillatorStatusGet(CAN_OSC_STATUS& status);
    int8_t bitTimeConfigure(CAN_BITTIME_SETUP bitTime, CAN_SSP_MODE sspMode,
                            CAN_SYSCLK_SPEED clk);

    // -----------------------------------------------------------------------
    // GPIO
    // -----------------------------------------------------------------------

    int8_t gpioModeConfigure(GPIO_PIN_MODE gpio0, GPIO_PIN_MODE gpio1);
    int8_t gpioDirectionConfigure(GPIO_PIN_DIRECTION gpio0, GPIO_PIN_DIRECTION gpio1);
    int8_t gpioStandbyControlEnable();
    int8_t gpioStandbyControlDisable();
    int8_t gpioInterruptPinsOpenDrainConfigure(GPIO_OPEN_DRAIN_MODE mode);
    int8_t gpioTransmitPinOpenDrainConfigure(GPIO_OPEN_DRAIN_MODE mode);
    int8_t gpioPinSet(GPIO_PIN_POS pos, GPIO_PIN_STATE latch);
    int8_t gpioPinRead(GPIO_PIN_POS pos, GPIO_PIN_STATE& state);
    int8_t gpioClockOutputConfigure(GPIO_CLKO_MODE mode);

    // -----------------------------------------------------------------------
    // RAM
    // -----------------------------------------------------------------------

    int8_t ramInit(uint8_t d);

    // -----------------------------------------------------------------------
    // Utility (static — no device state)
    // -----------------------------------------------------------------------

    static uint32_t dlcToDataBytes(CAN_DLC dlc);
    static CAN_DLC  dataBytesToDlc(uint8_t n);
    static uint16_t calculateCRC16(const uint8_t* data, uint16_t size);
    int8_t fifoIndexGet(CAN_FIFO_CHANNEL channel, uint8_t& mi);

private:
    SpiDevice& _spi;
    uint8_t    _txBuf[SPI_DEFAULT_BUFFER_LENGTH];
    uint8_t    _rxBuf[SPI_DEFAULT_BUFFER_LENGTH];

    // Bit-time helpers (defined in CanFdSpi_bittime.cpp)
    int8_t bitTimeConfigureNominal40MHz(CAN_BITTIME_SETUP bitTime);
    int8_t bitTimeConfigureData40MHz(CAN_BITTIME_SETUP bitTime, CAN_SSP_MODE sspMode);
    int8_t bitTimeConfigureNominal20MHz(CAN_BITTIME_SETUP bitTime);
    int8_t bitTimeConfigureData20MHz(CAN_BITTIME_SETUP bitTime, CAN_SSP_MODE sspMode);
    int8_t bitTimeConfigureNominal10MHz(CAN_BITTIME_SETUP bitTime);
    int8_t bitTimeConfigureData10MHz(CAN_BITTIME_SETUP bitTime, CAN_SSP_MODE sspMode);
};

} // namespace canfdspi

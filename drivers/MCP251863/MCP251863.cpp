#include "MCP251863.h"

#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/platform.h"
#include "hardware/clocks.h"
#include "../canfdspi/drv_canfdspi_api.h"
#include "../spi/drv_spi.h"

// TX Queue is always CH0 on the MCP2518FD
#define APP_TX_FIFO     CAN_TXQUEUE_CH0
// Use FIFO CH1 for receive
#define APP_RX_FIFO     CAN_FIFO_CH1

void MCP251863::setup(spi_inst_t *spi_port, uint pin_miso, uint pin_sck, uint pin_mosi, uint8_t clk_pin)
{
    uint32_t sys_hz = clock_get_hz(clk_sys);
    float    div    = (float)sys_hz / 4000000.0f;
    clock_gpio_init(clk_pin, CLOCKS_CLK_GPOUT0_CTRL_AUXSRC_VALUE_CLK_SYS, div);
    sleep_ms(10);  // allow clock to stabilise

    DRV_SPI_Initialize(spi_port, pin_miso, pin_sck, pin_mosi);
}

MCP251863::MCP251863(uint8_t index, uint8_t cs_pin, uint8_t standby_pin, uint8_t power_pin)
    : _index(index)
    , _cs_pin(cs_pin)
    , _standby_pin(standby_pin)
    , _power_pin(power_pin)
    , _next_filter(0)
{
}

bool MCP251863::initialize()
{
    DRV_SPI_RegisterCS(_index, _cs_pin);

    gpio_init(_standby_pin);
    gpio_set_dir(_standby_pin, true);
    gpio_put(_standby_pin, false);

    gpio_init(_power_pin);
    gpio_set_dir(_power_pin, true);
    gpio_put(_power_pin, true);

    if (DRV_CANFDSPI_OperationModeGet(_index) == CAN_CONFIGURATION_MODE) {
        printf("CAN%d: SPI connected\n", _index);
    } else {
        printf("CAN%d: SPI failed - halting\n", _index);
        while (true) { tight_loop_contents(); }
    }

    CAN_OSC_CTRL    oscCtrl;
    CAN_OSC_STATUS  oscStatus;
    CAN_CONFIG      config;
    CAN_TX_QUEUE_CONFIG txqConfig;
    CAN_RX_FIFO_CONFIG  rxConfig;
    CAN_FILTEROBJ_ID    fObj;
    CAN_MASKOBJ_ID      mObj;

    // Oscillator: 4 MHz external clock + internal 10x PLL = 40 MHz
    DRV_CANFDSPI_OscillatorControlObjectReset(&oscCtrl);
    oscCtrl.PllEnable    = 1;
    oscCtrl.OscDisable   = 0;
    oscCtrl.ClkOutDivide = (uint32_t)OSC_CLKO_DIV10;
    DRV_CANFDSPI_OscillatorControlSet(_index, oscCtrl);

    uint8_t tries = 0;
    do {
        sleep_ms(2);
        DRV_CANFDSPI_OscillatorStatusGet(_index, &oscStatus);
    } while ((!oscStatus.OscReady || !oscStatus.PllReady) && ++tries < 50);

    if (!oscStatus.OscReady || !oscStatus.PllReady) {
        printf("CAN%d: OSC/PLL not ready (Osc=%d Pll=%d)\n",
               _index, oscStatus.OscReady, oscStatus.PllReady);
        return false;
    }

    DRV_CANFDSPI_ConfigureObjectReset(&config);
    config.IsoCrcEnable = 1;
    config.StoreInTEF   = 0;
    config.TXQEnable    = 1;
    DRV_CANFDSPI_Configure(_index, &config);

    DRV_CANFDSPI_BitTimeConfigure(_index, CAN_500K_2M, CAN_SSP_MODE_AUTO, CAN_SYSCLK_40M);

    DRV_CANFDSPI_TransmitQueueConfigureObjectReset(&txqConfig);
    txqConfig.FifoSize    = 2;
    txqConfig.PayLoadSize = CAN_PLSIZE_8;
    txqConfig.TxPriority  = 1;
    DRV_CANFDSPI_TransmitQueueConfigure(_index, &txqConfig);

    DRV_CANFDSPI_ReceiveChannelConfigureObjectReset(&rxConfig);
    rxConfig.FifoSize    = 8;
    rxConfig.PayLoadSize = CAN_PLSIZE_8;
    DRV_CANFDSPI_ReceiveChannelConfigure(_index, APP_RX_FIFO, &rxConfig);

    // Default: accept all frames (SID=0, mask=0, MIDE=0).
    // The first addFilter() call will overwrite slot 0 with a specific filter.
    fObj.SID   = 0;
    fObj.EID   = 0;
    fObj.SID11 = 0;
    fObj.EXIDE = 0;
    DRV_CANFDSPI_FilterObjectConfigure(_index, CAN_FILTER0, &fObj);

    mObj.MSID   = 0;
    mObj.MEID   = 0;
    mObj.MSID11 = 0;
    mObj.MIDE   = 0;
    DRV_CANFDSPI_FilterMaskConfigure(_index, CAN_FILTER0, &mObj);

    DRV_CANFDSPI_FilterToFifoLink(_index, CAN_FILTER0, APP_RX_FIFO, true);

    for (int f = CAN_FILTER1; f <= CAN_FILTER31; f++) {
        DRV_CANFDSPI_FilterDisable(_index, (CAN_FILTER)f);
    }

    _next_filter = 0;

    DRV_CANFDSPI_EccEnable(_index);
    DRV_CANFDSPI_RamInit(_index, 0xFF);

    DRV_CANFDSPI_OperationModeSelect(_index, CAN_CLASSIC_MODE);

    tries = 0;
    CAN_OPERATION_MODE mode;
    do {
        sleep_ms(2);
        mode = DRV_CANFDSPI_OperationModeGet(_index);
    } while (mode != CAN_CLASSIC_MODE && ++tries < 50);

    if (mode != CAN_CLASSIC_MODE) {
        printf("CAN%d: failed to enter Classic mode (mode=%d)\n", _index, (int)mode);
        return false;
    }

    printf("CAN%d: ready, 500 kbps classic CAN\n", _index);
    return true;
}

bool MCP251863::addFilter(uint32_t id, uint32_t mask)
{
    if (_next_filter >= CAN_FILTER_TOTAL) {
        printf("CAN%d: no filter slots remaining\n", _index);
        return false;
    }

    CAN_FILTER slot = (CAN_FILTER)_next_filter;

    // Disable the slot before modifying its registers.
    DRV_CANFDSPI_FilterDisable(_index, slot);

    CAN_FILTEROBJ_ID fObj = {};
    fObj.SID   = id & 0x7FFu;
    fObj.EID   = 0;
    fObj.SID11 = 0;
    fObj.EXIDE = 0;
    DRV_CANFDSPI_FilterObjectConfigure(_index, slot, &fObj);

    CAN_MASKOBJ_ID mObj = {};
    mObj.MSID   = mask & 0x7FFu;
    mObj.MEID   = 0;
    mObj.MSID11 = 0;
    mObj.MIDE   = 1;  // match standard frames only
    DRV_CANFDSPI_FilterMaskConfigure(_index, slot, &mObj);

    DRV_CANFDSPI_FilterToFifoLink(_index, slot, APP_RX_FIFO, true);

    _next_filter++;
    return true;
}

void MCP251863::sendMessage(uint32_t id, const uint8_t *data, uint8_t len)
{
    CAN_TX_FIFO_STATUS txStatus;
    DRV_CANFDSPI_TransmitQueueStatusGet(_index, &txStatus);

    if (!(txStatus & CAN_TX_FIFO_NOT_FULL)) {
        printf("CAN%d: TX queue full - skipping\n", _index);
        return;
    }

    CAN_TX_MSGOBJ txObj;
    txObj.word[0] = 0;
    txObj.word[1] = 0;
    txObj.word[2] = 0;

    txObj.bF.id.SID    = id & 0x7FFu;
    txObj.bF.id.EID    = 0;
    txObj.bF.ctrl.DLC  = DRV_CANFDSPI_DataBytesToDlc(len);
    txObj.bF.ctrl.IDE  = 0;
    txObj.bF.ctrl.BRS  = 0;
    txObj.bF.ctrl.FDF  = 0;

    DRV_CANFDSPI_TransmitQueueLoad(_index, &txObj, (uint8_t *)data, len, true);
}

void MCP251863::receiveMessages()
{
    CAN_RX_FIFO_STATUS rxStatus;
    CAN_RX_MSGOBJ      rxObj;
    uint8_t            rxData[8];

    DRV_CANFDSPI_ReceiveChannelStatusGet(_index, APP_RX_FIFO, &rxStatus);

    while (rxStatus & CAN_RX_FIFO_NOT_EMPTY) {
        DRV_CANFDSPI_ReceiveMessageGet(_index, APP_RX_FIFO, &rxObj, rxData, 8);

        // DlcToDataBytes can return up to 64 for CAN FD DLCs; we only
        // read 8 bytes in classic mode so clamp to avoid a buffer overread.
        uint32_t nBytes = DRV_CANFDSPI_DlcToDataBytes((CAN_DLC)rxObj.bF.ctrl.DLC);
        if (nBytes > 8) nBytes = 8;

        if (rxObj.bF.ctrl.IDE) {
            // 29-bit extended ID: SID = 11 MSBs, EID = 18 LSBs
            uint32_t fullId = ((uint32_t)rxObj.bF.id.SID << 18) |
                               (uint32_t)rxObj.bF.id.EID;
            printf("CAN%d RX: ID=0x%08lX (ext) DLC=%lu Data:", _index, fullId, nBytes);
        } else {
            printf("CAN%d RX: ID=0x%03X (std) DLC=%lu Data:", _index, rxObj.bF.id.SID, nBytes);
        }

        for (uint32_t i = 0; i < nBytes; i++) {
            printf(" %02X", rxData[i]);
        }
        printf("\n");

        DRV_CANFDSPI_ReceiveChannelUpdate(_index, APP_RX_FIFO);
        DRV_CANFDSPI_ReceiveChannelStatusGet(_index, APP_RX_FIFO, &rxStatus);
    }
}

bool MCP251863::hasNewMessage()
{
    CAN_RX_FIFO_STATUS rxStatus;
    DRV_CANFDSPI_ReceiveChannelStatusGet(_index, APP_RX_FIFO, &rxStatus);
    return (rxStatus & CAN_RX_FIFO_NOT_EMPTY) != 0;
}

bool MCP251863::getLatestMessage(uint32_t id, uint8_t *dataOut, uint8_t *lenOut)
{
    CAN_RX_FIFO_STATUS rxStatus;
    CAN_RX_MSGOBJ      rxObj;
    uint8_t            rxData[8];
    bool               found = false;
    uint8_t            latestLen = 0;
    uint8_t            latestData[8];

    DRV_CANFDSPI_ReceiveChannelStatusGet(_index, APP_RX_FIFO, &rxStatus);

    while (rxStatus & CAN_RX_FIFO_NOT_EMPTY) {
        DRV_CANFDSPI_ReceiveMessageGet(_index, APP_RX_FIFO, &rxObj, rxData, 8);

        uint32_t nBytes = DRV_CANFDSPI_DlcToDataBytes((CAN_DLC)rxObj.bF.ctrl.DLC);
        if (nBytes > 8) nBytes = 8;

        uint32_t msgId;
        if (rxObj.bF.ctrl.IDE) {
            msgId = ((uint32_t)rxObj.bF.id.SID << 18) | (uint32_t)rxObj.bF.id.EID;
        } else {
            msgId = rxObj.bF.id.SID;
        }

        if (msgId == id) {
            for (uint8_t i = 0; i < nBytes; i++) latestData[i] = rxData[i];
            latestLen = (uint8_t)nBytes;
            found = true;
        }

        DRV_CANFDSPI_ReceiveChannelUpdate(_index, APP_RX_FIFO);
        DRV_CANFDSPI_ReceiveChannelStatusGet(_index, APP_RX_FIFO, &rxStatus);
    }

    if (found) {
        for (uint8_t i = 0; i < latestLen; i++) dataOut[i] = latestData[i];
        *lenOut = latestLen;
    }

    return found;
}

#include "MCP251863.h"

#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/platform.h"

using namespace canfdspi;

#define APP_TX_FIFO     CAN_TXQUEUE_CH0
#define APP_RX_FIFO     CAN_FIFO_CH1

MCP251863::MCP251863(spi_inst_t* port, uint cs_pin, uint standby_pin, uint power_pin)
    : _spiDevice(port, cs_pin)
    , _can(_spiDevice)
    , _standby_pin(standby_pin)
    , _power_pin(power_pin)
{
}

bool MCP251863::begin()
{
    gpio_init(_standby_pin);
    gpio_set_dir(_standby_pin, true);
    gpio_put(_standby_pin, false);

    gpio_init(_power_pin);
    gpio_set_dir(_power_pin, true);
    gpio_put(_power_pin, true);

    if (_can.operationModeGet() == CAN_CONFIGURATION_MODE) {
        printf("CAN: SPI connected\n");
    } else {
        printf("CAN: SPI failed - halting\n");
        while (true) { tight_loop_contents(); }
    }

    if (!initialize()) {
        printf("CAN: init failed - halting\n");
        while (true) { tight_loop_contents(); }
    }

    printf("CAN: ready, 500 kbps classic CAN\n");
    return true;
}

bool MCP251863::initialize()
{
    CAN_OSC_CTRL   oscCtrl;
    CAN_OSC_STATUS oscStatus;
    CAN_CONFIG     config;
    CAN_TX_QUEUE_CONFIG txqConfig;
    CAN_RX_FIFO_CONFIG  rxConfig;
    CAN_FILTEROBJ_ID    fObj = {};
    CAN_MASKOBJ_ID      mObj = {};

    // Oscillator: 4 MHz external + 10x PLL = 40 MHz
    oscCtrl.PllEnable    = 1;
    oscCtrl.OscDisable   = 0;
    oscCtrl.ClkOutDivide = (uint32_t)OSC_CLKO_DIV10;
    _can.oscillatorControlSet(oscCtrl);

    uint8_t tries = 0;
    do {
        sleep_ms(2);
        _can.oscillatorStatusGet(oscStatus);
    } while ((!oscStatus.OscReady || !oscStatus.PllReady) && ++tries < 50);

    if (!oscStatus.OscReady || !oscStatus.PllReady) {
        printf("CAN: OSC/PLL not ready (Osc=%d Pll=%d)\n",
               oscStatus.OscReady, oscStatus.PllReady);
        return false;
    }

    config.IsoCrcEnable = 1;
    config.StoreInTEF   = 0;
    config.TXQEnable    = 1;
    _can.configure(config);

    _can.bitTimeConfigure(CAN_500K_2M, CAN_SSP_MODE_AUTO, CAN_SYSCLK_40M);

    txqConfig.FifoSize    = 2;
    txqConfig.PayLoadSize = CAN_PLSIZE_8;
    txqConfig.TxPriority  = 1;
    _can.transmitQueueConfigure(txqConfig);

    rxConfig.FifoSize    = 8;
    rxConfig.PayLoadSize = CAN_PLSIZE_8;
    _can.receiveChannelConfigure(APP_RX_FIFO, rxConfig);

    fObj.SID   = 0;
    fObj.EID   = 0;
    fObj.SID11 = 0;
    fObj.EXIDE = 0;
    _can.filterObjectConfigure(CAN_FILTER0, fObj);

    mObj.MSID   = 0;
    mObj.MEID   = 0;
    mObj.MSID11 = 0;
    mObj.MIDE   = 0;
    _can.filterMaskConfigure(CAN_FILTER0, mObj);

    _can.filterToFifoLink(CAN_FILTER0, APP_RX_FIFO, true);

    for (int f = CAN_FILTER1; f <= CAN_FILTER31; f++) {
        _can.filterDisable((CAN_FILTER)f);
    }

    _can.eccEnable();
    _can.ramInit(0xFF);

    _can.operationModeSelect(CAN_CLASSIC_MODE);

    tries = 0;
    CAN_OPERATION_MODE mode;
    do {
        sleep_ms(2);
        mode = _can.operationModeGet();
    } while (mode != CAN_CLASSIC_MODE && ++tries < 50);

    if (mode != CAN_CLASSIC_MODE) {
        printf("CAN: failed to enter Classic mode (mode=%d)\n", (int)mode);
        return false;
    }

    return true;
}

void MCP251863::sendMessage(uint32_t id, const uint8_t* data, uint8_t len)
{
    CAN_TX_FIFO_STATUS txStatus;
    _can.transmitQueueStatusGet(txStatus);

    if (!(txStatus & CAN_TX_FIFO_NOT_FULL)) {
        printf("CAN: TX queue full - skipping\n");
        return;
    }

    CAN_TX_MSGOBJ txObj;
    txObj.word[0] = 0;
    txObj.word[1] = 0;
    txObj.word[2] = 0;

    txObj.bF.id.SID    = id & 0x7FFu;
    txObj.bF.id.EID    = 0;
    txObj.bF.ctrl.DLC  = CanFdSpi::dataBytesToDlc(len);
    txObj.bF.ctrl.IDE  = 0;
    txObj.bF.ctrl.BRS  = 0;
    txObj.bF.ctrl.FDF  = 0;

    _can.transmitQueueLoad(txObj, data, len, true);
}

void MCP251863::receiveMessages()
{
    CAN_RX_FIFO_STATUS rxStatus;
    CAN_RX_MSGOBJ      rxObj;
    uint8_t            rxData[8];

    _can.receiveChannelStatusGet(APP_RX_FIFO, rxStatus);

    while (rxStatus & CAN_RX_FIFO_NOT_EMPTY) {
        _can.receiveMessageGet(APP_RX_FIFO, rxObj, rxData, 8);

        uint32_t nBytes = CanFdSpi::dlcToDataBytes((CAN_DLC)rxObj.bF.ctrl.DLC);
        if (nBytes > 8) nBytes = 8;

        if (rxObj.bF.ctrl.IDE) {
            uint32_t fullId = ((uint32_t)rxObj.bF.id.SID << 18) | (uint32_t)rxObj.bF.id.EID;
            printf("CAN RX: ID=0x%08lX (ext) DLC=%lu Data:", fullId, nBytes);
        } else {
            printf("CAN RX: ID=0x%03X (std) DLC=%lu Data:", rxObj.bF.id.SID, nBytes);
        }

        for (uint32_t i = 0; i < nBytes; i++) {
            printf(" %02X", rxData[i]);
        }
        printf("\n");

        _can.receiveChannelUpdate(APP_RX_FIFO);
        _can.receiveChannelStatusGet(APP_RX_FIFO, rxStatus);
    }
}

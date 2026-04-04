#include "CanFdSpi.hpp"
#include "CanFdSpi_registers.hpp"

namespace canfdspi {

int8_t CanFdSpi::configure(CAN_CONFIG& config)
{
    REG_CiCON ciCon;
    ciCon.word = canControlResetValues[cREGADDR_CiCON / 4];

    ciCon.bF.DNetFilterCount              = config.DNetFilterCount;
    ciCon.bF.IsoCrcEnable                 = config.IsoCrcEnable;
    ciCon.bF.ProtocolExceptionEventDisable = config.ProtocolExpectionEventDisable;
    ciCon.bF.WakeUpFilterEnable           = config.WakeUpFilterEnable;
    ciCon.bF.WakeUpFilterTime             = config.WakeUpFilterTime;
    ciCon.bF.BitRateSwitchDisable         = config.BitRateSwitchDisable;
    ciCon.bF.RestrictReTxAttempts         = config.RestrictReTxAttempts;
    ciCon.bF.EsiInGatewayMode             = config.EsiInGatewayMode;
    ciCon.bF.SystemErrorToListenOnly      = config.SystemErrorToListenOnly;
    ciCon.bF.StoreInTEF                   = config.StoreInTEF;
    ciCon.bF.TXQEnable                    = config.TXQEnable;
    ciCon.bF.TxBandWidthSharing           = config.TxBandWidthSharing;

    return writeWord(cREGADDR_CiCON, ciCon.word);
}

int8_t CanFdSpi::operationModeSelect(CAN_OPERATION_MODE opMode)
{
    uint8_t d = 0;

    int8_t err = readByte(cREGADDR_CiCON + 3, d);
    if (err) return -1;

    d &= ~0x07;
    d |= (uint8_t)opMode;

    err = writeByte(cREGADDR_CiCON + 3, d);
    if (err) return -2;

    return 0;
}

CAN_OPERATION_MODE CanFdSpi::operationModeGet()
{
    uint8_t d = 0;

    int8_t err = readByte(cREGADDR_CiCON + 2, d);
    if (err) return CAN_INVALID_MODE;

    d = (d >> 5) & 0x7;

    switch (d) {
        case CAN_NORMAL_MODE:           return CAN_NORMAL_MODE;
        case CAN_SLEEP_MODE:            return CAN_SLEEP_MODE;
        case CAN_INTERNAL_LOOPBACK_MODE: return CAN_INTERNAL_LOOPBACK_MODE;
        case CAN_EXTERNAL_LOOPBACK_MODE: return CAN_EXTERNAL_LOOPBACK_MODE;
        case CAN_LISTEN_ONLY_MODE:      return CAN_LISTEN_ONLY_MODE;
        case CAN_CONFIGURATION_MODE:    return CAN_CONFIGURATION_MODE;
        case CAN_CLASSIC_MODE:          return CAN_CLASSIC_MODE;
        case CAN_RESTRICTED_MODE:       return CAN_RESTRICTED_MODE;
        default:                        return CAN_INVALID_MODE;
    }
}

int8_t CanFdSpi::lowPowerModeEnable()
{
#ifdef MCP2517FD
    return -100;
#else
    uint8_t d = 0;
    int8_t err = readByte(cREGADDR_OSC, d);
    if (err) return -1;
    d |= 0x08;
    err = writeByte(cREGADDR_OSC, d);
    if (err) return -2;
    return 0;
#endif
}

int8_t CanFdSpi::lowPowerModeDisable()
{
#ifdef MCP2517FD
    return -100;
#else
    uint8_t d = 0;
    int8_t err = readByte(cREGADDR_OSC, d);
    if (err) return -1;
    d &= ~0x08;
    err = writeByte(cREGADDR_OSC, d);
    if (err) return -2;
    return 0;
#endif
}

} // namespace canfdspi

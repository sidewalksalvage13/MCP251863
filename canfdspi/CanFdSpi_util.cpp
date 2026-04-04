#include "CanFdSpi.hpp"
#include "CanFdSpi_registers.hpp"

namespace canfdspi {

// *****************************************************************************
// File-scope lookup tables

static const uint8_t BitReverseTable256[256] = {
    0x00, 0x80, 0x40, 0xC0, 0x20, 0xA0, 0x60, 0xE0, 0x10, 0x90, 0x50, 0xD0, 0x30, 0xB0, 0x70, 0xF0,
    0x08, 0x88, 0x48, 0xC8, 0x28, 0xA8, 0x68, 0xE8, 0x18, 0x98, 0x58, 0xD8, 0x38, 0xB8, 0x78, 0xF8,
    0x04, 0x84, 0x44, 0xC4, 0x24, 0xA4, 0x64, 0xE4, 0x14, 0x94, 0x54, 0xD4, 0x34, 0xB4, 0x74, 0xF4,
    0x0C, 0x8C, 0x4C, 0xCC, 0x2C, 0xAC, 0x6C, 0xEC, 0x1C, 0x9C, 0x5C, 0xDC, 0x3C, 0xBC, 0x7C, 0xFC,
    0x02, 0x82, 0x42, 0xC2, 0x22, 0xA2, 0x62, 0xE2, 0x12, 0x92, 0x52, 0xD2, 0x32, 0xB2, 0x72, 0xF2,
    0x0A, 0x8A, 0x4A, 0xCA, 0x2A, 0xAA, 0x6A, 0xEA, 0x1A, 0x9A, 0x5A, 0xDA, 0x3A, 0xBA, 0x7A, 0xFA,
    0x06, 0x86, 0x46, 0xC6, 0x26, 0xA6, 0x66, 0xE6, 0x16, 0x96, 0x56, 0xD6, 0x36, 0xB6, 0x76, 0xF6,
    0x0E, 0x8E, 0x4E, 0xCE, 0x2E, 0xAE, 0x6E, 0xEE, 0x1E, 0x9E, 0x5E, 0xDE, 0x3E, 0xBE, 0x7E, 0xFE,
    0x01, 0x81, 0x41, 0xC1, 0x21, 0xA1, 0x61, 0xE1, 0x11, 0x91, 0x51, 0xD1, 0x31, 0xB1, 0x71, 0xF1,
    0x09, 0x89, 0x49, 0xC9, 0x29, 0xA9, 0x69, 0xE9, 0x19, 0x99, 0x59, 0xD9, 0x39, 0xB9, 0x79, 0xF9,
    0x05, 0x85, 0x45, 0xC5, 0x25, 0xA5, 0x65, 0xE5, 0x15, 0x95, 0x55, 0xD5, 0x35, 0xB5, 0x75, 0xF5,
    0x0D, 0x8D, 0x4D, 0xCD, 0x2D, 0xAD, 0x6D, 0xED, 0x1D, 0x9D, 0x5D, 0xDD, 0x3D, 0xBD, 0x7D, 0xFD,
    0x03, 0x83, 0x43, 0xC3, 0x23, 0xA3, 0x63, 0xE3, 0x13, 0x93, 0x53, 0xD3, 0x33, 0xB3, 0x73, 0xF3,
    0x0B, 0x8B, 0x4B, 0xCB, 0x2B, 0xAB, 0x6B, 0xEB, 0x1B, 0x9B, 0x5B, 0xDB, 0x3B, 0xBB, 0x7B, 0xFB,
    0x07, 0x87, 0x47, 0xC7, 0x27, 0xA7, 0x67, 0xE7, 0x17, 0x97, 0x57, 0xD7, 0x37, 0xB7, 0x77, 0xF7,
    0x0F, 0x8F, 0x4F, 0xCF, 0x2F, 0xAF, 0x6F, 0xEF, 0x1F, 0x9F, 0x5F, 0xDF, 0x3F, 0xBF, 0x7F, 0xFF
};

//! Look-up table for CRC calculation
static const uint16_t crc16_table[256] = {
    0x0000, 0x8005, 0x800F, 0x000A, 0x801B, 0x001E, 0x0014, 0x8011,
    0x8033, 0x0036, 0x003C, 0x8039, 0x0028, 0x802D, 0x8027, 0x0022,
    0x8063, 0x0066, 0x006C, 0x8069, 0x0078, 0x807D, 0x8077, 0x0072,
    0x0050, 0x8055, 0x805F, 0x005A, 0x804B, 0x004E, 0x0044, 0x8041,
    0x80C3, 0x00C6, 0x00CC, 0x80C9, 0x00D8, 0x80DD, 0x80D7, 0x00D2,
    0x00F0, 0x80F5, 0x80FF, 0x00FA, 0x80EB, 0x00EE, 0x00E4, 0x80E1,
    0x00A0, 0x80A5, 0x80AF, 0x00AA, 0x80BB, 0x00BE, 0x00B4, 0x80B1,
    0x8093, 0x0096, 0x009C, 0x8099, 0x0088, 0x808D, 0x8087, 0x0082,
    0x8183, 0x0186, 0x018C, 0x8189, 0x0198, 0x819D, 0x8197, 0x0192,
    0x01B0, 0x81B5, 0x81BF, 0x01BA, 0x81AB, 0x01AE, 0x01A4, 0x81A1,
    0x01E0, 0x81E5, 0x81EF, 0x01EA, 0x81FB, 0x01FE, 0x01F4, 0x81F1,
    0x81D3, 0x01D6, 0x01DC, 0x81D9, 0x01C8, 0x81CD, 0x81C7, 0x01C2,
    0x0140, 0x8145, 0x814F, 0x014A, 0x815B, 0x015E, 0x0154, 0x8151,
    0x8173, 0x0176, 0x017C, 0x8179, 0x0168, 0x816D, 0x8167, 0x0162,
    0x8123, 0x0126, 0x012C, 0x8129, 0x0138, 0x813D, 0x8137, 0x0132,
    0x0110, 0x8115, 0x811F, 0x011A, 0x810B, 0x010E, 0x0104, 0x8101,
    0x8303, 0x0306, 0x030C, 0x8309, 0x0318, 0x831D, 0x8317, 0x0312,
    0x0330, 0x8335, 0x833F, 0x033A, 0x832B, 0x032E, 0x0324, 0x8321,
    0x0360, 0x8365, 0x836F, 0x036A, 0x837B, 0x037E, 0x0374, 0x8371,
    0x8353, 0x0356, 0x035C, 0x8359, 0x0348, 0x834D, 0x8347, 0x0342,
    0x03C0, 0x83C5, 0x83CF, 0x03CA, 0x83DB, 0x03DE, 0x03D4, 0x83D1,
    0x83F3, 0x03F6, 0x03FC, 0x83F9, 0x03E8, 0x83ED, 0x83E7, 0x03E2,
    0x83A3, 0x03A6, 0x03AC, 0x83A9, 0x03B8, 0x83BD, 0x83B7, 0x03B2,
    0x0390, 0x8395, 0x839F, 0x039A, 0x838B, 0x038E, 0x0384, 0x8381,
    0x0280, 0x8285, 0x828F, 0x028A, 0x829B, 0x029E, 0x0294, 0x8291,
    0x82B3, 0x02B6, 0x02BC, 0x82B9, 0x02A8, 0x82AD, 0x82A7, 0x02A2,
    0x82E3, 0x02E6, 0x02EC, 0x82E9, 0x02F8, 0x82FD, 0x82F7, 0x02F2,
    0x02D0, 0x82D5, 0x82DF, 0x02DA, 0x82CB, 0x02CE, 0x02C4, 0x82C1,
    0x8243, 0x0246, 0x024C, 0x8249, 0x0258, 0x825D, 0x8257, 0x0252,
    0x0270, 0x8275, 0x827F, 0x027A, 0x826B, 0x026E, 0x0264, 0x8261,
    0x0220, 0x8225, 0x822F, 0x022A, 0x823B, 0x023E, 0x0234, 0x8231,
    0x8213, 0x0216, 0x021C, 0x8219, 0x0208, 0x820D, 0x8207, 0x0202
};


// *****************************************************************************
// Section: Module Events

int8_t CanFdSpi::moduleEventGet(CAN_MODULE_EVENT& flags)
{
    int8_t spiTransferError = 0;

    // Read Interrupt flags
    REG_CiINTFLAG intFlags;
    intFlags.word = 0;

    spiTransferError = readHalfWord(cREGADDR_CiINTFLAG, intFlags.word);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    flags = (CAN_MODULE_EVENT) (intFlags.word & CAN_ALL_EVENTS);

    return spiTransferError;
}

int8_t CanFdSpi::moduleEventEnable(CAN_MODULE_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt Enables
    a = cREGADDR_CiINTENABLE;
    REG_CiINTENABLE intEnables;
    intEnables.word = 0;

    spiTransferError = readHalfWord(a, intEnables.word);
    if (spiTransferError) {
        return -1;
    }

    intEnables.word |= (flags & CAN_ALL_EVENTS);

    spiTransferError = writeHalfWord(a, intEnables.word);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::moduleEventDisable(CAN_MODULE_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt Enables
    a = cREGADDR_CiINTENABLE;
    REG_CiINTENABLE intEnables;
    intEnables.word = 0;

    spiTransferError = readHalfWord(a, intEnables.word);
    if (spiTransferError) {
        return -1;
    }

    intEnables.word &= ~(flags & CAN_ALL_EVENTS);

    spiTransferError = writeHalfWord(a, intEnables.word);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::moduleEventClear(CAN_MODULE_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt flags
    a = cREGADDR_CiINTFLAG;
    REG_CiINTFLAG intFlags;
    intFlags.word = 0;

    // Write 1 to all flags except the ones that we want to clear
    // Writing a 1 will not set the flag
    // Only writing a 0 will clear it
    // The flags are HS/C
    intFlags.word = CAN_ALL_EVENTS;
    intFlags.word &= ~flags;

    spiTransferError = writeHalfWord(a, intFlags.word);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::moduleEventRxCodeGet(CAN_RXCODE& rxCode)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;
    uint8_t rxCodeByte = 0;

    a = cREGADDR_CiVEC + 3;

    spiTransferError = readByte(a, rxCodeByte);
    if (spiTransferError) {
        return -1;
    }

    // Decode data
    // 0x40 = "no interrupt" (CAN_FIFO_CIVEC_NOINTERRUPT)
    if ((rxCodeByte < CAN_RXCODE_TOTAL_CHANNELS) || (rxCodeByte == CAN_RXCODE_NO_INT)) {
        rxCode = (CAN_RXCODE) rxCodeByte;
    } else {
        rxCode = CAN_RXCODE_RESERVED; // shouldn't get here
    }

    return spiTransferError;
}

int8_t CanFdSpi::moduleEventTxCodeGet(CAN_TXCODE& txCode)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;
    uint8_t txCodeByte = 0;

    a = cREGADDR_CiVEC + 2;

    spiTransferError = readByte(a, txCodeByte);
    if (spiTransferError) {
        return -1;
    }

    // Decode data
    // 0x40 = "no interrupt" (CAN_FIFO_CIVEC_NOINTERRUPT)
    if ((txCodeByte < CAN_TXCODE_TOTAL_CHANNELS) || (txCodeByte == CAN_TXCODE_NO_INT)) {
        txCode = (CAN_TXCODE) txCodeByte;
    } else {
        txCode = CAN_TXCODE_RESERVED; // shouldn't get here
    }

    return spiTransferError;
}

int8_t CanFdSpi::moduleEventFilterHitGet(CAN_FILTER& filterHit)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;
    uint8_t filterHitByte = 0;

    a = cREGADDR_CiVEC + 1;

    spiTransferError = readByte(a, filterHitByte);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    filterHit = (CAN_FILTER) filterHitByte;

    return spiTransferError;
}

int8_t CanFdSpi::moduleEventIcodeGet(CAN_ICODE& icode)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;
    uint8_t icodeByte = 0;

    a = cREGADDR_CiVEC;

    spiTransferError = readByte(a, icodeByte);
    if (spiTransferError) {
        return -1;
    }

    // Decode
    if ((icodeByte < CAN_ICODE_RESERVED) && ((icodeByte < CAN_ICODE_TOTAL_CHANNELS) || (icodeByte >= CAN_ICODE_NO_INT))) {
        icode = (CAN_ICODE) icodeByte;
    } else {
        icode = CAN_ICODE_RESERVED; // shouldn't get here
    }

    return spiTransferError;
}


// *****************************************************************************
// Section: Error

int8_t CanFdSpi::errorCountTransmitGet(uint8_t& tec)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Error count
    a = cREGADDR_CiTREC + 1;

    spiTransferError = readByte(a, tec);

    return spiTransferError;
}

int8_t CanFdSpi::errorCountReceiveGet(uint8_t& rec)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Error count
    a = cREGADDR_CiTREC;

    spiTransferError = readByte(a, rec);

    return spiTransferError;
}

int8_t CanFdSpi::errorStateGet(CAN_ERROR_STATE& flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Error state
    a = cREGADDR_CiTREC + 2;
    uint8_t f = 0;

    spiTransferError = readByte(a, f);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    flags = (CAN_ERROR_STATE) (f & CAN_ERROR_ALL);

    return spiTransferError;
}

int8_t CanFdSpi::errorCountStateGet(uint8_t& tec, uint8_t& rec, CAN_ERROR_STATE& flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Error
    a = cREGADDR_CiTREC;
    REG_CiTREC ciTrec;
    ciTrec.word = 0;

    spiTransferError = readWord(a, ciTrec.word);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    tec = ciTrec.byte[1];
    rec = ciTrec.byte[0];
    flags = (CAN_ERROR_STATE) (ciTrec.byte[2] & CAN_ERROR_ALL);

    return spiTransferError;
}

int8_t CanFdSpi::busDiagnosticsGet(CAN_BUS_DIAGNOSTIC& bd)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read diagnostic registers all in one shot
    a = cREGADDR_CiBDIAG0;
    uint32_t w[2];

    spiTransferError = readWordArray(a, w, 2);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    CAN_BUS_DIAGNOSTIC b;
    b.word[0] = w[0];
    b.word[1] = w[1];
    bd = b;

    return spiTransferError;
}

int8_t CanFdSpi::busDiagnosticsClear()
{
    int8_t spiTransferError = 0;
    uint8_t a = 0;

    // Clear diagnostic registers all in one shot
    a = cREGADDR_CiBDIAG0;
    uint32_t w[2];
    w[0] = 0;
    w[1] = 0;

    spiTransferError = writeWordArray(a, w, 2);

    return spiTransferError;
}


// *****************************************************************************
// Section: ECC

int8_t CanFdSpi::eccEnable()
{
    int8_t spiTransferError = 0;
    uint8_t d = 0;

    spiTransferError = readByte(cREGADDR_ECCCON, d);
    if (spiTransferError) {
        return -1;
    }

    d |= 0x01;

    spiTransferError = writeByte(cREGADDR_ECCCON, d);
    if (spiTransferError) {
        return -2;
    }

    return 0;
}

int8_t CanFdSpi::eccDisable()
{
    int8_t spiTransferError = 0;
    uint8_t d = 0;

    spiTransferError = readByte(cREGADDR_ECCCON, d);
    if (spiTransferError) {
        return -1;
    }

    d &= ~0x01;

    spiTransferError = writeByte(cREGADDR_ECCCON, d);
    if (spiTransferError) {
        return -2;
    }

    return 0;
}

int8_t CanFdSpi::eccEventGet(CAN_ECC_EVENT& flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Interrupt flags
    uint8_t eccStatus = 0;
    a = cREGADDR_ECCSTA;

    spiTransferError = readByte(a, eccStatus);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    flags = (CAN_ECC_EVENT) (eccStatus & CAN_ECC_ALL_EVENTS);

    return spiTransferError;
}

int8_t CanFdSpi::eccParitySet(uint8_t parity)
{
    int8_t spiTransferError = 0;

    spiTransferError = writeByte(cREGADDR_ECCCON + 1, parity);

    return spiTransferError;
}

int8_t CanFdSpi::eccParityGet(uint8_t& parity)
{
    int8_t spiTransferError = 0;

    spiTransferError = readByte(cREGADDR_ECCCON + 1, parity);

    return spiTransferError;
}

int8_t CanFdSpi::eccErrorAddressGet(uint16_t& address)
{
    int8_t spiTransferError = 0;
    REG_ECCSTA reg;

    spiTransferError = readWord(cREGADDR_ECCSTA, reg.word);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    address = reg.bF.ErrorAddress;

    return spiTransferError;
}

int8_t CanFdSpi::eccEventEnable(CAN_ECC_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_ECCCON;
    uint8_t eccInterrupts = 0;

    spiTransferError = readByte(a, eccInterrupts);
    if (spiTransferError) {
        return -1;
    }

    eccInterrupts |= (flags & CAN_ECC_ALL_EVENTS);

    spiTransferError = writeByte(a, eccInterrupts);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::eccEventDisable(CAN_ECC_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_ECCCON;
    uint8_t eccInterrupts = 0;

    spiTransferError = readByte(a, eccInterrupts);
    if (spiTransferError) {
        return -1;
    }

    eccInterrupts &= ~(flags & CAN_ECC_ALL_EVENTS);

    spiTransferError = writeByte(a, eccInterrupts);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::eccEventClear(CAN_ECC_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    a = cREGADDR_ECCSTA;
    uint8_t eccStat = 0;

    spiTransferError = readByte(a, eccStat);
    if (spiTransferError) {
        return -1;
    }

    eccStat &= ~(flags & CAN_ECC_ALL_EVENTS);

    spiTransferError = writeByte(a, eccStat);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}


// *****************************************************************************
// Section: CRC

int8_t CanFdSpi::crcEventEnable(CAN_CRC_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read interrupt control bits of CRC Register
    a = cREGADDR_CRC + 3;
    uint8_t crc;

    spiTransferError = readByte(a, crc);
    if (spiTransferError) {
        return -1;
    }

    crc |= (flags & CAN_CRC_ALL_EVENTS);

    spiTransferError = writeByte(a, crc);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::crcEventDisable(CAN_CRC_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read interrupt control bits of CRC Register
    a = cREGADDR_CRC + 3;
    uint8_t crc;

    spiTransferError = readByte(a, crc);
    if (spiTransferError) {
        return -1;
    }

    crc &= ~(flags & CAN_CRC_ALL_EVENTS);

    spiTransferError = writeByte(a, crc);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::crcEventClear(CAN_CRC_EVENT flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read interrupt flags of CRC Register
    a = cREGADDR_CRC + 2;
    uint8_t crc;

    spiTransferError = readByte(a, crc);
    if (spiTransferError) {
        return -1;
    }

    crc &= ~(flags & CAN_CRC_ALL_EVENTS);

    spiTransferError = writeByte(a, crc);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::crcEventGet(CAN_CRC_EVENT& flags)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read interrupt flags of CRC Register
    a = cREGADDR_CRC + 2;
    uint8_t crc;

    spiTransferError = readByte(a, crc);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    flags = (CAN_CRC_EVENT) (crc & CAN_CRC_ALL_EVENTS);

    return spiTransferError;
}

int8_t CanFdSpi::crcValueGet(uint16_t& crc)
{
    int8_t spiTransferError = 0;

    // Read CRC value from CRC Register
    spiTransferError = readHalfWord(cREGADDR_CRC, crc);

    return spiTransferError;
}


// *****************************************************************************
// Section: RAM

int8_t CanFdSpi::ramInit(uint8_t d)
{
    uint8_t txd[SPI_DEFAULT_BUFFER_LENGTH/2];
    uint32_t k;
    int8_t spiTransferError = 0;

    // Prepare data
    for (k = 0; k < SPI_DEFAULT_BUFFER_LENGTH/2; k++) {
        txd[k] = d;
    }

    uint16_t a = cRAMADDR_START;

    for (k = 0; k < ((cRAM_SIZE / SPI_DEFAULT_BUFFER_LENGTH) * 2); k++) {
        spiTransferError = writeByteArray(a, txd, SPI_DEFAULT_BUFFER_LENGTH/2);
        if (spiTransferError) {
            return -1;
        }
        a += SPI_DEFAULT_BUFFER_LENGTH/2;
    }

    return spiTransferError;
}


// *****************************************************************************
// Section: Time Stamp

int8_t CanFdSpi::timeStampEnable()
{
    int8_t spiTransferError = 0;
    uint8_t d = 0;

    spiTransferError = readByte(cREGADDR_CiTSCON + 2, d);
    if (spiTransferError) {
        return -1;
    }

    d |= 0x01;

    spiTransferError = writeByte(cREGADDR_CiTSCON + 2, d);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::timeStampDisable()
{
    int8_t spiTransferError = 0;
    uint8_t d = 0;

    spiTransferError = readByte(cREGADDR_CiTSCON + 2, d);
    if (spiTransferError) {
        return -1;
    }

    d &= 0x06;

    spiTransferError = writeByte(cREGADDR_CiTSCON + 2, d);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::timeStampGet(uint32_t& ts)
{
    int8_t spiTransferError = 0;

    spiTransferError = readWord(cREGADDR_CiTBC, ts);

    return spiTransferError;
}

int8_t CanFdSpi::timeStampSet(uint32_t ts)
{
    int8_t spiTransferError = 0;

    spiTransferError = writeWord(cREGADDR_CiTBC, ts);

    return spiTransferError;
}

int8_t CanFdSpi::timeStampModeConfigure(CAN_TS_MODE mode)
{
    int8_t spiTransferError = 0;
    uint8_t d = 0;

    spiTransferError = readByte(cREGADDR_CiTSCON + 2, d);
    if (spiTransferError) {
        return -1;
    }

    d &= 0x01;
    d |= mode << 1;

    spiTransferError = writeByte(cREGADDR_CiTSCON + 2, d);
    if (spiTransferError) {
        return -2;
    }

    return spiTransferError;
}

int8_t CanFdSpi::timeStampPrescalerSet(uint16_t ps)
{
    int8_t spiTransferError = 0;

    spiTransferError = writeHalfWord(cREGADDR_CiTSCON, ps);

    return spiTransferError;
}


// *****************************************************************************
// Section: Miscellaneous

int8_t CanFdSpi::fifoIndexGet(CAN_FIFO_CHANNEL channel, uint8_t& mi)
{
    int8_t spiTransferError = 0;
    uint16_t a = 0;

    // Read Status register
    uint8_t b = 0;
    a = cREGADDR_CiFIFOSTA + (channel * CiFIFO_OFFSET);
    a += 1; // byte[1]

    spiTransferError = readByte(a, b);
    if (spiTransferError) {
        return -1;
    }

    // Update data
    mi = b & 0x1f;

    return spiTransferError;
}

uint32_t CanFdSpi::dlcToDataBytes(CAN_DLC dlc)
{
    uint32_t dataBytesInObject = 0;

    if (dlc < CAN_DLC_12) {
        dataBytesInObject = dlc;
    } else {
        switch (dlc) {
            case CAN_DLC_12:
                dataBytesInObject = 12;
                break;
            case CAN_DLC_16:
                dataBytesInObject = 16;
                break;
            case CAN_DLC_20:
                dataBytesInObject = 20;
                break;
            case CAN_DLC_24:
                dataBytesInObject = 24;
                break;
            case CAN_DLC_32:
                dataBytesInObject = 32;
                break;
            case CAN_DLC_48:
                dataBytesInObject = 48;
                break;
            case CAN_DLC_64:
                dataBytesInObject = 64;
                break;
            default:
                break;
        }
    }

    return dataBytesInObject;
}

CAN_DLC CanFdSpi::dataBytesToDlc(uint8_t n)
{
    CAN_DLC dlc = CAN_DLC_0;

    if (n <= 4) {
        dlc = CAN_DLC_4;
    } else if (n <= 8) {
        dlc = CAN_DLC_8;
    } else if (n <= 12) {
        dlc = CAN_DLC_12;
    } else if (n <= 16) {
        dlc = CAN_DLC_16;
    } else if (n <= 20) {
        dlc = CAN_DLC_20;
    } else if (n <= 24) {
        dlc = CAN_DLC_24;
    } else if (n <= 32) {
        dlc = CAN_DLC_32;
    } else if (n <= 48) {
        dlc = CAN_DLC_48;
    } else if (n <= 64) {
        dlc = CAN_DLC_64;
    }

    return dlc;
}

uint16_t CanFdSpi::calculateCRC16(const uint8_t* data, uint16_t size)
{
    uint16_t init = 0xFFFF;
    uint8_t index;

    while (size-- != 0) {
        index = (((uint8_t) (init >> 8)) & 0xFF) ^ *data++;
        init = (init << 8) ^ crc16_table[index];
    }

    return init;
}

} // namespace canfdspi

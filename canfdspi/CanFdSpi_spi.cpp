#include "CanFdSpi.hpp"
#include "CanFdSpi_registers.hpp"

namespace canfdspi {

CanFdSpi::CanFdSpi(SpiDevice& spi)
    : _spi(spi)
{
}

int8_t CanFdSpi::reset()
{
    _txBuf[0] = (uint8_t)(cINSTRUCTION_RESET << 4);
    _txBuf[1] = 0;
    return _spi.transfer(_txBuf, _rxBuf, 2);
}

int8_t CanFdSpi::readByte(uint16_t address, uint8_t& rxd)
{
    _txBuf[0] = (uint8_t)((cINSTRUCTION_READ << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    _txBuf[2] = 0;

    int8_t err = _spi.transfer(_txBuf, _rxBuf, 3);
    rxd = _rxBuf[2];
    return err;
}

int8_t CanFdSpi::writeByte(uint16_t address, uint8_t txd)
{
    _txBuf[0] = (uint8_t)((cINSTRUCTION_WRITE << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    _txBuf[2] = txd;
    return _spi.transfer(_txBuf, _rxBuf, 3);
}

int8_t CanFdSpi::readWord(uint16_t address, uint32_t& rxd)
{
    _txBuf[0] = (uint8_t)((cINSTRUCTION_READ << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);

    int8_t err = _spi.transfer(_txBuf, _rxBuf, 6);
    if (err) return err;

    rxd = 0;
    for (uint8_t i = 2; i < 6; i++) {
        rxd += (uint32_t)_rxBuf[i] << ((i - 2) * 8);
    }
    return 0;
}

int8_t CanFdSpi::writeWord(uint16_t address, uint32_t txd)
{
    _txBuf[0] = (uint8_t)((cINSTRUCTION_WRITE << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    for (uint8_t i = 0; i < 4; i++) {
        _txBuf[i + 2] = (uint8_t)((txd >> (i * 8)) & 0xFF);
    }
    return _spi.transfer(_txBuf, _rxBuf, 6);
}

int8_t CanFdSpi::readHalfWord(uint16_t address, uint16_t& rxd)
{
    _txBuf[0] = (uint8_t)((cINSTRUCTION_READ << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);

    int8_t err = _spi.transfer(_txBuf, _rxBuf, 4);
    if (err) return err;

    rxd = 0;
    for (uint8_t i = 2; i < 4; i++) {
        rxd += (uint16_t)((uint32_t)_rxBuf[i] << ((i - 2) * 8));
    }
    return 0;
}

int8_t CanFdSpi::writeHalfWord(uint16_t address, uint16_t txd)
{
    _txBuf[0] = (uint8_t)((cINSTRUCTION_WRITE << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    for (uint8_t i = 0; i < 2; i++) {
        _txBuf[i + 2] = (uint8_t)((txd >> (i * 8)) & 0xFF);
    }
    return _spi.transfer(_txBuf, _rxBuf, 4);
}

int8_t CanFdSpi::writeByteSafe(uint16_t address, uint8_t txd)
{
    _txBuf[0] = (uint8_t)((cINSTRUCTION_WRITE_SAFE << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    _txBuf[2] = txd;

    uint16_t crc = calculateCRC16(_txBuf, 3);
    _txBuf[3] = (crc >> 8) & 0xFF;
    _txBuf[4] = crc & 0xFF;

    return _spi.transfer(_txBuf, _rxBuf, 5);
}

int8_t CanFdSpi::writeWordSafe(uint16_t address, uint32_t txd)
{
    _txBuf[0] = (uint8_t)((cINSTRUCTION_WRITE_SAFE << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    for (uint8_t i = 0; i < 4; i++) {
        _txBuf[i + 2] = (uint8_t)((txd >> (i * 8)) & 0xFF);
    }

    uint16_t crc = calculateCRC16(_txBuf, 6);
    _txBuf[6] = (crc >> 8) & 0xFF;
    _txBuf[7] = crc & 0xFF;

    return _spi.transfer(_txBuf, _rxBuf, 8);
}

int8_t CanFdSpi::readByteArray(uint16_t address, uint8_t* rxd, uint16_t nBytes)
{
    uint16_t spiTransferSize = nBytes + 2;
    if (spiTransferSize > sizeof(_txBuf)) return -1;

    _txBuf[0] = (uint8_t)((cINSTRUCTION_READ << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    for (uint16_t i = 2; i < spiTransferSize; i++) {
        _txBuf[i] = 0;
    }

    int8_t err = _spi.transfer(_txBuf, _rxBuf, spiTransferSize);
    for (uint16_t i = 0; i < nBytes; i++) {
        rxd[i] = _rxBuf[i + 2];
    }
    return err;
}

int8_t CanFdSpi::readByteArrayWithCRC(uint16_t address, uint8_t* rxd, uint16_t nBytes,
                                       bool fromRam, bool& crcIsCorrect)
{
    uint16_t spiTransferSize = nBytes + 5;
    if (spiTransferSize > sizeof(_txBuf)) return -1;

    _txBuf[0] = (uint8_t)((cINSTRUCTION_READ_CRC << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    _txBuf[2] = fromRam ? (uint8_t)(nBytes >> 2) : (uint8_t)nBytes;
    for (uint8_t i = 3; i < spiTransferSize; i++) {
        _txBuf[i] = 0;
    }

    int8_t err = _spi.transfer(_txBuf, _rxBuf, spiTransferSize);
    if (err) return err;

    uint16_t crcFromSlave = (uint16_t)(_rxBuf[spiTransferSize - 2] << 8)
                          + (uint16_t)(_rxBuf[spiTransferSize - 1]);

    // Prepend command bytes into receive buffer for CRC calculation
    _rxBuf[0] = _txBuf[0];
    _rxBuf[1] = _txBuf[1];
    _rxBuf[2] = _txBuf[2];
    uint16_t crcCalc = calculateCRC16(_rxBuf, nBytes + 3);

    crcIsCorrect = (crcFromSlave == crcCalc);

    for (uint16_t i = 0; i < nBytes; i++) {
        rxd[i] = _rxBuf[i + 3];
    }
    return 0;
}

int8_t CanFdSpi::writeByteArray(uint16_t address, const uint8_t* txd, uint16_t nBytes)
{
    uint16_t spiTransferSize = nBytes + 2;
    if (spiTransferSize > sizeof(_txBuf)) return -1;

    _txBuf[0] = (uint8_t)((cINSTRUCTION_WRITE << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    for (uint16_t i = 0; i < nBytes; i++) {
        _txBuf[i + 2] = txd[i];
    }
    return _spi.transfer(_txBuf, _rxBuf, spiTransferSize);
}

int8_t CanFdSpi::writeByteArrayWithCRC(uint16_t address, const uint8_t* txd, uint16_t nBytes,
                                        bool fromRam)
{
    uint16_t spiTransferSize = nBytes + 5;
    if (spiTransferSize > sizeof(_txBuf)) return -1;

    _txBuf[0] = (uint8_t)((cINSTRUCTION_WRITE_CRC << 4) + ((address >> 8) & 0xF));
    _txBuf[1] = (uint8_t)(address & 0xFF);
    _txBuf[2] = fromRam ? (uint8_t)(nBytes >> 2) : (uint8_t)nBytes;
    for (uint16_t i = 0; i < nBytes; i++) {
        _txBuf[i + 3] = txd[i];
    }

    uint16_t crc = calculateCRC16(_txBuf, spiTransferSize - 2);
    _txBuf[spiTransferSize - 2] = (uint8_t)((crc >> 8) & 0xFF);
    _txBuf[spiTransferSize - 1] = (uint8_t)(crc & 0xFF);

    return _spi.transfer(_txBuf, _rxBuf, spiTransferSize);
}

int8_t CanFdSpi::readWordArray(uint16_t address, uint32_t* rxd, uint16_t nWords)
{
    uint16_t spiTransferSize = nWords * 4 + 2;
    if (spiTransferSize > sizeof(_txBuf)) return -1;

    _txBuf[0] = (cINSTRUCTION_READ << 4) + ((address >> 8) & 0xF);
    _txBuf[1] = address & 0xFF;
    for (uint16_t i = 2; i < spiTransferSize; i++) {
        _txBuf[i] = 0;
    }

    int8_t err = _spi.transfer(_txBuf, _rxBuf, spiTransferSize);
    if (err) return err;

    uint16_t n = 2;
    for (uint16_t i = 0; i < nWords; i++) {
        REG_t w;
        w.word = 0;
        for (uint16_t j = 0; j < 4; j++, n++) {
            w.byte[j] = _rxBuf[n];
        }
        rxd[i] = w.word;
    }
    return 0;
}

int8_t CanFdSpi::writeWordArray(uint16_t address, const uint32_t* txd, uint16_t nWords)
{
    uint16_t spiTransferSize = nWords * 4 + 2;
    if (spiTransferSize > sizeof(_txBuf)) return -1;

    _txBuf[0] = (cINSTRUCTION_WRITE << 4) + ((address >> 8) & 0xF);
    _txBuf[1] = address & 0xFF;

    uint16_t n = 2;
    for (uint16_t i = 0; i < nWords; i++) {
        REG_t w;
        w.word = txd[i];
        for (uint16_t j = 0; j < 4; j++, n++) {
            _txBuf[n] = w.byte[j];
        }
    }
    return _spi.transfer(_txBuf, _rxBuf, spiTransferSize);
}

} // namespace canfdspi

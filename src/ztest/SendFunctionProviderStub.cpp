/*
  ZModemNonBlocking - Arduino ZModem protocol library  Copyright (c)
  2026 Wolfgang Schmieder.  All right reserved.

  Contributors:
  - Wolfgang Schmieder

  Project home: https://github.com/dac1e/ZModemNonBlocking/

  This library is free software; you can redistribute it and/or modify it
  the terms of the GNU Lesser General Public License as under published
  by the Free Software Foundation; either version 3.0 of the License,
  or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301 USA
*/

#include "ztest/SendFunctionProviderStub.h"
#include "zcrc/crc16.h"
#include "zcrc/crc32.h"
#include "zencoder/ByteEncoder.h"
#include "zutilities/DeferredOutputStream.h"

#if not defined ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif

namespace ZModemNonBlocking {

SendFunctionProviderStub SendFunctionProviderStub::instance;

uint16_t SendFunctionProviderStub::CrcModification::modifyCrc16(uint16_t crc16)
  {
    // It is a header
    if(mModulo && !mCounter) {
      crc16 = ucrc16('\0', crc16);
    }
    return crc16;
  }

uint32_t SendFunctionProviderStub::CrcModification::modifyCrc32(uint32_t crc32)
  {
    // It is a header
    if(mModulo && !mCounter) {
      crc32 = ucrc16('\0', crc32);
    }
    return crc32;
  }

void SendFunctionProviderStub::execute(DeferredOutputStream &outputStream, bool escapeAllControlCharacters,
  const HEADER_FORMAT allowedHeaderFormat, const uint8_t *bytes, size_t len, bool withXON,
  const uint8_t *crcDleSequence)
  {
    uint8_t ftype = INVALID_FRAME_TYPE;
    if(allowedHeaderFormat == HEADER_FORMAT::HEX16) {
      uint16_t crc16 = 0;
      ByteEncoder encoder;
      for(size_t i = 0; i < len; i++) {
        encoder.encode(bytes[i], escapeAllControlCharacters, true);
        crc16 = ucrc16(bytes[i], crc16);
        outputStream.write(encoder.begin(), encoder.length());
      }
      if(crcDleSequence) {
        // It is a subpacket
        crc16 = ucrc16(crcDleSequence[1], crc16);
        outputStream.write(crcDleSequence, 2);
        ZMODEM_ASSERT(isValidFrameType(ftype));
        crc16 = mSubpacketCrcModification[ftype].modifyCrc16(crc16);
      } else  {
        // It is a header
        ftype = bytes[FTYPE];
        crc16 = mHeaderCrcModification[ftype].modifyCrc16(crc16);
      }
      // Send CRC
      encoder.encode(TxFrame::getCrc16Byte(crc16, true), escapeAllControlCharacters, true);
      outputStream.write(encoder.begin(), encoder.length());
      encoder.encode(TxFrame::getCrc16Byte(crc16, false), escapeAllControlCharacters, true);
      outputStream.write(encoder.begin(), encoder.length());
      // Send tail
      if(withXON) {
        static const uint8_t t[] = {
            '\r', '\n', XON };
        outputStream.write(t, ARRAY_SIZE(t));
      } else {
        static const uint8_t t[] = {
            '\r', '\n' };
        outputStream.write(t, ARRAY_SIZE(t));
      }
    } else {
      if(allowedHeaderFormat == HEADER_FORMAT::BIN16) {
        uint16_t crc16 = 0;
        ByteEncoder encoder;
        for(size_t i = 0; i < len; i++) {
          encoder.encode(bytes[i], escapeAllControlCharacters, false);
          crc16 = ucrc16(bytes[i], crc16);
          outputStream.write(encoder.begin(), encoder.length());
        }
        if(crcDleSequence) {
          // It is a subpacket
          crc16 = ucrc16(crcDleSequence[1], crc16);
          outputStream.write(crcDleSequence, 2);
          ZMODEM_ASSERT(isValidFrameType(ftype));
          crc16 = mSubpacketCrcModification[ftype].modifyCrc16(crc16);
        } else  {
          // It is a header
          ftype = bytes[FTYPE];
          crc16 = mHeaderCrcModification[ftype].modifyCrc16(crc16);
        }
        // Send CRC
        encoder.encode(TxFrame::getCrc16Byte(crc16, true), escapeAllControlCharacters, false);
        outputStream.write(encoder.begin(), encoder.length());
        encoder.encode(TxFrame::getCrc16Byte(crc16, false), escapeAllControlCharacters, false);
        outputStream.write(encoder.begin(), encoder.length());
      } else {
        uint32_t crc32 = 0xffffffffL;
        ByteEncoder encoder;
        for(size_t i = 0; i < len; i++) {
          encoder.encode(bytes[i], escapeAllControlCharacters, false);
          crc32 = ucrc32(bytes[i], crc32);
          outputStream.write(encoder.begin(), encoder.length());
        }
        if(crcDleSequence) {
          crc32 = ucrc32(crcDleSequence[1], crc32);
          outputStream.write(crcDleSequence, 2);
          ZMODEM_ASSERT(isValidFrameType(ftype));
          crc32 = mSubpacketCrcModification[ftype].modifyCrc32(crc32);
        } else  {
          // It is a header
          ftype = bytes[FTYPE];
          crc32 = mHeaderCrcModification[ftype].modifyCrc32(crc32);
        }
        // Send CRC
        encoder.encode(TxFrame::getCrc32Byte(crc32, true, true), escapeAllControlCharacters, false);
        outputStream.write(encoder.begin(), encoder.length());
        encoder.encode(TxFrame::getCrc32Byte(crc32, true, false), escapeAllControlCharacters, false);
        outputStream.write(encoder.begin(), encoder.length());
        encoder.encode(TxFrame::getCrc32Byte(crc32, false, true), escapeAllControlCharacters, false);
        outputStream.write(encoder.begin(), encoder.length());
        encoder.encode(TxFrame::getCrc32Byte(crc32, false, false), escapeAllControlCharacters, false);
        outputStream.write(encoder.begin(), encoder.length());
      }
    }

    if(isValidFrameType(ftype)) {
      if(crcDleSequence) {
        mSubpacketCrcModification[ftype].incrementCounter();
      } else {
        mHeaderCrcModification[ftype].incrementCounter();
      }
    }
  }

} /* namespace ZModemNonBlocking */

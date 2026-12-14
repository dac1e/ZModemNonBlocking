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

#include "zencoder/ByteEncoder.h"

#include "zutilities/hexBin.h"
#include "zcommon/ZModemConstants.h"

namespace ZModemNonBlocking {

ByteEncoder::ByteEncoder(const uint8_t byte, bool escapeAllControlCharacters, bool bAsHex) :
    ByteEncoder()
  {
    encode(byte, escapeAllControlCharacters, bAsHex);
  }

ByteEncoder::ByteEncoder() :
    mLength(0), mForceEscapeLF(true), mForceEscapeGS(true)
  {
  }

size_t ByteEncoder::escape_(uint8_t *encoded, const uint8_t byte)
  {
    size_t i = 0;
    encoded[i++] = ZDLE;
    encoded[i++] = byte ^ 0x40;
    return i;
  }

size_t ByteEncoder::encodeZRUB_(uint8_t *encoded, const uint8_t byte)
  {
    static const uint8_t zrub[] = {
        ZRUB0, ZRUB1 };
    const size_t i = (byte & 0x80) != 0;
    encoded[0] = ZDLE;
    encoded[1] = zrub[i];
    return 2;
  }

size_t ByteEncoder::encode_(uint8_t *encoded, const uint8_t byte, bool escapeAllControlCharacters) const
  {
    switch(byte) {
      case 0x8d:
      case 0x0d:
        /* Commented out code below to always escape CR, as done by TeraTerm */
//      if (escapeAllControlCharacters && predecessorByte == '@') {
//        escape(byte);
//        return;
//      }
//      break;
      case ZDLE:
      case 0x10:
      case 0x90:
      case 0x11:
      case 0x91:
      case 0x13:
      case 0x93:
        return escape_(encoded, byte);
      case 0x0a:
      case 0x8a:
        if(mForceEscapeLF) {
          return escape_(encoded, byte);
        }
        break;
      case 0x1d:
      case 0x9d:
        if(mForceEscapeGS) {
          return escape_(encoded, byte);
        }
        break;

      case 0x7f:
      case 0xff:
        return encodeZRUB_(encoded, byte);
      default:
        if(escapeAllControlCharacters && (byte & 0x60) == 0) {
          return escape_(encoded, byte);
        }
        break;
    }
    /*
     * anything that ends here is so normal we might as well transmit it.
     */
    encoded[0] = byte;
    return 1;
  }

void ByteEncoder::encode(const uint8_t byte, bool escapeAllControlCharacters, bool bAsHex)
  {
    clear();
    if(bAsHex) {
      mLength = binToHex(mEncoded, &byte, 1);
    } else {
      mLength = encode_(mEncoded, byte, escapeAllControlCharacters);
    }
  }

} /* namespace ZModemNonBlocking */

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

#include "zutilities/hexBin.h"

namespace ZModemNonBlocking {

uint8_t hexToBin(uint8_t high, uint8_t low)
  {
    auto convert = [](uint8_t c) -> uint8_t {
      if (c >= '0' && c <= '9')
      return c - '0';

      if (c >= 'a' && c <= 'f')
      return c - 'a' + 10;

      if (c >= 'A' && c <= 'F')
      return c - 'A' + 10;

      return 0;
    };
    return (convert(high) << 4) | convert(low);
  }

size_t binToHex(uint8_t *hex, const uint8_t *bin, const size_t len)
  {
    auto convert = [](uint8_t nibble) -> uint8_t {
      if (nibble <= 0x09) return '0' + nibble;
      if (nibble >= 0x0a && nibble <= 0x0f) return 'a' + nibble - 0x0a;
      return 0;
    };

    for(size_t i = 0; i < len; i++) {
      hex[(2 * i)] = convert((bin[i] >> 4));
      hex[(2 * i) + 1] = convert(bin[i] & 0x0f);
    }

    return 2 * len;
  }

uint32_t hexToBin(const uint8_t *hex, const size_t len)
  {
    uint32_t result = 0;
    for(size_t i = 0; i < len; i += 2) {
      if((i + 1) < len) {
        result = (result | (hexToBin(hex[i], hex[i + 1]) >> (i * 8)));
      } else {
        result = (result | (hexToBin(static_cast<uint8_t>('0'), hex[i]) >> (i * 8)));
      }
    }
    return result;
  }

} // namespace ZModemNonBlocking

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

#include <cstring>
#include <algorithm>

#include "HeaderFormat.h"
#include "ZModemConstants.h"

#undef min
#undef max

#if not defined ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif

namespace ZModemNonBlocking {

const uint8_t headerIntroHex16[4] = {ZPAD, ZPAD, ZDLE, ZHEX16};
const uint8_t headerIntroBin16[3] = {ZPAD, ZDLE, ZBIN16};
const uint8_t headerIntroBin32[3] = {ZPAD, ZDLE, ZBIN32};

const char* headerFormatToText(const HEADER_FORMAT headerFormat)
  {
    static const char *const szHeaderFormat[] = {
        "UNKNOWN", "HEX16", "BIN16", "BIN32" };
    return szHeaderFormat[static_cast<size_t>(headerFormat)];
  }


const uint8_t* headerFormatToIntro(size_t &len, const HEADER_FORMAT headerFormat)
  {
    switch(headerFormat) {
      case HEADER_FORMAT::BIN16:
        len = ARRAY_SIZE(headerIntroBin16);
        return headerIntroBin16;
      case HEADER_FORMAT::BIN32:
        len = ARRAY_SIZE(headerIntroBin32);
        return headerIntroBin32;
      case HEADER_FORMAT::HEX16:
        len = ARRAY_SIZE(headerIntroHex16);
        return headerIntroHex16;
    }
    len = 0;
    return nullptr;
  }

HEADER_FORMAT headerIntroToFormat(const uint8_t *headerIntro, size_t len)
  {
    if(len >= ARRAY_SIZE(headerIntroHex16)) {
      if(std::memcmp(headerIntro, headerIntroHex16, ARRAY_SIZE(headerIntroHex16)) == 0) {
        return HEADER_FORMAT::HEX16;
      }
    }

    if(len >= ARRAY_SIZE(headerIntroBin16)) {
      if(std::memcmp(headerIntro, headerIntroBin16, ARRAY_SIZE(headerIntroBin16)) == 0) {
        return HEADER_FORMAT::BIN16;
      }
    }

    if(len >= ARRAY_SIZE(headerIntroBin32)) {
      if(std::memcmp(headerIntro, headerIntroBin32, ARRAY_SIZE(headerIntroBin32)) == 0) {
        return HEADER_FORMAT::BIN32;
      }
    }

    return HEADER_FORMAT::UNKNOWN;
  }

bool isHeaderIntroCompliant(const uint8_t *data, const size_t len) {
    if(memcmp(data, headerIntroHex16, std::min(len, ARRAY_SIZE(headerIntroHex16)) ) == 0) {
      return true;
    }
    if(memcmp(data, headerIntroBin16, std::min(len, ARRAY_SIZE(headerIntroBin16))) == 0) {
      return true;
    }
    if(memcmp(data, headerIntroBin16, std::min(len, ARRAY_SIZE(headerIntroBin16))) == 0) {
      return true;
    }
    return false;
}


} // namespace ZModemNonBlocking

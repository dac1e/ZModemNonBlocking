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

#pragma once

#ifndef HEADERFORMAT_H_
#define HEADERFORMAT_H_

#include <stddef.h>

#include "zcrc/zcrc.h"

namespace ZModemNonBlocking {

  enum class HEADER_FORMAT {
    UNKNOWN, HEX16, BIN16, BIN32
  };

  inline size_t crcSize(const HEADER_FORMAT headerFormat) {
    return headerFormat == HEADER_FORMAT::BIN32 ? CRC32_SIZE : CRC16_SIZE;
  }

  inline HEADER_FORMAT subPacketCrcFormat(const HEADER_FORMAT headerFormat) {
    return (headerFormat == HEADER_FORMAT::BIN32) ?
      HEADER_FORMAT::BIN32 : HEADER_FORMAT::BIN16;
  }

  extern bool isHeaderIntroCompliant(const uint8_t *headerIntro, const size_t len);
  extern const uint8_t* headerFormatToIntro(size_t &len, const HEADER_FORMAT headerFormat);
  extern HEADER_FORMAT  headerIntroToFormat(const uint8_t *headerIntro, size_t len);
  extern const char* headerFormatToText(const HEADER_FORMAT headerFormat);

}

#endif /* HEADERFORMAT_H_ */

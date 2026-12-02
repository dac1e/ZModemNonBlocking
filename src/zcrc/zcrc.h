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

#ifndef READCRC_H_
#define READCRC_H_

#include <stdint.h>

namespace ZModemNonBlocking {

inline uint32_t readCrc32(const uint8_t* crc) {
  return
      (static_cast<uint32_t>(crc[0]) << 24)
    | (static_cast<uint32_t>(crc[1]) << 16)
    | (static_cast<uint32_t>(crc[2]) <<  8)
    | (static_cast<uint32_t>(crc[3]));
}

inline uint16_t readCrc16(const uint8_t* crc) {
  return
      (static_cast<uint16_t>(crc[0]) << 8)
    | (static_cast<uint16_t>(crc[1]));
}

static constexpr size_t CRC16_SIZE    = 2;
static constexpr size_t CRC32_SIZE    = 4;

} // namespace ZModemNonBlocking

#endif /* READCRC_H_ */

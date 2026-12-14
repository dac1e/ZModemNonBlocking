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

#include "zcommon/Header.h"

#include "zcrc/zcrc.h"
#include "zcrc/crc16.h"
#include "zcrc/crc32.h"
#include "zcommon/ZModemConstants.h"
#include "zlog/ZModemLogger.h"

namespace ZModemNonBlocking {

inline uint32_t readFilePos(const uint8_t* header) {
  return
        (static_cast<uint32_t>(header[ZP3]) << 24)
      | (static_cast<uint32_t>(header[ZP2]) << 16)
      | (static_cast<uint32_t>(header[ZP1]) <<  8)
      | (static_cast<uint32_t>(header[ZP0]));
}

Header::Header() :
    mHeaderFormat(HEADER_FORMAT::UNKNOWN), mCalculatedCrc16(0), mCalculatedCrc32(0xffffffffL),
    mSubPacketIndex(0)
  {
  }

void Header::updateCrc_(const uint8_t byte)
  {
    if(mHeaderFormat == HEADER_FORMAT::BIN16 || mHeaderFormat == HEADER_FORMAT::HEX16) {
      mCalculatedCrc16 = ucrc16(byte, mCalculatedCrc16);
    } else {
      mCalculatedCrc32 = ucrc32(byte, mCalculatedCrc32);
    }
  }

void Header::push(const uint8_t received)
  {
    base_class_t::push(received);
    if(size() <= CRC_OFFSET) {
      updateCrc_(received);
    }
  }

void Header::clear(HEADER_FORMAT headerFormat)
  {
    base_class_t::clear();
    mHeaderFormat = headerFormat;
    mCalculatedCrc16 = 0;
    mCalculatedCrc32 = 0xffffffffL;
    mSubPacketIndex = 0;
  }

bool Header::isCrcOk() const
  {
    switch(mHeaderFormat) {
      case HEADER_FORMAT::BIN16:
      case HEADER_FORMAT::HEX16: {
        const uint16_t crc16 = readCrc16(getCrcPos_());
        return crc16 == mCalculatedCrc16;
      }

      case HEADER_FORMAT::BIN32: {
        const uint32_t crc32 = readCrc32(getCrcPos_());
        return crc32 == mCalculatedCrc32;
      }
    }
    return false;
  }

ZModemNonBlocking::file_pos_t Header::getFilePos() const
  {
    if((at(FTYPE) == ZDATA) || (at(FTYPE) == ZRPOS) || (at(FTYPE) == ZEOF) || (at(FTYPE) == ZACK)) {
      return readFilePos(data());
    }
    return 0xffffffff;
  }

}

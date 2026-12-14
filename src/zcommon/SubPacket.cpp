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

#include "zcommon/SubPacket.h"

#include "zcrc/zcrc.h"
#include "zcrc/crc16.h"
#include "zcrc/crc32.h"
#include "zcommon/ZModemAssert.h"

namespace ZModemNonBlocking {

void SubPacket::updateCrc_(const uint8_t byte)
  {
    if(mHeader.getHeaderFormat() == HEADER_FORMAT::BIN16
        || mHeader.getHeaderFormat() == HEADER_FORMAT::HEX16) {
      mCalculatedCrc16 = ucrc16(byte, mCalculatedCrc16);
    } else {
      mCalculatedCrc32 = ucrc32(byte, mCalculatedCrc32);
    }
  }

bool SubPacket::isCrcOk() const
  {
    switch(subPacketCrcFormat(mHeader.getHeaderFormat())) {
      case HEADER_FORMAT::BIN16: {
        const uint16_t crc16 = readCrc16(data() + mCrcPos);
        return crc16 == mCalculatedCrc16;
      }
      case HEADER_FORMAT::BIN32: {
        const uint32_t crc32 = readCrc32(data() + mCrcPos);
        return crc32 == mCalculatedCrc32;
      }
    }
    return false;
  }

SubPacket::SubPacket() :
    mCrcDleSequence(0), mCrcPos(0), mCalculatedCrc16(0),
    mCalculatedCrc32(0xffffffffL)
  {
  }

void SubPacket::move(SubPacket &other)
  {
    base_class_t::move(other);
    mHeader = other.mHeader;
    mCrcDleSequence = other.mCrcDleSequence;
    mCrcPos = other.mCrcPos;
    mCalculatedCrc16 = other.mCalculatedCrc16;
    mCalculatedCrc32 = other.mCalculatedCrc32;
  }

bool SubPacket::push(const uint8_t byte)
  {
    if(base_class_t::push(byte)) {
      if(!mCrcDleSequence) {
        updateCrc_(byte);
      }
      return true;
    }
    return false;
  }

void SubPacket::establishCrcPos(const uint8_t crcDleSequence)
  {
    updateCrc_(crcDleSequence);
    mCrcPos = size();
    mCrcDleSequence = crcDleSequence;
  }

bool SubPacket::isCrcReceived()
  {
    switch(mHeader.getHeaderFormat()) {
      case HEADER_FORMAT::BIN16:
      case HEADER_FORMAT::HEX16:
        return receivedCrcLength() >= CRC16_SIZE;
      case HEADER_FORMAT::BIN32:
        return receivedCrcLength() >= CRC32_SIZE;
    }
    ZMODEM_ASSERT(false);
    return false;
  }

void SubPacket::clearCrc_()
  {
    mCalculatedCrc16 = 0;
    mCalculatedCrc32 = 0xffffffffL;
  }

void SubPacket::clear()
  {
    // Keep mHeaderFormat. Needed in case of multiple subsequent subpackets
    base_class_t::clear();
    mCrcDleSequence = 0;
    mCrcPos = 0;
    clearCrc_();
  }

}

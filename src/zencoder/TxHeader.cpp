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

#include "zencoder/TxHeader.h"
#include "zcommon/ZModemConstants.h"

#if not defined ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif

namespace ZModemNonBlocking {

TxHeader::TxHeader(uint8_t ftype) :
    mBuffer {ftype, 0x0, 0x0, 0x0, 0x0 } {
}

void TxHeader::setFilePos(file_pos_t filePos) {
  mBuffer[ZP0] = filePos & 0xff;
  mBuffer[ZP1] = (filePos >> 8) & 0xff;
  mBuffer[ZP2] = (filePos >> 16) & 0xff;
  mBuffer[ZP3] = (filePos >> 24) & 0xff;
}

const uint8_t* TxHeader::getBody(size_t &len) const {
  len = ARRAY_SIZE(mBuffer);
  return mBuffer;
}

} // namespace ZModemNonBlocking

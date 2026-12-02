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

#ifndef ZENCODER_TXHEADER_H_
#define ZENCODER_TXHEADER_H_

#pragma once

#include <stdint.h>
#include <stddef.h>

#include "zcommon/ZModemConstants.h"
#include "zcommon/HeaderFormat.h"
#include "zfilesys/file_pos_t.h"

namespace ZModemNonBlocking {

class TxHeader {
  uint8_t mBuffer[5];

public:
  TxHeader(uint8_t ftype);

  void setZF0(uint8_t zf0) {mBuffer[ZF0] = zf0;}
  void setZF1(uint8_t zf1) {mBuffer[ZF1] = zf1;}
  void setZF2(uint8_t zf2) {mBuffer[ZF2] = zf2;}
  void setZF3(uint8_t zf3) {mBuffer[ZF3] = zf3;}

  void setZP0(uint8_t zp0) {mBuffer[ZP0] = zp0;}
  void setZP1(uint8_t zp1) {mBuffer[ZP1] = zp1;}
  void setZP2(uint8_t zp2) {mBuffer[ZP2] = zp2;}
  void setZP3(uint8_t zp3) {mBuffer[ZP3] = zp3;}

  void setFilePos(file_pos_t filePos);

  const uint8_t* getBody(size_t &len) const;
  FRAME_TYPE getFtype() const {return static_cast<FRAME_TYPE>(mBuffer[FTYPE]);}
};

} /* namespace ZModemNonBlocking */

#endif /* ZENCODER_TXHEADER_H_ */

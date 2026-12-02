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

#include "zcommon/ZModemConstants.h"
#include "zutilities/StringableEnum.h"

namespace ZModemNonBlocking {

const uint8_t ZDLE_ZCRCE[] = {ZDLE, ZCRCE};
const uint8_t ZDLE_ZCRCG[] = {ZDLE, ZCRCG};
const uint8_t ZDLE_ZCRCQ[] = {ZDLE, ZCRCQ};
const uint8_t ZDLE_ZCRCW[] = {ZDLE, ZCRCW};

const uint8_t abortSequence[18] = {CAN, CAN, CAN, CAN, CAN, CAN, CAN, CAN, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08};

const char* ftypeToString(const FRAME_TYPE& ftype) {
  const char* const szFtype[] =  {
    "ZRQINIT",
    "ZRINIT",
    "ZSINIT",
    "ZACK",
    "ZFILE",
    "ZSKIP",
    "ZNAK",
    "ZABORT",
    "ZFIN",
    "ZRPOS",
    "ZDATA",
    "ZEOF",
    "ZFERR",
    "ZCRC",
    "ZCHALLENGE",
    "ZCOMPL",
    "ZCAN",
    "ZFREECNT",
    "ZCOMMAND",
    "ZSTDERR",
  };
  return szFtype[ftype];
}

template<> const char* (*const StringableEnum<FRAME_TYPE>::mToString)(const FRAME_TYPE&) = ftypeToString;


const char* dleSeqToSemantics(const uint8_t dleSeq)
  {
    static const char* const szDleSq[] = {
      "FRM_ENDS",
      "FRM_CONT",
      "FRM_CONT|ZACK_EXP",
      "FRM_ENDS|ZACK_EXP",
      "ZRUB0",
      "ZRUB1",
    };

    if((dleSeq < ZCRCE) || (dleSeq > ZRUB1)) {
      return "?";
    }

    return szDleSq[dleSeq - ZCRCE];
  }

const char* dleSeqToText(const uint8_t dleSeq)
  {
    static const char* const szDleSq[] = {
      "ZCRCE",
      "ZCRCG",
      "ZCRCQ",
      "ZCRCW",
      "ZRUB0",
      "ZRUB1",
    };

    if((dleSeq < ZCRCE) || (dleSeq > ZRUB1)) {
      return "?";
    }

    return szDleSq[dleSeq - ZCRCE];
  }

uint8_t crcDleSequenceToCrcType(const uint8_t *crcDleSeq)
  {
    if (memcmp(crcDleSeq, ZDLE_ZCRCE, CRC_DLE_SEQ_LEN) == 0) {
      return ZCRCE;
    }
    if (memcmp(crcDleSeq, ZDLE_ZCRCG, CRC_DLE_SEQ_LEN) == 0) {
      return ZCRCG;
    }
    if (memcmp(crcDleSeq, ZDLE_ZCRCQ, CRC_DLE_SEQ_LEN) == 0) {
      return ZCRCQ;
    }
    if (memcmp(crcDleSeq, ZDLE_ZCRCW, CRC_DLE_SEQ_LEN) == 0) {
      return ZCRCW;
    }
    return 0;
  }

bool ftypeHasSubPacket(const FRAME_TYPE ftype)
  {
    switch(ftype) {
      case ZCOMMAND:
      case ZSTDERR:
      case ZSINIT:
      case ZFILE:
      case ZDATA:
        return true;
    }
    return false;
  }

} // namespace ZModemNonBlocking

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

#ifndef ZTEST_SENDFUNCTIONPROVIDERSTUB_H_
#define ZTEST_SENDFUNCTIONPROVIDERSTUB_H_

#include "zcommon/HeaderFormat.h"
#include "zencoder/TxFrame.h"

namespace ZModemNonBlocking {

class DeferredOutputStream;

class SendFunctionProviderStub : public TxFrame::ISendFunctionProvider {

  class CrcModification {
    unsigned mModulo;    // 0 means never
    unsigned mCounter;

  public:
    CrcModification() :
        mCounter(0), mModulo(0)
      {
      }

    void incrementCounter()
      {
        if(mModulo) {
          mCounter += (mCounter + 1) % mModulo;
        }
      }

    void setModulo(unsigned modulo) {
        mModulo = modulo;
    }

    uint16_t modifyCrc16(uint16_t crc16);
    uint32_t modifyCrc32(uint32_t crc32);
  };

  CrcModification mSubpacketCrcModification[FRAME_TYPE_COUNT];
  CrcModification mHeaderCrcModification[FRAME_TYPE_COUNT];
public:

  void execute(DeferredOutputStream &outputStream, bool escapeAllControlCharacters,
    const HEADER_FORMAT allowedHeaderFormat, const uint8_t *bytes, size_t len, bool withXON,
    const uint8_t *crcDleSequence) override;


  void enableHeaderCrcModification(const FRAME_TYPE frameType, const unsigned modulo)
    {
      mHeaderCrcModification[frameType].setModulo(modulo);
    }

  void disableHeaderCrcModification(const FRAME_TYPE frameType)
    {
      mHeaderCrcModification[frameType].setModulo(0);
    }

  void enableSubpacketCrcModification(const FRAME_TYPE frameType, const unsigned modulo)
    {
      mSubpacketCrcModification[frameType].setModulo(modulo);
    }

  void disableSubpacketCrcModification(const FRAME_TYPE frameType)
    {
      mSubpacketCrcModification[frameType].setModulo(0);
    }

  void clearAllCrcModifications() {
      for(CrcModification& modification : mSubpacketCrcModification) {
        modification.setModulo(0);
      }

      for(CrcModification& modification : mHeaderCrcModification) {
        modification.setModulo(0);
      }
  }

  static SendFunctionProviderStub instance;
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_SENDFUNCTIONPROVIDERSTUB_H_ */

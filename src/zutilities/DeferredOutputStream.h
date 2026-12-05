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

#ifndef ZUTILITIES_DEFERREDOUTPUTSTREAM_H_
#define ZUTILITIES_DEFERREDOUTPUTSTREAM_H_

#include <stdint.h>

#include "zarduino_dependencies/arduinoStream.h"
#include "zarduino_dependencies/arduinoSerial.h"

#include "zcommon/ZModemAssert.h"
#include "DynamicByteArray.h"


namespace ZModemNonBlocking {

class DeferredOutputStream {
  DynamicByteArray mFifo;
  size_t mPos;
  Print* mOstream;
  bool mIsSerialOstream;

  // Telnet-IAC-Escaping
  bool mDuplicateFF;

public:
  DeferredOutputStream(Print *ostream = nullptr) :
      mPos(0), mOstream(ostream), mIsSerialOstream(false), mDuplicateFF(false)
    {
    }

  void setIacEscape(const bool bEnable) {mDuplicateFF = bEnable;}
  bool getIacEscape() const {return mDuplicateFF;}

  void setOstream(typeof(Serial)* serial) {mOstream = serial; mIsSerialOstream = true;}
  void setOstream(Print* ostream) {mOstream = ostream; mIsSerialOstream = false;}

  size_t write(const uint8_t *buffer, size_t size);
  size_t write(uint8_t byte);

  // All remaining bytes will be written to ostream, if maxRxBytesToProcess is zero.
  size_t update(const size_t maxTxBytesToProcess);
  size_t flush() {return update(0);}
  void clear() {mFifo.clear(); mPos = 0;}

  // Return the number of bytes pending in the fifo.
  size_t fifoSize() const {return mFifo.size() - mPos;}
  bool hasOsteam() const {return mOstream != nullptr;}
};

} /* namespace ZModemNonBlocking */

#endif /* ZUTILITIES_DEFERREDOUTPUTSTREAM_H_ */

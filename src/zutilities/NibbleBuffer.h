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

#ifndef NIBBLEBUFFER_H_
#define NIBBLEBUFFER_H_

#include <stdint.h>

namespace ZModemNonBlocking {

class NibbleBuffer {
  uint8_t mBuffer[2];
  bool mIsLowerNibble;

public:
  NibbleBuffer() : mIsLowerNibble(false) {;}

  bool push(uint8_t nibble) {
    const bool byteAvailable = mIsLowerNibble;
    mBuffer[mIsLowerNibble] = nibble;
    mIsLowerNibble = not mIsLowerNibble;
    return byteAvailable;
  }

  void clear() {mIsLowerNibble = false;}

  uint8_t lowerNibble() const {return mBuffer[1];}
  uint8_t upperNibble() const {return mBuffer[0];}
};

}

#endif /* NIBBLEBUFFER_H_ */

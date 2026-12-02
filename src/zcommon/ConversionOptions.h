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

#ifndef ZCOMMON_CONVERSIONOPTIONS_H_
#define ZCOMMON_CONVERSIONOPTIONS_H_

#include <stdint.h>

namespace ZModemNonBlocking {

class CONVERSION_OPTIONS {
  uint8_t mValue;

public:
  static constexpr uint8_t NORMAL  = 0x00;
  static constexpr uint8_t ZCBIN   = 0x01;
  static constexpr uint8_t ZCNL    = 0x02;
  static constexpr uint8_t ZCRESUM = 0x03;

  CONVERSION_OPTIONS() : mValue(NORMAL) {}
  CONVERSION_OPTIONS(const uint8_t value) : mValue(value) {}

  void set(const uint8_t zf0) {mValue = zf0;}
  uint8_t get() const {return mValue;}

  void clear() {mValue = NORMAL;}
};

} /* namespace ZModemNonBlocking */

#endif /* ZCOMMON_CONVERSIONOPTIONS_H_ */

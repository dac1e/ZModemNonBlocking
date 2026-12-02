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

#ifndef TRANSPORTOPTIONS_H_
#define TRANSPORTOPTIONS_H_

#include <stdint.h>

namespace ZModemNonBlocking {

class TRANPORT_OPTIONS {
  uint8_t mValue;

public:
  static constexpr uint8_t NORMAL = 0x00;
  static constexpr uint8_t ZTRLE  = 0x02;

  TRANPORT_OPTIONS() : mValue(NORMAL) {}
  TRANPORT_OPTIONS(const uint8_t value) : mValue(value) {}

  void set(const uint8_t zf2) { mValue = zf2;}
  uint8_t get() const {return mValue;}
  void clear() {mValue = 0;}
};

} /* namespace ZModemNonBlocking */

#endif /* TRANSPORTOPTIONS_H_ */

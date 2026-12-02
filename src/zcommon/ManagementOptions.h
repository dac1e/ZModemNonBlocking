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

#ifndef MANAGEMENTOPTIONS_H_
#define MANAGEMENTOPTIONS_H_

#include <stdint.h>

namespace ZModemNonBlocking {

class MANAGEMENT_OPTIONS {
  static constexpr uint8_t ZMSKNOLOC = 0x80; /* bypass the current file if the receiver
                                                does not have a file with the same name */
  uint8_t mValue;

public:
  static constexpr uint8_t ZMDEFAULT = 0x00;
  static constexpr uint8_t ZMNEWL  = 0x01; /* Transfer if source newer or longer */
  static constexpr uint8_t ZMCRC   = 0x02; /* Transfer if different file CRC or length */
  static constexpr uint8_t ZMAPND  = 0x03; /* Append contents to existing file (if any) */
  static constexpr uint8_t ZMCLOB  = 0x04; /* Replace existing file */
  static constexpr uint8_t ZMNEW   = 0x05; /* Transfer if source newer */
  static constexpr uint8_t ZMDIFF  = 0x06; /* Transfer if dates or lengths different */
  static constexpr uint8_t ZMPROT  = 0x07; /* Protect destination file */
  static constexpr uint8_t ZMCHNG  = 0x08; /* Change filename if destination exists */

  MANAGEMENT_OPTIONS() : mValue(0) {}
  MANAGEMENT_OPTIONS(const uint8_t value) : mValue(value) {}

  void set(const uint8_t zf1) { mValue = zf1;}
  uint8_t get() const {return mValue;}

  bool isZMSKNOLOC() const {return (mValue & ZMSKNOLOC) != 0;}
  uint8_t getOverwriteLogic() const {return mValue & 0x1f;}
  void clear() {mValue = 0;}

  static const char* toText(const MANAGEMENT_OPTIONS& managementOptions);
};



} /* namespace ZModemNonBlocking */

#endif /* MANAGEMENTOPTIONS_H_ */

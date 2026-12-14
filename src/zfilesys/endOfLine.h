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

#ifndef ZFILESYS_ENDOFLINE_H_
#define ZFILESYS_ENDOFLINE_H_

#include <stdint.h>
#include <stddef.h>

namespace ZModemNonBlocking {

enum class EOL_TYPE {
  // Either "\r\n\" (win) or "\n" (unix) or \r (mac os until version 9)
  WIN = 0, UNIX, OLD_MAC, COUNT
};

extern const uint8_t* findEolEnd(const uint8_t *const data, const size_t len,
  const uint8_t *const prefix, size_t &skippedEolCharsCnt);
extern bool endsWithWinEolFirstChar(const uint8_t *const data, size_t &len);
extern const uint8_t* eolTypeToString(EOL_TYPE eolType, size_t &len);
extern const char* eolTypeToString(EOL_TYPE eolType);

inline const uint8_t* boolToEolFirstChar(bool isEolFirstChar)
  {
    return isEolFirstChar ?
        reinterpret_cast<const uint8_t*>(eolTypeToString(EOL_TYPE::WIN)) : nullptr;
  }

} // namespace ZModemNonBlocking

#endif /* ZFILESYS_ENDOFLINE_H_ */

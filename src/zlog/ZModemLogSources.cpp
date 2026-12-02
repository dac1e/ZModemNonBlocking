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

#include "ZModemLogSources.h"

#include "zutilities/DynamicByteArray.h"

#if not defined ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif

namespace ZModemNonBlocking {

static const char* const szSources[] = {
    "BYTE_DCOD",
    "RX_HDINTR",
    "RX_HEADER",
    "RX_SUBPKT",
    "RX_FRAME ",
    "RECEIVER ",
    "SENDER   ",
};

const char* logSourcesToString(DynamicByteArray &buffer, const uint32_t logSources)
  {
    uint32_t bitIterator = 1;
    size_t i = 0;
    bool bComma = false;
    while (i < ARRAY_SIZE(szSources)) {
      if ((1 << i) & logSources) {
        if(bComma) {
          buffer.push(", ");
        }
        bComma = true;
        buffer.push(szSources[i]);
      }
      i++;
    }
    return buffer.toString();
  }

}

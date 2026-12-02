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

#include "zutilities/findstr.h"

#include <cstring>
#include <algorithm>
#include <stdint.h>

#include "DynamicByteArray.h"

namespace ZModemNonBlocking {

const uint8_t* findstr(const uint8_t *data, const size_t len, const char *str)
  {
    const size_t n = std::strlen(str);
    if(len >= n) {
      for(size_t i = 0; i < len; i++) {
        if(std::memcmp(&data[i], str, n) == 0) {
          return &data[i];
        }
      }
    }
    return nullptr;
  }

const uint8_t* findchr(const uint8_t *data, const size_t len, const uint8_t c)
  {
    const uint8_t *const end = data + len;
    const uint8_t *result = std::find(data, end, c);
    if(result == end) {
      return nullptr;
    }
    return result;
  }

}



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

#include "zfilesys/endOfLine.h"

#include <cstring>
#include <stddef.h>
#include "zutilities/findstr.h"

namespace ZModemNonBlocking {

static const char* const szEol[] = {"\r\n", "\n", "\r"};

const uint8_t* eolTypeToString(EOL_TYPE eolType, size_t &len)
  {
    const size_t i = (size_t) eolType;
    len = std::strlen(szEol[i]);
    return reinterpret_cast<const uint8_t*>(szEol[i]);
  }

const char* eolTypeToString(EOL_TYPE eolType)
  {
    const size_t i = (size_t) eolType;
    return szEol[i];
  }

bool endsWithWinEolFirstChar(const uint8_t *const data, size_t &len)
  {
    if(len > 0) {
      if(data[len - 1] == '\r') {
        len--;
        return true;
      }
    }
    return false;
  }

const uint8_t* findEolEnd(const uint8_t *const data, const size_t len, const uint8_t *const prefix,
  size_t &skippedEolCharsCnt)
  {

    if(prefix && prefix[0] == '\r') {
      if((len > 0) && data[0] == '\n') {
        // found EOL::WIN
        skippedEolCharsCnt = 1;
        return &data[1];
      }
    }

    {
      const uint8_t *const found = findstr(data, len, szEol[0]);
      if(found) {
        // found EOL::WIN
        skippedEolCharsCnt = 2;
        return &found[skippedEolCharsCnt];
      }
    }

    {
      const uint8_t *const found = findchr(data, len, '\n');
      if(found != nullptr) {
        if(found == data) {
          // there is no predecessor char which could be a \r
          skippedEolCharsCnt = 1;
          return &found[1];
        }

        // look if the predecessor is a \r
        if(found[-1] != '\r') {
          // .. it isn't, so we found a unix eol
          skippedEolCharsCnt = 1;
          return &found[1];
        }

        // it is a win eol \r\n
        skippedEolCharsCnt = 2;
        return &found[1];

      }
    }

    {
      if(prefix && prefix[0] == '\r') {
        skippedEolCharsCnt = 0;
        return data;
      }

      const uint8_t *const found = findchr(data, len, '\r');
      if(found != nullptr) {
        if(&found[1] < &data[len]) {
          // there is no successor char which could be a \n
          skippedEolCharsCnt = 1;
          return &found[1];
        }

        if(len > 1) {
          if(found[1] != '\n') {
            // .. it isn't, so we found an old mac eol
            skippedEolCharsCnt = 1;
            return &found[1];
          }

          // it is a win eol \r\n
          skippedEolCharsCnt = 2;
          return &found[2];
        }
      }
    }

    skippedEolCharsCnt = 0;
    return &data[len];
  }

} // namespace ZModemNonBlocking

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

#include "zcommon/Capabilities.h"

#include "zutilities/hexBin.h"

namespace ZModemNonBlocking {

Capabilities::Capabilities(uint16_t flags) :
    mFlags(flags), mFileBufferSize(NONSTOP_IO)
  {
    mAttn.push('\0'); // The attention string must at least have a \0 character
  }

Capabilities::Capabilities() :
    Capabilities(0)
  {
  }

bool Capabilities::setAttn(const uint8_t *const bytes, const size_t count)
  {
    if(not count) {
      return true;
    }

    if(bytes[count - 1] == '\0') { // last character must be a terminating '\0'
      if(count <= mAttn.capacity()) { // must not be larger than 32 bytes.
        mAttn.set(bytes, count);
        return true;
      }
    }
    return false;
  }

const char* Capabilities::zfToString(char *buffer) const
  {
    static const char *const szZF0 = "ZF0:";
    static const char *const szZF1 = ", ZF1:";

    size_t i = 0;
    strcpy(&buffer[i], szZF0);
    i += strlen(szZF0);
    const uint8_t zf0 = getZF0();
    i += binToHex(reinterpret_cast<uint8_t*>(&buffer[i]), &zf0, 1);
    strcpy(&buffer[i], szZF1);
    i += strlen(szZF1);
    const uint8_t zf1 = getZF1();
    i += binToHex(reinterpret_cast<uint8_t*>(&buffer[i]), &zf1, 1);
    buffer[i++] = '\0';
    return buffer;
  }

const char* Capabilities::zpToString(char *buffer) const
  {
    static const char *const szZP0 = "ZP0:";
    static const char *const szZP1 = ", ZP1:";

    size_t i = 0;
    strcpy(&buffer[i], szZP0);
    i += strlen(szZP0);
    const uint8_t zp0 = getZP0();
    i += binToHex(reinterpret_cast<uint8_t*>(&buffer[i]), &zp0, 1);
    strcpy(&buffer[i], szZP1);
    i += strlen(szZP1);
    const uint8_t zp1 = getZP1();
    i += binToHex(reinterpret_cast<uint8_t*>(&buffer[i]), &zp1, 1);
    buffer[i++] = '\0';
    return buffer;
  }

} /* namespace ZModemNonBlocking */

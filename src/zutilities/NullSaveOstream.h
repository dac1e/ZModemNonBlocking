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

#ifndef ZUTILITIES_NULLSAVEOSTREAM_H_
#define ZUTILITIES_NULLSAVEOSTREAM_H_

#include <stdlib.h>
#include "zarduino_dependencies/arduinoStream.h"

namespace ZModemNonBlocking {

template<typename STREAM_T> class NullSaveOstream : public Print {
  STREAM_T* mStream;

public:
  inline NullSaveOstream(STREAM_T* stream) : mStream(stream) {}
  inline NullSaveOstream() :  mStream(nullptr) {}
  void setOstream(STREAM_T* stream) {mStream = stream;}

  size_t write(uint8_t byte) override
    {
      if(mStream) {
        mStream->write(byte);
      }
      return 1;
    }

  size_t printHex(unsigned long n, bool bUpperCase = false)
    {
      const char referenceChar = bUpperCase ? 'A' : 'a';
      char buf[8 * sizeof(long) + 1]; // Assumes 8-bit chars plus zero byte.
      char *str = &buf[sizeof(buf) - 1];
      *str = '\0';
      do {
        char c = n % 16;
        n /= 16;
        *--str = c < 10 ?
            c + '0' : c + referenceChar - 10;
      } while(n);

      return Print::write(str);
    }
};

} // namespace ZModemNonBlocking


#endif /* ZUTILITIES_NULLSAVEOSTREAM_H_ */

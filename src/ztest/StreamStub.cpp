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

#include <cstdlib>
#include <cstring>
#include <cctype>

#include "ztest/StreamStub.h"

namespace ZModemNonBlocking {

StreamStub::StreamStub(const char *name) :
    mConsumed(0), mName(name)
  {
  }

int StreamStub::read() {
  if (available()) {
    return mBuffer[mConsumed++];
  }
  return -1;
}

int StreamStub::peek()
  {
    if (available()) {
      return mBuffer[mConsumed];
    }
    return -1;
  }

void StreamStub::flush()
  {
    // Stream stub cannot flush.
  }

void StreamStub::clear()
  {
    mConsumed = 0;
    mBuffer.clear();
  }

size_t StreamStub::write(uint8_t byte)
  {
    mBuffer.push(byte);
    return 1;
  }

bool StreamStub::equals(const char *szExpected) const
  {
    return equals(reinterpret_cast<const uint8_t*>(szExpected), std::strlen(szExpected));
  }

bool StreamStub::equals(const uint8_t *expected, size_t expectedLen) const
  {
    if(size() != expectedLen) {
      return false;
    }

    for(size_t i = 0; i < expectedLen; i++) {
      if(mBuffer[i] != expected[i]) {
        return false;
      }
    }
    return true;
  }

bool StreamStub::beginsWith(const uint8_t *expected, size_t expectedLen) const
  {
    if(size() < expectedLen) {
      return false;
    }

    for(size_t i = 0; i < expectedLen; i++) {
      if(mBuffer[i] != expected[i]) {
        return false;
      }
    }
    return true;
  }

void StreamStub::StreamStub::dropFront(size_t count)
  {
    mBuffer.dropFront(count);
    mConsumed -= count;
  }
} /* namespace ZModemNonBlocking */

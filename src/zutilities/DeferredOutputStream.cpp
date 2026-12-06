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

#include "DeferredOutputStream.h"

namespace ZModemNonBlocking {

static const uint8_t duplicateFF[] = {0xff, 0xff};

size_t DeferredOutputStream::write(const uint8_t *buffer, size_t size)
  {
    if(mDuplicateFF) {
      size_t charCount = 0;
      for(size_t i = 0; i < size; i++) {
        if((buffer[i] == 0xff)) {
          // Telnet-IAC-Escaping
          charCount += mFifo.push(duplicateFF, 2, mPos) ? 2 : 0;
        }
        else {
          charCount += mFifo.push(&buffer[i], 1, mPos) ? 1 : 0;
        }
      }
      return charCount;
    }
    return mFifo.push(buffer, size, mPos) ? size : 0;
  }

size_t DeferredOutputStream::write(uint8_t byte)
  {
    if((byte == 0xff) && mDuplicateFF) {
      // Telnet-IAC-Escaping
      return mFifo.push(duplicateFF, 2, mPos) ? 2 : 0;
    }
    return mFifo.push(&byte, 1, mPos) ? 1 : 0;
  }

size_t DeferredOutputStream::update(const size_t maxTxBytesToProcess)
  {
    if(mOstream) {
      size_t remain = fifoSize();
      if (remain) {
        size_t count = (maxTxBytesToProcess == 0) || (remain < maxTxBytesToProcess) ?
            remain : maxTxBytesToProcess;

        if(mIsSerialOstream) {
          const size_t availableForWrite =
              reinterpret_cast<typeof(Serial)*>(mOstream)->availableForWrite();
          if(availableForWrite < count) {
            count = availableForWrite;
          }
        }

        if(count) {
          const size_t written = mOstream->write(&mFifo[mPos], count);
          mPos += written;
          remain = mFifo.size() - mPos;
        }
      }
      if (!remain) {
        clear();
      }
      return remain;
    }

    // No output stream available.
    clear();
    return 0;
  }

} /* namespace ZModemNonBlocking */

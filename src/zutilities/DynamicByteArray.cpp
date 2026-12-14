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

#undef min
#undef max

#include <cstdlib>
#include <algorithm>
#include "DynamicByteArray.h"
#include "zutilities/findstr.h"

namespace ZModemNonBlocking {

DynamicByteArray::DynamicByteArray(const DynamicByteArray &other, size_t maxLen) : DynamicByteArray()
  {
    const size_t size = std::min(maxLen, other.mCapacity /* */);
    if(realloc_(size)) {
      std::memcpy(mData, other.mData, size);
      mData[size] = '\0'; // realloc() has already allocate one more character for '\0'
      mSize = size;
    }
  }

DynamicByteArray::DynamicByteArray(DynamicByteArray &other, bool bMove) : DynamicByteArray()
  {
    if(bMove) {
      move(other);
    } else {
      if(realloc_(other.mCapacity)) {
        std::memcpy(mData, other.mData, other.mSize);
        mSize = other.mSize;
      }
    }
  }

int32_t DynamicByteArray::replace(size_t len, const char *from, const char *to) {
  int32_t result = 0;

  const size_t fromLen = std::strlen(from);
  const size_t toLen = std::strlen(to);

  uint8_t* found = const_cast<uint8_t*>(findstr(mData, len, from));
  while(found) {
    result++;
    if(toLen > fromLen) {
      const size_t enlargement = toLen - fromLen;
      const size_t offset = found - mData;
      // note that realloc may invalidate the found pointer.
      if(not realloc_(size() + enlargement)) {
        return -1;
      }
      // ensure the the found pointer is valid.
      found = mData + offset;
    }

    const uint8_t* end = nullptr;
    const uint8_t* const bufferEnd = mData + mSize;
    if(toLen > fromLen) {
      const size_t tailSize = bufferEnd - found;
      const size_t enlargement = toLen - fromLen;
      std::memmove(found + enlargement, found, tailSize);
      std::memcpy(found, to, toLen);
      end = found + enlargement + tailSize;
      mSize += enlargement;
    } else {
      const size_t tailSize = bufferEnd - (found + fromLen);
      const size_t reduction = fromLen - toLen;
      std::memmove(found + toLen, found + fromLen, tailSize);
      std::memcpy(found, to, toLen);
      end = found + toLen + tailSize;
      mSize -= reduction;
    }

    mData[mSize] = '\0';

    const size_t remain = end - (found + toLen);
    found = const_cast<uint8_t*>(findstr(found + toLen, remain, from));
  }
  return result;
}

DynamicByteArray::~DynamicByteArray()
  {
    clear();
  }

void DynamicByteArray::clear()
  {
    if(mData != nullptr) {
      std::free(mData);
      mData = nullptr;
      mCapacity = 0;
      mSize = 0;
    }
  }

bool DynamicByteArray::realloc_(size_t size, size_t &beginPos)
  {
    ZMODEM_ASSERT(beginPos <= mSize);
    ZMODEM_ASSERT(beginPos <= size);

    const size_t newCapacity = size - beginPos;
    const size_t newSize = mSize - beginPos;
    if(mCapacity < newCapacity) {
      // allocate one more character for '\0'
      uint8_t *const data = static_cast<uint8_t*>(std::malloc(newCapacity + 1));
      if(data) {
        std::memset(data, 0, newCapacity + 1);
        if(mData) {
          std::memcpy(data, &mData[beginPos], newSize + 1); // +1 -> copy with trailing \0
          std::free(mData);
        }
        mCapacity = newCapacity;
        mData = data;
        mSize = newSize;
        beginPos = 0;
        return true;
      }
      return false;
    }

    if(newCapacity) {
      if(mData) {
        std::memmove(mData, &mData[beginPos], newSize + 1); // +1 -> move with trailing \0
      }
      mSize = newSize;
      beginPos = 0;
      return true;
    }

    clear();
    beginPos = 0;
    return true;
  }

bool DynamicByteArray::realloc_(size_t size)
  {
    size_t beginPos = 0;
    return realloc_(size, beginPos);
  }

void DynamicByteArray::move(DynamicByteArray &from) {
  clear();
  mSize = from.mSize;
  mCapacity = from.mCapacity;
  mData = from.mData;
  from.mData = nullptr;
  from.mSize = 0;
  from.mCapacity = 0;
}

bool DynamicByteArray::push(const uint8_t byte)
  {
    size_t beginPos = 0;
    return push(byte, beginPos);
  }

bool DynamicByteArray::push(const uint8_t *const bytes, const size_t count)
  {
    size_t beginPos = 0;
    return push(bytes, count, beginPos);
  }

bool DynamicByteArray::push(const uint8_t *const bytes, const size_t count, size_t &beginPos)
  {
    bool bEnoughMem = true;
    if(mCapacity < (mSize + count + 1)) {
      bEnoughMem = realloc_(mSize + count + ALLOC_INCREMENT, beginPos);
    }

    if(bEnoughMem) {
      std::memcpy(&mData[mSize], bytes, count);
      mSize += count;
      mData[mSize] = '\0';
    }
    return bEnoughMem;
  }

bool DynamicByteArray::push(const uint8_t byte, size_t &beginPos)
  {
    bool bEnoughMem = true;
    if(mCapacity < (mSize + 2)) {
      bEnoughMem = realloc_(mSize + ALLOC_INCREMENT, beginPos);
    }

    if(bEnoughMem) {
      mData[mSize++] = byte;
      mData[mSize] = '\0';
    }
    return bEnoughMem;
  }

bool DynamicByteArray::set(const size_t start, const uint8_t *const bytes, const size_t count,
  const uint8_t fillChar)
  {
    bool bEnoughMem = true;
    const size_t newSize = std::max(mSize, start + count);
    if(mCapacity < (newSize + 1) /* allocate one more byte for the '\0' termination */) {
      bEnoughMem = realloc_(newSize + 32);
    }

    if(bEnoughMem) {
      if(start > mSize) {
        fill(fillChar, mSize - start);
      }

      std::memcpy(&mData[start], bytes, count);
      mSize = newSize;
      mData[mSize] = '\0';
    }
    return bEnoughMem;
  }

bool DynamicByteArray::fill(const uint8_t byte, const size_t count)
  {
    bool bEnoughMem = true;
    if(mCapacity < (mSize + count + 1)) {
      bEnoughMem = realloc_(mSize + count + 32);
    }

    if(bEnoughMem) {
      std::memset(&mData[mSize], byte, count);
      mSize += count;
      mData[mSize] = '\0';
    }
    return bEnoughMem;
  }

void DynamicByteArray::truncate(const size_t count)
  {
    if(count) {
      mSize = count;
    } else {
      clear();
    }
  }

} // namespace ZModemNonBlocking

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

#ifndef BYTEARRAY_H_
#define BYTEARRAY_H_

#include <stddef.h>
#include <stdint.h>
#include <cstring>

#include "zcommon/ZModemAssert.h"

namespace ZModemNonBlocking {

template<typename T, size_t CAPACITY> class StaticArray {
public:
  static constexpr size_t capacity() {return CAPACITY;}
  typedef T value_type;
  StaticArray() : mSize(0) {}

  bool push(const value_type& value) {
    if(mSize < CAPACITY) {
      mData[mSize++] = value;
      return true;
    }
    return false;
  }

  inline const value_type& getLast() const
    {
      ZMODEM_ASSERT(mSize > 0);
      return mData[mSize - 1];
    }

  inline void setLast(const value_type& value)
    {
      ZMODEM_ASSERT(mSize > 0);
      mData[mSize - 1] = value;
    }

  inline value_type pop() {
    ZMODEM_ASSERT(mSize > 0);
    return mData[--mSize];
  }

  void set(const value_type *const values, const size_t count)
    {
      ZMODEM_ASSERT(count <= mSize);
      std::memcpy(mData, values, count * sizeof(value_type));
      mSize = count;
    }

  value_type& operator[](size_t i) {ZMODEM_ASSERT(i < mSize); return mData[i];}
  value_type operator[](size_t i) const {ZMODEM_ASSERT(i < mSize); return mData[i];}
  value_type at(size_t i) const {ZMODEM_ASSERT(i < mSize); return mData[i];}

  const value_type* data() const {return mData;}
  size_t size() const {return mSize;}
  void clear() {mSize = 0;}

private:
  size_t mSize;
  value_type mData[CAPACITY];
};

} // namespace ZModemNonBlocking

#endif /* BYTEARRAY_H_ */

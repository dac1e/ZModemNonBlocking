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

#ifndef ZEROTERMINATEDBYTEBUFFER_H_
#define ZEROTERMINATEDBYTEBUFFER_H_

#include <stddef.h>
#include <stdint.h>
#include <cstring>

#include "zcommon/ZModemAssert.h"

namespace ZModemNonBlocking {

class IByteArray {

};

// Not all embedded platforms support std::vector. To avoid dependency on Arduino String class,
// we use our own class for a dynamic byte array. The byte array has a zero termination for
// easier conversion to a char string. The zero termination is not part the array size.
class DynamicByteArray {
  static constexpr size_t ALLOC_INCREMENT = 32;

  const DynamicByteArray& operator=(const DynamicByteArray &other) = delete;

  size_t mSize;
  size_t mCapacity;
  uint8_t *mData;
  bool realloc_(size_t size, size_t& beginPos);
  bool realloc_(size_t size);


public:
  DynamicByteArray(const DynamicByteArray &other, size_t maxLen);
  DynamicByteArray(DynamicByteArray &other, bool bMove);
  DynamicByteArray() : mSize(0), mCapacity(0), mData(nullptr){}
  DynamicByteArray(const char *const string) :
      DynamicByteArray()
    {
      fromString(string);
    }

  virtual ~DynamicByteArray();

  bool fromString(const char *string)
    {
      return set(0, reinterpret_cast<const uint8_t*>(string), strlen(string), '\0');
    }

  const char* toString() const {return reinterpret_cast<const char*>(mData);}
  const uint8_t* data() const {return mData;}

  /* The size does not include the zero termination. */
  size_t size() const {return mSize;}

  uint8_t& operator[](size_t i) {ZMODEM_ASSERT(i < mSize); return mData[i];}
  uint8_t operator[](size_t i) const {ZMODEM_ASSERT(i < mSize); return mData[i];}
  bool operator==(const char* const other) const {return std::strcmp(toString(), other) == 0;}
  void move(DynamicByteArray &other);
  /* return the number of replacements or -1 upon memory allocation failure.  */
  int32_t replace(size_t len, const char *from, const char *to);

  virtual bool push(const uint8_t *const bytes, const size_t count, size_t& beginPos);
  virtual bool push(const uint8_t byte, size_t& beginPos);

  virtual bool push(const uint8_t *const bytes, const size_t count);
  virtual bool push(const uint8_t byte);

  bool push(const char c)
    {
      return push(reinterpret_cast<const uint8_t*>(&c), 1);
    }

  bool push(const char *const s)
    {
      return push(reinterpret_cast<const uint8_t*>(s), std::strlen(s));
    }

  /* If start is greater than mSize, the gap will be filled with fillChar. */
  virtual bool set(const size_t start, const uint8_t *const bytes, const size_t count,
    const uint8_t fillChar);

  virtual void dropFront(size_t count) {if(count <= mSize) {realloc_(mSize, count);}}
  virtual bool fill(const uint8_t byte, const size_t count);
  virtual void truncate(const size_t count);
  virtual void clear();
};

} // namespace ZModemNonBlocking


#endif /* ZEROTERMINATEDBYTEBUFFER_H_ */

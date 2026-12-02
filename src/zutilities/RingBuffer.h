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

#ifndef DECODER_RINGBUFFER_H_
#define DECODER_RINGBUFFER_H_

#include <stddef.h>
#include <stdint.h>
#include <cstring>

#include "zcommon/ZModemAssert.h"

namespace ZModemNonBlocking {

/**
 * A container that encapsulates a fixed size ring buffer.
 * Elements can be pushed on the ring buffer. When the
 * size of the stack has reached the capacity, the new
 * element will be pushed and the bottom element will be
 * dropped.
 */
template<typename ELEMENT_TYPE, size_t CAPACITY>
class RingBuffer {

  inline int memcmp(const ELEMENT_TYPE* const begin, const ELEMENT_TYPE* const end, const ELEMENT_TYPE* const other) {
    const size_t length = (end - begin) * sizeof(ELEMENT_TYPE);
    return std::memcmp(begin, other, length);
  }

public:
  typedef ELEMENT_TYPE element_type;

protected:
  /** The array where data is stored. */
  element_type mData[CAPACITY];

  /** A variable to store the actual size of the array. */
  size_t mSize;

  /** The index of the bottom element of the ring buffer. */
  size_t mBegin;

  static inline size_t squashedIndex(const size_t i) {
    return (i + CAPACITY) % CAPACITY;
  }

public:
  /** Set the actual size of this ring buffer to zero. */
  inline void reset() {mSize = 0; mBegin = 0;}

  /** Default constructor */
  inline RingBuffer() : mSize(0) , mBegin(0) {}

  /** Make the capacity template argument available as
   * const expression. */
  static constexpr size_t capacity = CAPACITY;

  template<typename T>
  void init(void (*callback)(element_type&, T), T param) {
    for(size_t i = 0; i < capacity; i++) {
      callback(mData[i], param);
    }
  }

  /**
   * Return a pointer to the memory, that stores the element
   * beyond the top ring buffer element.
   */
  inline element_type* beyondTop()
    {
      const size_t index = squashedIndex(mBegin + mSize);
      return &mData[index];
    }

  /**
   * Make the beyond top ring buffer element to the top element.
   * If the ring buffer size has already reached the capacity,
   * the bottom element will be dropped.
   */
  inline void selectNext()
    {
      if(mSize < capacity) {
        ++mSize;
      } else {
        mBegin = squashedIndex(mBegin + mSize + 1);
      }
    }

  void push(const element_type &value)
    {
      element_type *const storage = beyondTop();
      *storage = value;
      selectNext();
    }

  /**
   * Return a const reference to the element at the specified index.
   * The index is validated by the assert() system function.
   */
  inline const element_type& at(const size_t index) const
    {
      ZMODEM_ASSERT(index < mSize);
      return mData[squashedIndex(mBegin + index)];
    }

  /**
   * Return a reference to the element at the specified index.
   * The index is validated by the assert() system function.
   */
  inline element_type& at(const size_t index)
    {
      ZMODEM_ASSERT(index < mSize);
      return mData[squashedIndex(mBegin + index)];
    }

  size_t size() const {return mSize;}

  bool startsWith(const ELEMENT_TYPE *const array, size_t size)
    {
      const size_t end = mBegin + size;
      const size_t overlap = end > capacity ?
          end - capacity : 0;
      if(not overlap) {
        return memcmp(&mData[mBegin], &mData[end], array) == 0;
      }

      if(memcmp(&mData[mBegin], &mData[capacity], array) == 0) {
        const size_t offset = capacity - mBegin;
        return memcmp(mData, &mData[mBegin + overlap], array + offset) == 0;
      }

      return false;
  }
};

} /* namespace ZModemNonBlocking */

#endif /* DECODER_RINGBUFFER_H_ */

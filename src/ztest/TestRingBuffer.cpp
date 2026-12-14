/*
 * TestRingBuffer.cpp
 *
 *  Created on: 04.12.2026
 *      Author: Wolfgang
 */

#include "Test.h"
#include "TestRingBuffer.h"
#include "zutilities/RingBuffer.h"

namespace ZModemNonBlocking {

TestRingBuffer::TestRingBuffer()
  {
  }

void TestRingBuffer::testRingBufferSizeSameAsKeywordSize_()
  {
    static constexpr size_t KEYWORD_SIZE = 6;
    static const char *text = "uploa\nuploa\nuloa";

    static constexpr size_t RING_BUFFER_SIZE = KEYWORD_SIZE;
    RingBuffer<char, RING_BUFFER_SIZE> ringBuffer;
    size_t i = 0;
    for(; i < KEYWORD_SIZE - 1; i++) {
      // -> uploa
      ringBuffer.push(text[i]);
    }
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> uploa\n
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == true);
    ringBuffer.push(text[i++]); // -> uploa\nup
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> ploa\nupl
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> loa\nuplo
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> oa\nuploa
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> a\nuploa\n
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> \nuploa\nu
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == true);
    ringBuffer.push(text[i++]); // -> uploa\nup
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
  }

void TestRingBuffer::testRingBufferSizeGreaterThanKeywordSize_()
  {
    static constexpr size_t KEYWORD_SIZE = 6;
    static const char *text = "uploa\nuploa\nuloa";

    static constexpr size_t RING_BUFFER_SIZE = KEYWORD_SIZE + 2;
    RingBuffer<char, RING_BUFFER_SIZE> ringBuffer;
    size_t i = 0;
    for(; i < KEYWORD_SIZE - 1; i++) {
      // -> uploa
      ringBuffer.push(text[i]);
    }
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> uploa\n
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == true);
    ringBuffer.push(text[i++]); // -> uploa\nup
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> ploa\nupl
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> loa\nuplo
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> oa\nuploa
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> a\nuploa\n
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
    ringBuffer.push(text[i++]); // -> \nuploa\nu
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == true);
    ringBuffer.push(text[i++]); // -> uploa\nup
    TS_ASSERT(ringBuffer.endsWith("uploa\n", KEYWORD_SIZE) == false);
  }

void TestRingBuffer::run()
  {
    testRingBufferSizeSameAsKeywordSize_();
    testRingBufferSizeGreaterThanKeywordSize_();
  }

} /* namespace ZModemNonBlocking */

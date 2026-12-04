/*
 * TestRingBuffer.h
 *
 *  Created on: 04.12.2026
 *      Author: Wolfgang
 */

#ifndef ZTEST_TESTRINGBUFFER_H_
#define ZTEST_TESTRINGBUFFER_H_

namespace ZModemNonBlocking {

class TestRingBuffer {
public:
  TestRingBuffer();
  static void run();

private:
  static void testRingBufferSizeGreaterThanKeywordSize();
  static void testRingBufferSizeSameAsKeywordSize();
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_TESTRINGBUFFER_H_ */

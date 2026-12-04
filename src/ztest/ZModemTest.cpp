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

#if ZMODEM_TEST

#include "ztest/Test.h"
#include "ztest/TestRingBuffer.h"
#include "ztest/TestByteDecoder.h"
#include "ztest/TestRxHeaderIntro.h"
#include "ztest/TestRxHeader.h"
#include "ztest/TestTxFrame.h"
#include "ztest/TestRxSubpacket.h"
#include "ztest/TestRxFrame.h"
#include "ztest/TestReceiver.h"
#include "ztest/TestSender.h"
#include "ztest/TestStateMachines.h"
#include "ztest/TestManagementOptions.h"

#include <Arduino.h>

using namespace ZModemNonBlocking;

#define RUN_TEST(testSuite) { \
  Stream& debugStream = getDebugStream(); \
  size_t charCount = debugStream.print("---- Running test suite "); \
  charCount += debugStream.print(#testSuite); \
  charCount += debugStream.println(" ----"); \
  ZModemTest::zdelay(charCount, USEC_DELAY_PER_CHAR); \
  testSuite::run(); \
}

//The setup function is called once at startup of the sketch
void setup()
  {
    setupTest();
    RUN_TEST(TestRingBuffer);
    RUN_TEST(TestByteDecoder);
    RUN_TEST(TestRxHeaderIntro);
    RUN_TEST(TestRxHeader);
    RUN_TEST(TestTxFrame);
    RUN_TEST(TestRxSubpacket);
    RUN_TEST(TestRxFrame);
    RUN_TEST(TestReceiver);
    RUN_TEST(TestSender);
    RUN_TEST(TestStateMachines);
    RUN_TEST(TestManagementOptions);
    closeTest();
  }

// The loop function is called in an endless loop
void loop()
  {
  }

#endif // #if ZMODEM_TEST

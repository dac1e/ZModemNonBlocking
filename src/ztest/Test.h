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

#ifndef ZTEST_TEST_H_
#define ZTEST_TEST_H_


#include <assert.h>
#include <ctime>
#include "zarduino_dependencies/arduinoSerial.h"

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif

#define TS_ASSERT assert

template<typename T>
inline void TS_ASSERT_RANGE(const T value, const T expected, const T range) {
  TS_ASSERT((value <= (expected + range)) && (value >= (expected - range)));
}

static constexpr uint32_t ZMODEM_SERIAL_BAUDRATE = 115200;

// Map ZMODEM serial
#define ZMODEM_SERIAL                   RX1_TX1
// Map debug serial
#define ZMODEM_DEBUG_SERIAL             RX2_TX2

namespace ZModemNonBlocking {

// Only need these three times for testing. Avoid dependency C/C++ gmtime() etc. functions.
static constexpr time_t TEST_UTC_FIRST_OF_JANUARY_2000 = 946684800;
static constexpr time_t TEST_UTC_2ND_OF_JANUARY_2000 = TEST_UTC_FIRST_OF_JANUARY_2000 + 24 * 60 * 60;
static constexpr time_t TEST_UTC_3RD_OF_JANUARY_2000 = TEST_UTC_FIRST_OF_JANUARY_2000 + 48 * 60 * 60;

class ZModemLogger;

inline void setupTest() {
  ZMODEM_DEBUG_SERIAL.begin(ZMODEM_DEBUG_SERIAL_BAUDRATE);
  ZMODEM_SERIAL.begin(ZMODEM_SERIAL_BAUDRATE);
}

inline void closeTest() {
  ZMODEM_DEBUG_SERIAL.println("!!! ----------- all tests done ----------- !!!");
}

inline Stream& getDebugStream() {
  return ZMODEM_DEBUG_SERIAL;
}

void logFileContents(ZModemLogger &logger, const char *const filePath);

} // namespace ZModemNonBlocking

#endif /* ZTEST_TEST_H_ */

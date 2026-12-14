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

#ifndef ZTEST_TESTTXFRAME_H_
#define ZTEST_TESTTXFRAME_H_

#include "zcommon/HeaderFormat.h"

namespace ZModemNonBlocking {

class ZStreamStub;
class ZSession;
class TxFrame;

class TestTxFrame {
  static void setPeerCapabilitiesToDefault(ZSession &zmodem);
  static void setOwnCapabilitiesToDefault(ZSession &zmodem);

  static void test_send_ZRINIT_(ZStreamStub &output, const TxFrame &txFrame, const HEADER_FORMAT hf,
    const char *function);
  static void test_sendBin16_ZRINIT_();
  static void test_sendHex16_ZRINIT_();
  static void test_sendBin32_ZRINIT_();
  static void test_sendHex16_ZRQINIT_();

public:
  static void run();
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_TESTTXFRAME_H_ */

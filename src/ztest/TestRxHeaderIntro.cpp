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

#include "ztest/TestRxHeaderIntro.h"

#include "zcommon/ZSession.h"
#include "zdecoder/RxHeaderIntro.h"
#include "ztest/Test.h"
#include "zcommon/ZModemConstants.h"

namespace ZModemNonBlocking {

class FilePosProviderStub : public IFilePosProvider {
public:
  file_pos_t getFilePos() const override {return 0;}
  void setSession(ZSession *session) override {}
};

static FilePosProviderStub filePosProviderStub;
static ZSession session(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
static RxHeaderIntro headerIntro;

void TestRxHeaderIntro::testArbitrary_()
  {
    const uint8_t arbitrary[] = {
        XON, XOFF, XON, (XON | 0x80), (XOFF | 0x80), LF, ZDLE, '0', '9', 'A', 'Z', 'a', 'z' };
    for(size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeaderIntro::EVENT event = headerIntro.onRx(arbitrary[i]);
      TS_ASSERT(event == RxHeaderIntro::NONE);
    }
  }

void TestRxHeaderIntro::testInvalidBinIntro_()
  {
    const uint8_t arbitrary[] = {
        ZPAD, 'X' };
    RxHeaderIntro::EVENT expectedEvents[] = {
        RxHeaderIntro::NONE, RxHeaderIntro::INVALID_INTRO_RECEIVED };

    for(size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeaderIntro::EVENT event = headerIntro.onRx(arbitrary[i]);
      TS_ASSERT(event == expectedEvents[i]);
    }
  }

void TestRxHeaderIntro::testInvalidBinIntro2_()
  {
    const uint8_t arbitrary[] = {
        ZPAD, ZDLE, 'X' };
    RxHeaderIntro::EVENT expectedEvents[] = {
        RxHeaderIntro::NONE, RxHeaderIntro::NONE, RxHeaderIntro::INVALID_INTRO_RECEIVED };

    for(size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeaderIntro::EVENT event = headerIntro.onRx(arbitrary[i]);
      TS_ASSERT(event == expectedEvents[i]);
    }
  }

void TestRxHeaderIntro::testValidBin16Intro_()
  {
    const uint8_t arbitrary[] = {
        ZPAD, ZDLE, ZBIN16 };
    RxHeaderIntro::EVENT expectedEvents[] = {
        RxHeaderIntro::NONE, RxHeaderIntro::NONE, RxHeaderIntro::BIN_CRC_16_RECEIVED };

    for(size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeaderIntro::EVENT event = headerIntro.onRx(arbitrary[i]);
      TS_ASSERT(event == expectedEvents[i]);
    }
  }

void TestRxHeaderIntro::testValidBin32Intro_()
  {
    const uint8_t arbitrary[] = {
        ZPAD, ZDLE, ZBIN32 };
    RxHeaderIntro::EVENT expectedEvents[] = {
        RxHeaderIntro::NONE, RxHeaderIntro::NONE, RxHeaderIntro::BIN_CRC_32_RECEIVED };

    for(size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeaderIntro::EVENT event = headerIntro.onRx(arbitrary[i]);
      TS_ASSERT(event == expectedEvents[i]);
    }
  }

void TestRxHeaderIntro::testValidHex16Intro_()
  {
    const uint8_t arbitrary[] = {
        ZPAD, ZPAD, ZDLE, ZHEX16 };
    RxHeaderIntro::EVENT expectedEvents[] = {
        RxHeaderIntro::NONE, RxHeaderIntro::NONE, RxHeaderIntro::NONE, RxHeaderIntro::HEX_CRC_16_RECEIVED };

    for(size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeaderIntro::EVENT event = headerIntro.onRx(arbitrary[i]);
      TS_ASSERT(event == expectedEvents[i]);
    }
  }

void TestRxHeaderIntro::run()
  {
    headerIntro.setSession(&session);

    testArbitrary_();
    testInvalidBinIntro_();
    testInvalidBinIntro2_();
    testValidBin16Intro_();
  testValidBin32Intro_();
  testValidHex16Intro_();
}

} /* namespace ZModemNonBlocking */

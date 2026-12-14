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

#include "ztest/TestRxHeader.h"

#include "zcommon/ZSession.h"
#include "zdecoder/RxHeader.h"
#include "ztest/Test.h"
#include "zcommon/Header.h"
#include "zcommon/ZModemConstants.h"


namespace ZModemNonBlocking {

class FilePosProviderStub : public IFilePosProvider {
public:
  file_pos_t getFilePos() const override {return 0;}
  void setSession(ZSession *session) override {}
};

static FilePosProviderStub filePosProviderStub;
static ZSession session(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
static RxHeader rxHeader;

static bool isHeaderEqual(const Header &header, const uint8_t *expected, size_t size)
  {
    if(size != header.size()) {
      return false;
    }
    for(int i = 0; i < header.size(); i++) {
      if(expected[i] != header[i]) {
        return false;
      }
    }
    return true;
  }

void TestRxHeader::testBin16_()
  {
    const uint8_t arbitrary[] = { ZRQINIT, 1, 2, 3, 4, 0x0d, 0x03 };
    RxHeader::EVENT expectedEvents[] = {
        RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE, RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::HEADER_RECEIVED };

    rxHeader.setHeaderFormat(HEADER_FORMAT::BIN16);
    Header header;
    for (size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeader::EVENT event = rxHeader.onRx(arbitrary[i], header);
      TS_ASSERT(event == expectedEvents[i]);
    }

    TS_ASSERT(isHeaderEqual(header, arbitrary, 7));
  }

void TestRxHeader::testBin32_()
  {
    const uint8_t arbitrary[] = { ZRQINIT, 1, 2, 3, 4, 0xae, 0xa5 ,0x2c ,0x33 };
    RxHeader::EVENT expectedEvents[] = {
        RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE, RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE, RxHeader::NONE, RxHeader::HEADER_RECEIVED };

    rxHeader.setHeaderFormat(HEADER_FORMAT::BIN32);
    Header header;
    for (size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeader::EVENT event = rxHeader.onRx(arbitrary[i], header);
      TS_ASSERT(event == expectedEvents[i]);
    }

    TS_ASSERT(isHeaderEqual(header, arbitrary, 9));
  }

void TestRxHeader::testHex16CrLf_()
  {
    const uint8_t arbitrary[] = {
          '0','0', // ZRQINIT
          '0','1',
          '0','2',
          '0','3',
          '0','4',

          '0','d', // Checksum hi
          '0','3', // Checksum lo

          CR, LF
    };

    RxHeader::EVENT expectedEvents[] = {
        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,

        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,

        RxHeader::NONE, RxHeader::HEADER_RECEIVED
    };

    rxHeader.setHeaderFormat(HEADER_FORMAT::HEX16);
    Header header;
    for (size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeader::EVENT event = rxHeader.onRx(arbitrary[i], header);
      TS_ASSERT(event == expectedEvents[i]);
    }

    const uint8_t expected[] = { ZRQINIT, 1, 2, 3, 4, 0x0d, 0x03 };
    TS_ASSERT(isHeaderEqual(header, expected, 7));
  }

void TestRxHeader::testHex16Lf_()
  {
    const uint8_t arbitrary[] = {
          '0','0', // ZRQINIT
          '0','1',
          '0','2',
          '0','3',
          '0','4',

          '0','d', // Checksum hi
          '0','3', // Checksum lo

          LF
    };

    RxHeader::EVENT expectedEvents[] = {
        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,

        RxHeader::NONE, RxHeader::NONE,
        RxHeader::NONE, RxHeader::NONE,

        RxHeader::HEADER_RECEIVED
    };

    rxHeader.setHeaderFormat(HEADER_FORMAT::HEX16);
    Header header;
    for (size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      const RxHeader::EVENT event = rxHeader.onRx(arbitrary[i], header);
      TS_ASSERT(event == expectedEvents[i]);
    }

    const uint8_t expected[] = { ZRQINIT, 1, 2, 3, 4, 0x0d, 0x03 };
    TS_ASSERT(isHeaderEqual(header, expected, 7));
  }

void TestRxHeader::run()
  {
    rxHeader.setSession(&session);
    testBin16_();
    testBin32_();
    testHex16CrLf_();
    testHex16Lf_();
  }

} /* namespace ZModemNonBlocking */

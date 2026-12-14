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

#include "ztest/TestRxSubpacket.h"
#include "zcommon/ZSession.h"
#include "zcrc/zcrc.h"
#include "zdecoder/RxSubPacketOrHeaderIntro.h"
#include "zencoder/ByteEncoder.h"
#include "ztest/Test.h"
#include "zcommon/Header.h"
#include "zcommon/ZModemConstants.h"

#include "zarduino_dependencies/arduinoSerial.h"

namespace ZModemNonBlocking {

void fillHeader(Header &header, const uint8_t *const data, const size_t len)
  {
    for(size_t i = 0; i < len; i++) {
      header.push(data[i]);
    }
  }

class FilePosProviderStub : public IFilePosProvider {
public:
  file_pos_t getFilePos() const override {return 0;}
  void setSession(ZSession *session) override {}
};

static FilePosProviderStub filePosProviderStub;
static ZSession session(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
static RxSubPacketOrHeaderIntro rxSubpacket;

static bool isSubpacketEqual(const SubPacket &subpacket, const uint8_t *expected, size_t size,
  size_t crcSize)
  {
    if(size + crcSize != subpacket.size()) {
      return false;
    }
    for(int i = 0; i < size; i++) {
      if(expected[i] != subpacket[i]) {
        return false;
      }
    }
    return true;
  }

void TestRxSubpacket::run()
  {
    rxSubpacket.setSession(&session);
    testBin16_();
    testBin32_();
  }

void TestRxSubpacket::testBin16_()
  {
    static const uint8_t headerData[] = {ZDATA, 0,0,0,0, /* crc: */ 0x46,0xae};
    Header header;
    header.setHeaderFormat(HEADER_FORMAT::BIN16);
    fillHeader(header, headerData, ARRAY_SIZE(headerData));

    rxSubpacket.saveHeader(header);

    const uint8_t arbitrary[] = { XON, 'H', 'e', 'l', 'l', 'o', ' ', 'w', 'o', 'r', 'l', 'd', '!', CR, LF, ZDLE, ZCRCW, 0xe2, 0xbe};
    const char* const expected = "Hello world!\r\n";

    static constexpr size_t ENCODE_START = 1;

    SubPacket subPacket;
    for (size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      if(arbitrary[i] == ZDLE) {
        rxSubpacket.onRx(arbitrary[i++], subPacket);
        rxSubpacket.onRx(arbitrary[i], subPacket);
      } else {
        if(i < ENCODE_START) {
          rxSubpacket.onRx(arbitrary[i], subPacket);
        } else {
          const ByteEncoder byteEncoder(arbitrary[i], session.isEscapeAllControlCharacters(), false);
          for(const auto& byte : byteEncoder) {
            rxSubpacket.onRx(byte, subPacket);
          }
        }
      }
    }

    TS_ASSERT(isSubpacketEqual(subPacket, reinterpret_cast<const uint8_t*>(expected), strlen(expected), CRC16_SIZE));
  }

void TestRxSubpacket::testBin32_()
  {
    static const uint8_t headerData[] = {ZDATA, 0,0,0,0, /* crc: */ 0x73,0x6d,0x10,0x43};
    Header header;
    header.setHeaderFormat(HEADER_FORMAT::BIN32);
    fillHeader(header, headerData, ARRAY_SIZE(headerData));

    rxSubpacket.saveHeader(header);

    const uint8_t arbitrary[] = { XON, 'H', 'e', 'l', 'l', 'o', ' ', 'w', 'o', 'r', 'l', 'd', '!', CR, LF, ZDLE, ZCRCW, 0xd5, 0xe3, 0x41, 0x53};
    const char* const expected = "Hello world!\r\n";

    static constexpr size_t ENCODE_START = 1;

    SubPacket subPacket;
    for (size_t i = 0; i < ARRAY_SIZE(arbitrary); i++) {
      if(arbitrary[i] == ZDLE) {
        rxSubpacket.onRx(arbitrary[i++], subPacket);
        rxSubpacket.onRx(arbitrary[i], subPacket);
      } else {
        if(i < ENCODE_START) {
          rxSubpacket.onRx(arbitrary[i], subPacket);
        } else {
          const ByteEncoder byteEncoder(arbitrary[i],  session.isEscapeAllControlCharacters(), false);
          for(const auto& byte : byteEncoder) {
            rxSubpacket.onRx(byte, subPacket);
          }
        }
      }
    }

    TS_ASSERT(isSubpacketEqual(subPacket, reinterpret_cast<const uint8_t*>(expected), strlen(expected), CRC32_SIZE));
  }

} /* namespace ZModemNonBlocking */

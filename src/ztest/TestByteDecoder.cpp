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


#include "zcommon/ZSession.h"
#include "zdecoder/ByteDecoder.h"
#include "zencoder/ByteEncoder.h"
#include "ztest/Test.h"
#include "ztest/TestByteDecoder.h"
#include "zcommon/ZModemConstants.h"

namespace ZModemNonBlocking {

class FilePosProviderStub : public IFilePosProvider {
public:
  file_pos_t getFilePos() const override {return 0;}
  void setSession(ZSession *session) override {}
};

static FilePosProviderStub filePosProviderStub;
static ZSession session(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
static ByteDecoder byteDecoder;

void TestByteDecoder::testAllCharacters_()
  {
    ByteEncoder byteEncoder;
    for(unsigned c = 0; c < 256; c++) {
      byteEncoder.encode(c, session.isEscapeAllControlCharacters(), false);
      uint8_t decoded;
      ByteEncoder::const_iterator it = byteEncoder.begin();
      ByteDecoder::EVENT event = byteDecoder.onRx(*it, decoded);
      while(event == ByteDecoder::NONE) {
        TS_ASSERT(++it != byteEncoder.end());
        event = byteDecoder.onRx(*it, decoded);
      }
      TS_ASSERT(event == ByteDecoder::BYTE_RECEIVED);
      TS_ASSERT(decoded == c);
    }
  }

void TestByteDecoder::testSpecialCharacters_()
  {
    const uint8_t characters[] = {
        ZDLE, 0x10, 0x90, 0x11, 0x91, 0x13, 0x93
        // Characters below are escaped extraordinary as done by TeraTerm
        , 0x0a, 0x8a, 0x1d, 0x9d };

    ByteEncoder byteEncoder;
    unsigned predecessor = '\0';

    for(size_t i = 0; i < ARRAY_SIZE(characters); i++) {
      byteEncoder.encode(characters[i], session.isEscapeAllControlCharacters(), false);
      TS_ASSERT(byteEncoder.length() == 2);
    }
  }

void TestByteDecoder::run()
  {
    byteDecoder.setSession(&session);

    session.getPeerCapabilities().resetESCCTL();
    testSpecialCharacters_();
    testAllCharacters_();

    session.getPeerCapabilities().setESCCTL();
    testAllCharacters_();
  }

} /* namespace ZModemNonBlocking */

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

#include "ztest/TestTxFrame.h"

#include "zcommon/ZSession.h"
#include "zencoder/TxFrame.h"
#include "ztest/ZStreamStub.h"
#include "ztest/Test.h"
#include "zcommon/ZModemConstants.h"

namespace ZModemNonBlocking {

class FilePosProviderStub : public IFilePosProvider {
public:
  file_pos_t getFilePos() const override {return 0;}
  void setSession(ZSession *session) override {}
};

void TestTxFrame::setOwnCapabilitiesToDefault(ZSession &session)
  {
    Capabilities &ownCapabilities = session.getOwnCapabilities();
    ownCapabilities.setCANFC32();
    ownCapabilities.setCANFDX();
    ownCapabilities.setCANOVIO();
  }

void TestTxFrame::setPeerCapabilitiesToDefault(ZSession &session)
  {
    Capabilities &peerCapabilities = session.getPeerCapabilities();
    peerCapabilities.setCANFC32();
    peerCapabilities.setCANFDX();
    peerCapabilities.setCANOVIO();
  }

void TestTxFrame::test_send_ZRINIT_(ZStreamStub &output, const TxFrame &txFrame,
  const HEADER_FORMAT headerFormat, const char *function)
  {
    txFrame.send_ZRINIT(headerFormat);
    output.dumpBuffer(ZMODEM_SERIAL, ": ", function);
}

void TestTxFrame::test_sendBin16_ZRINIT_()
  {
    FilePosProviderStub filePosProviderStub;
    ZSession session(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub output(session, "sender", AnsiiEscape::PREFIX_COLOR_SENDER);
    session.setTxStream(&output);
    setOwnCapabilitiesToDefault(session);
    TxFrame txFrame;
    txFrame.setSession(&session);
    test_send_ZRINIT_(output, txFrame, HEADER_FORMAT::BIN16, __FUNCTION__);

    const uint8_t expected[] = {
        ZPAD, ZDLE, ZBIN16, 0x01, 0x00, 0x00, 0x00, 0x23, 0xbe, 0x50 };
    TS_ASSERT(output.equals(expected, ARRAY_SIZE(expected)));

    output.clear();
  }

void TestTxFrame::test_sendBin32_ZRINIT_()
  {
    FilePosProviderStub filePosProviderStub;
    ZSession session(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub output(session, "sender", AnsiiEscape::PREFIX_COLOR_SENDER );
    session.setTxStream(&output);
    setOwnCapabilitiesToDefault(session);
    setPeerCapabilitiesToDefault(session);
    TxFrame txFrame;
    txFrame.setSession(&session);
    test_send_ZRINIT_(output, txFrame, HEADER_FORMAT::BIN32, __FUNCTION__);

    const uint8_t expected[] = {
        ZPAD, ZDLE, ZBIN32, 0x01, 0x00, 0x00, 0x00, 0x23, 0xa6, 0xda, 0x50, 0x20 };
    TS_ASSERT(output.equals(expected, ARRAY_SIZE(expected)));

    output.clear();
  }

void TestTxFrame::test_sendHex16_ZRINIT_()
  {
    FilePosProviderStub filePosProviderStub;
    ZSession session(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub outputStream(session, "sender", AnsiiEscape::PREFIX_COLOR_SENDER);
    session.setTxStream(&outputStream);
    setOwnCapabilitiesToDefault(session);
    TxFrame txFrame;
    txFrame.setSession(&session);
    test_send_ZRINIT_(outputStream, txFrame, HEADER_FORMAT::HEX16, __FUNCTION__);

    const uint8_t expected[] = {
        ZPAD, ZPAD, ZDLE, ZHEX16, '0', '1', '0', '0', '0', '0', '0', '0', '2', '3', 'b', 'e', '5', '0',
        0x0d, 0x0a, 0x11 };
    TS_ASSERT(outputStream.equals(expected, ARRAY_SIZE(expected)));

    outputStream.clear();
  }

void TestTxFrame::test_sendHex16_ZRQINIT_()
  {
    FilePosProviderStub filePosProviderStub;
    ZSession session(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub output(session, "sender", AnsiiEscape::PREFIX_COLOR_SENDER);
    session.setTxStream(&output);
    setOwnCapabilitiesToDefault(session);
    TxFrame txFrame;
    txFrame.setSession(&session);

    static const HEADER_FORMAT headerFormat = HEADER_FORMAT::HEX16;
    txFrame.send_ZRQINIT(headerFormat);
    output.dumpBuffer(ZMODEM_SERIAL, ": ", __FUNCTION__);

    const uint8_t expected[] = {
        ZPAD, ZPAD, ZDLE, ZHEX16, '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', '0',
        0x0d, 0x0a, 0x11 };
    TS_ASSERT(output.equals(expected, ARRAY_SIZE(expected)));

    output.clear();
  }


void TestTxFrame::run()
  {
    test_sendHex16_ZRINIT_();
    test_sendBin16_ZRINIT_();
    test_sendBin32_ZRINIT_();
    test_sendHex16_ZRQINIT_();
  }

} /* namespace ZModemNonBlocking */

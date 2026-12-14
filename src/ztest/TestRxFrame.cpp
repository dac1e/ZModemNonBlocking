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

#include "zarduino_dependencies/arduinoSerial.h"

#include "ztest/TestRxFrame.h"
#include "zcommon/ZSession.h"
#include "zdecoder/RxFrame.h"
#include "zencoder/TxFrame.h"
#include "zfilesys/RamFileHandling.h"
#include "ztest/ZStreamStub.h"
#include "zcommon/ZModemConstants.h"

namespace ZModemNonBlocking {

class FilePosProviderStub : public IFilePosProvider {
public:
  file_pos_t getFilePos() const override {return 0;}
  void setSession(ZSession *session) override {}
};

void TestRxFrame::setDefaultCapabilities_(ZSession &session) {
  Capabilities &ownCapabilities = session.getOwnCapabilities();
  ownCapabilities.setCANFC32();
  ownCapabilities.setCANFDX();
  ownCapabilities.setCANOVIO();
}

void TestRxFrame::test_ZRQINIT_()
  {
    WriteFileHandling writeFileHandlingStub(EOL_TYPE::WIN);
    FilePosProviderStub filePosProviderStub;

    ZSession senderSession(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub senderOutputStream(senderSession, "sender", AnsiiEscape::PREFIX_COLOR_SENDER);
    senderSession.setTxStream(&senderOutputStream);
    TxFrame senderTxFrame;
    senderTxFrame.setSession(&senderSession);

    senderTxFrame.send_ZRQINIT(HEADER_FORMAT::HEX16);
    senderOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__);

    ZSession receiverSession(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub receiverOutputStream(receiverSession, "receiver", AnsiiEscape::PREFIX_COLOR_RECEIVER);
    receiverSession.setTxStream(&receiverOutputStream);
    receiverSession.setRxStream(&senderOutputStream);

    RxFrame receiverRxFrame(writeFileHandlingStub);
    receiverRxFrame.setSession(&receiverSession);
    setDefaultCapabilities_(receiverSession);

    Header header;
    SubPacket subpacket;

    // Take the sender output an pass it to the receiver
    while (senderOutputStream.available()) {
      const int c = senderOutputStream.read();
      receiverRxFrame.onRx(c, header, subpacket, true);
    }

    // sender output processed.
    senderOutputStream.clear();

    // Dump the receiver response
    receiverOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__);
    receiverOutputStream.clear();

    RamFileSystem::formatFileSystem();
    return;
  }

void TestRxFrame::test_ZSINIT_()
  {
    static constexpr HEADER_FORMAT HEADERFMT = HEADER_FORMAT::HEX16;
    WriteFileHandling writeFileHandlingStub(EOL_TYPE::WIN);
    FilePosProviderStub filePosProviderStub;

    ZSession senderSession(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub senderOutputStream(senderSession, "sender", AnsiiEscape::PREFIX_COLOR_SENDER);
    senderSession.setTxStream(&senderOutputStream);
    TxFrame senderTxFrame;
    senderTxFrame.setSession(&senderSession);

    setDefaultCapabilities_(senderSession);
    senderTxFrame.send_ZSINIT(HEADERFMT);
    senderOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__);

    ZSession receiverSession(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub receiverOutputStream(receiverSession, "receiver", AnsiiEscape::PREFIX_COLOR_RECEIVER);
    receiverSession.setTxStream(&receiverOutputStream);
    receiverSession.setRxStream(&senderOutputStream);
    RxFrame receiverRxFrame(writeFileHandlingStub);
    receiverRxFrame.setSession(&receiverSession);
    setDefaultCapabilities_(receiverSession);

    Header header;
    SubPacket subpacket;

    // Take the sender output an pass it to the receiver
    while (senderOutputStream.available()) {
      const int c = senderOutputStream.read();
      receiverRxFrame.onRx(c, header, subpacket, true);
    }

    // sender output processed.
    senderOutputStream.clear();

    // Dump the receiver response
    receiverOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__);

    // Expect a ZACK response: '0', '3'.
    const uint8_t expected[] = {
        ZPAD, ZPAD, ZDLE, ZHEX16, '0', '3', '0', '0', '0', '0', '0', '0', '0', '0', 'e', 'e', 'd', '2',
        0x0d, 0x0a };
    TS_ASSERT(receiverOutputStream.equals(expected, ARRAY_SIZE(expected)));

    receiverOutputStream.clear();

    RamFileSystem::formatFileSystem();
  }

void TestRxFrame::test_ZSINIT_SUBPACKET_CRC_ERROR_()
  {
    static constexpr HEADER_FORMAT HEADERFMT = HEADER_FORMAT::HEX16;
    WriteFileHandling writeFileHandlingStub(EOL_TYPE::WIN);
    FilePosProviderStub filePosProviderStub;
    ZSession senderSession(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub senderOutputStream(senderSession, "sender", AnsiiEscape::PREFIX_COLOR_SENDER);
    senderSession.setTxStream(&senderOutputStream);
    TxFrame senderTxFrame;
    senderTxFrame.setSession(&senderSession);

    setDefaultCapabilities_(senderSession);
    senderTxFrame.send_ZSINIT(HEADERFMT);
    senderOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__);

    ZSession receiverSession(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub receiverOutputStream(receiverSession, "receiver", AnsiiEscape::PREFIX_COLOR_RECEIVER);
    receiverSession.setTxStream(&receiverOutputStream);
    receiverSession.setRxStream(&senderOutputStream);
    RxFrame receiverRxFrame(writeFileHandlingStub);
    receiverRxFrame.setSession(&receiverSession);
    setDefaultCapabilities_(receiverSession);

    Header header;
    SubPacket subpacket;

    // Take the sender output an pass it to the receiver
    while (senderOutputStream.available()) {
      if ((senderOutputStream.consumed() + crcSize(HEADERFMT)) < senderOutputStream.size()) {
        const int c = senderOutputStream.read();
        receiverRxFrame.onRx(c, header, subpacket, true);
      } else {
        // fake wrong subpacket checksum
        const int c = senderOutputStream.read();
        receiverRxFrame.onRx(0x01, header, subpacket, true); //
      }
    }

    // sender output processed.
    senderOutputStream.clear();

    // Dump the receiver response
    receiverOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__);

    // Expect a ZNAK response '0', '6'.
    const uint8_t expected[] = {
        ZPAD, ZPAD, ZDLE, ZHEX16, '0', '6', '0', '0', '0', '0', '0', '0', '0', '0', 'c', 'd', '8', '5',
        0x0d, 0x0a, 0x11 };
    TS_ASSERT(receiverOutputStream.equals(expected, ARRAY_SIZE(expected)));

    receiverOutputStream.clear();

    RamFileSystem::formatFileSystem();
  }

void TestRxFrame::test_ZSINIT_HEADER_CRC_ERROR_()
  {
    static constexpr HEADER_FORMAT HEADERFMT = HEADER_FORMAT::HEX16;
    WriteFileHandling writeFileHandlingStub(EOL_TYPE::WIN);

    FilePosProviderStub filePosProviderStub;
    ZSession senderSession(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub senderOutputStream(senderSession, "sender", AnsiiEscape::PREFIX_COLOR_SENDER);
    senderSession.setTxStream(&senderOutputStream);
    TxFrame senderTxFrame;
    senderTxFrame.setSession(&senderSession);

    setDefaultCapabilities_(senderSession);
    senderTxFrame.send_ZSINIT(HEADERFMT);
    senderOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__);

    ZSession receiverSession(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub receiverOutputStream(receiverSession, "receiver", AnsiiEscape::PREFIX_COLOR_RECEIVER);
    receiverSession.setTxStream(&receiverOutputStream);
    receiverSession.setRxStream(&senderOutputStream);
    RxFrame receiverRxFrame(writeFileHandlingStub);
    receiverRxFrame.setSession(&receiverSession);
    setDefaultCapabilities_(receiverSession);

    Header header;
    SubPacket subpacket;

    // Take the sender output an pass it to the receiver
    while (senderOutputStream.available()) {
      if (senderOutputStream.consumed() < 14 || senderOutputStream.consumed() >= 18) {
        const int c = senderOutputStream.read();
        receiverRxFrame.onRx(c, header, subpacket, true);
      } else {
        // fake wrong subpacket checksum
        const int c = senderOutputStream.read();
        receiverRxFrame.onRx('1', header, subpacket, true); //
      }
    }

    // sender output processed.
    senderOutputStream.clear();

    // Dump the receiver response
    receiverOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__);

    // Expect a ZNAK response: '0', '6'.
    const uint8_t expected[] = {
        ZPAD, ZPAD, ZDLE, ZHEX16, '0', '6', '0', '0', '0', '0', '0', '0', '0', '0', 'c', 'd', '8', '5',
        0x0d, 0x0a, 0x11 };
    TS_ASSERT(receiverOutputStream.equals(expected, ARRAY_SIZE(expected)));

    receiverOutputStream.clear();

    RamFileSystem::formatFileSystem();
  }

void TestRxFrame::run()
  {
    RamFileSystem::formatFileSystem();

    test_ZRQINIT_();
    test_ZSINIT_();
    test_ZSINIT_SUBPACKET_CRC_ERROR_();
    test_ZSINIT_HEADER_CRC_ERROR_();
  }

} /* namespace ZModemNonBlocking */

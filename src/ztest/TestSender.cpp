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

#if not NO_ZMODEM_TEST

#include "zarduino_dependencies/arduinoMillis.h"
#include "zarduino_dependencies/arduinoSerial.h"

#include "ztest/Test.h"
#include "TestSender.h"
#include "zsender/ZBatchOfFilesProvider.h"
#include "zutilities/ZModemTestDelay.h"

namespace ZModemNonBlocking {

const time_t TestSender::utcModifications[] = {
    TEST_UTC_2ND_OF_JANUARY_2000, TEST_UTC_2ND_OF_JANUARY_2000 };

const char *const TestSender::filePaths[] = {
    "Weihnachtsmann.txt",
    "Oma.txt" };

const char *const TestSender::fileContents[] = {
    "Das ist das Haus vom Nikolaus und nebenan vom Weihnachtsmann.",
    "Meine Oma faehrt im Huehnerstall Motorrad." };

const ZFileTransferOptions TestSender::mFileTransferOptions[2];

ZBatchOfFilesProvider<ARRAY_SIZE(TestSender::filePaths)> gfilesToSend;

TestSender::TestSender() :
    mWriteFileHandling(EOL_TYPE::WIN), mReceiverStub(mWriteFileHandling),
    mReceiverSession(&mReceiverStub, &ZMODEM_DEBUG_SERIAL, "receiver"),
    mReceiverOutputStream(mReceiverSession, "receiverOutput", AnsiiEscape::PREFIX_COLOR_RECEIVER),
    mReadFileHandlingStub(filePaths, utcModifications, fileContents), mSender(mReadFileHandlingStub),
    mSenderSession(&mSender, &ZMODEM_DEBUG_SERIAL, "sender"),
    mSenderOutputStream(mSenderSession, "senderOutput", AnsiiEscape::PREFIX_COLOR_SENDER)
  {
    mReceiverSession.setTxStream(&mReceiverOutputStream);
    mReceiverSession.setRxStream(&mSenderOutputStream);

    mSenderSession.setTxStream(&mSenderOutputStream);
    mSenderSession.setRxStream(&mReceiverOutputStream);
  }

void TestSender::run()
  {
    {
      TestSender instance;
      instance.setLogLevelFilter_(LOGLEVEL::DEBUG);
      ZModemTest::zdelay(instance.printLogLevels_(), USEC_DELAY_PER_CHAR);
      instance.testZRINIT_Timeout();
      instance.testZRINIT_Timeout(8);
      instance.testZRINIT_Timeout(0, 8);
      instance.testZRINIT_Timeout(8);
      instance.testZRINIT_Timeout(8, 8);
    }
    {
      TestSender instance;
      instance.setLogLevelFilter_(LOGLEVEL::DEBUG);
      ZModemTest::zdelay(instance.printLogLevels_(), USEC_DELAY_PER_CHAR);
      instance.testZFILE_Timeout();
      instance.testZFILE_Timeout(8);
      instance.testZFILE_Timeout(0, 8);
      instance.testZFILE_Timeout(8);
      instance.testZFILE_Timeout(8, 8);
    }
    {
      TestSender instance;
      instance.setLogLevelFilter_(LOGLEVEL::DEBUG);
      ZModemTest::zdelay(instance.printLogLevels_(), USEC_DELAY_PER_CHAR);
      instance.testFileTransfer(false, 0, 0);
      instance.testFileTransfer(true, 0, 0);
      instance.testFileTransfer(false, 8, 0);
      instance.testFileTransfer(true, 8, 0);
      instance.testFileTransfer(false, 0, 8);
      instance.testFileTransfer(true, 0, 8);
      instance.testFileTransfer(false, 8, 8);
      instance.testFileTransfer(true, 8, 8);
    }
  }

// Return the dumpBuffer runtime
static uint32_t processReceiver(ZReceiver &receiver, ZStreamStub &receiverOutputStream,
  ZStreamStub &senderOutputStream, const char *const function)
  {
    while(senderOutputStream.available() || (receiver.getTxFifoSize() > 0)) {
      receiver.update();
    }
    senderOutputStream.clear();
    return receiverOutputStream.dumpBuffer(ZMODEM_SERIAL, ": ", function);
  }

// Return the dumpBuffer runtime
static uint32_t processSender(ZSender &sender, ZStreamStub &senderOutputStream,
  ZStreamStub &receiverOutputStream, const char *const function)
  {
    ZSender::EVENT senderEvent = ZSender::NONE;
    while(senderEvent == ZSender::NONE) {
      senderEvent = sender.update();
    }

    while(receiverOutputStream.available() || (sender.getTxFifoSize() > 0)) {
      senderEvent = sender.update();
    }

    receiverOutputStream.clear();
    return senderOutputStream.dumpBuffer(ZMODEM_SERIAL, ": ", function);
  }

void TestSender::assertFiles_()
  {
    ReadFileHandling readFileHandling;
    for(size_t i = 0; i < mReadFileHandlingStub.mFileCount; i++) {
      const char* const filePath = mReadFileHandlingStub.mFilePaths[i];
      const file_handle_t handle = readFileHandling.open(filePath);
      const file_pos_t len = readFileHandling.getSize(filePath);
      const char* const fileCont = mReadFileHandlingStub.mFileContents[i];
      TS_ASSERT(len == std::strlen(fileCont));
      uint8_t *const buffer = new uint8_t[len];
      readFileHandling.readBytes(handle, 0, buffer, len);
      const int cmp = std::memcmp(buffer, fileCont, len);
      TS_ASSERT(cmp == 0);
      delete[] buffer;
    }
  }

void TestSender::prepare_(bool bElicitZack)
  {
    RamFileSystem::formatFileSystem();
    mReceiverSession.getOwnCapabilities().setFileBufferSize(bElicitZack ?
        32 : 0);
    gfilesToSend.clear();
    ReadFileHandling readFileHandling;
    for(size_t i = 0; i < ARRAY_SIZE(filePaths); i++) {
      // assert that files do not exist on the file system where the receiver will store them.
      TS_ASSERT(readFileHandling.open(filePaths[i]) == 0);
      gfilesToSend.push(filePaths[i], mFileTransferOptions[i]);
    }
  }

void TestSender::testFileTransfer(bool bWithFileBufferLimitation, const size_t maxTxBytesToProcess,
  const size_t maxRxBytesToProcess)
  {
    prepare_(bWithFileBufferLimitation);

    mSenderSession.setMaxTxBytesToProcessOnUpdate(maxTxBytesToProcess);
    mSenderSession.setMaxRxBytesToProcessOnUpdate(maxRxBytesToProcess);

    mReceiverSession.setMaxTxBytesToProcessOnUpdate(maxTxBytesToProcess);
    mReceiverSession.setMaxRxBytesToProcessOnUpdate(maxRxBytesToProcess);

    mSender.sendFiles(gfilesToSend);

    processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);
    processReceiver(mReceiverStub, mReceiverOutputStream, mSenderOutputStream, __FUNCTION__);
    processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);
    processReceiver(mReceiverStub, mReceiverOutputStream, mSenderOutputStream, __FUNCTION__);
    processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);

    if (bWithFileBufferLimitation) { // ZACK for first chunk of first file
      processReceiver(mReceiverStub, mReceiverOutputStream, mSenderOutputStream, __FUNCTION__);
      processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);
    }

    processReceiver(mReceiverStub, mReceiverOutputStream, mSenderOutputStream, __FUNCTION__);
    processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);
    processReceiver(mReceiverStub, mReceiverOutputStream, mSenderOutputStream, __FUNCTION__);
    processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);

    if (bWithFileBufferLimitation) { // ZACK for first chunk of second file
      processReceiver(mReceiverStub, mReceiverOutputStream, mSenderOutputStream, __FUNCTION__);
      processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);
    }

    processReceiver(mReceiverStub, mReceiverOutputStream, mSenderOutputStream, __FUNCTION__);
    processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);
    processReceiver(mReceiverStub, mReceiverOutputStream, mSenderOutputStream, __FUNCTION__);
    processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);
    mReceiverOutputStream.dumpBuffer(ZMODEM_SERIAL, ": ", __FUNCTION__);

    assertFiles_();
  }

void TestSender::testZFILE_Timeout(const size_t maxTxBytesToProcess, const size_t maxRxBytesToProcess)
  {
    prepare_(false);

    mSenderSession.setMaxTxBytesToProcessOnUpdate(maxTxBytesToProcess);
    mSenderSession.setMaxRxBytesToProcessOnUpdate(maxRxBytesToProcess);

    mReceiverSession.setMaxTxBytesToProcessOnUpdate(maxTxBytesToProcess);
    mReceiverSession.setMaxRxBytesToProcessOnUpdate(maxRxBytesToProcess);

    mSender.set_ZFILE_RepeatPeriod(500 /* millisec */); // Speed up test.
    mSender.sendFiles(gfilesToSend);


    processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);
    processReceiver(mReceiverStub, mReceiverOutputStream, mSenderOutputStream, __FUNCTION__);

      const uint32_t testStart = millis()
          + processSender(mSender, mSenderOutputStream, mReceiverOutputStream, __FUNCTION__);

    ZSender::EVENT senderEvent = ZSender::NONE;

    {
      while (senderEvent == ZSender::NONE) {
        senderEvent = mSender.update();
      }
      while (mReceiverOutputStream.available() || (mSender.getTxFifoSize() > 0)) {
        mSender.update();
      }
    }

    const uint32_t testDuration = millis() - testStart;
    mSenderOutputStream.dumpBuffer(ZMODEM_SERIAL, ": ", __FUNCTION__);

    TS_ASSERT_RANGE(testDuration, 3000ul, 1000ul);
    TS_ASSERT(senderEvent == ZSender::SESSION_ABORTED_BY_RETRY_COUNTER);

    const uint8_t expected[] ={
        0x2a, 0x2a, 0x18, 'B' , '0', '4', '0', '0',  '0', '0', '0', '0', '0', '0', '8', '9', '0', '6', 0x0d, 0x0a, 0x11,
          'W', 'e', 'i', 'h', 'n', 'a', 'c', 'h', 't', 's', 'm', 'a', 'n', 'n', '.', 't', 'x', 't', '\0', '6', '1', ' ', '7', '0', '3', '3', '5', '1', '2', '4', '0', '0', ' ', '0', ' ', '2', ' ', '1', '0', '3', ' ', '\0', ZDLE, 0x6b, 0x6c, 0xea,
        0x2a, 0x2a, 0x18, 'B' , '0', '4', '0', '0',  '0', '0', '0', '0', '0', '0', '8', '9', '0', '6', 0x0d, 0x0a, 0x11,
          'W', 'e', 'i', 'h', 'n', 'a', 'c', 'h', 't', 's', 'm', 'a', 'n', 'n', '.', 't', 'x', 't', '\0', '6', '1', ' ', '7', '0', '3', '3', '5', '1', '2', '4', '0', '0', ' ', '0', ' ', '2', ' ', '1', '0', '3', ' ', '\0', ZDLE, 0x6b, 0x6c, 0xea,
        0x2a, 0x2a, 0x18, 'B' , '0', '4', '0', '0',  '0', '0', '0', '0', '0', '0', '8', '9', '0', '6', 0x0d, 0x0a, 0x11,
          'W', 'e', 'i', 'h', 'n', 'a', 'c', 'h', 't', 's', 'm', 'a', 'n', 'n', '.', 't', 'x', 't', '\0', '6', '1', ' ', '7', '0', '3', '3', '5', '1', '2', '4', '0', '0', ' ', '0', ' ', '2', ' ', '1', '0', '3', ' ', '\0', ZDLE, 0x6b, 0x6c, 0xea,
        0x2a, 0x2a, 0x18, 'B' , '0', '4', '0', '0',  '0', '0', '0', '0', '0', '0', '8', '9', '0', '6', 0x0d, 0x0a, 0x11,
          'W', 'e', 'i', 'h', 'n', 'a', 'c', 'h', 't', 's', 'm', 'a', 'n', 'n', '.', 't', 'x', 't', '\0', '6', '1', ' ', '7', '0', '3', '3', '5', '1', '2', '4', '0', '0', ' ', '0', ' ', '2', ' ', '1', '0', '3', ' ', '\0', ZDLE, 0x6b, 0x6c, 0xea,
        0x2a, 0x2a, 0x18, 'B' , '0', '4', '0', '0',  '0', '0', '0', '0', '0', '0', '8', '9', '0', '6', 0x0d, 0x0a, 0x11,
          'W', 'e', 'i', 'h', 'n', 'a', 'c', 'h', 't', 's', 'm', 'a', 'n', 'n', '.', 't', 'x', 't', '\0', '6', '1', ' ', '7', '0', '3', '3', '5', '1', '2', '4', '0', '0', ' ', '0', ' ', '2', ' ', '1', '0', '3', ' ', '\0', ZDLE, 0x6b, 0x6c, 0xea,
        0x2a, 0x2a, 0x18, 'B' , '0', '4', '0', '0',  '0', '0', '0', '0', '0', '0', '8', '9', '0', '6', 0x0d, 0x0a, 0x11,
          'W', 'e', 'i', 'h', 'n', 'a', 'c', 'h', 't', 's', 'm', 'a', 'n', 'n', '.', 't', 'x', 't', '\0', '6', '1', ' ', '7', '0', '3', '3', '5', '1', '2', '4', '0', '0', ' ', '0', ' ', '2', ' ', '1', '0', '3', ' ', '\0', ZDLE, 0x6b, 0x6c, 0xea,
        CAN , CAN , CAN , CAN , CAN , CAN , CAN , CAN , 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08
    };

    TS_ASSERT(mSenderOutputStream.equals(expected, ARRAY_SIZE(expected)));
    mSenderOutputStream.clear();
  }

size_t TestSender::printLogLevels_()
  {
    return mReceiverSession.getLogger().printLogLevelFilter()
        + mSenderSession.getLogger().printLogLevelFilter();
  }

void TestSender::setLogLevelFilter_(const LOGLEVEL logLevel)
  {
    mReceiverSession.getLogger().setLogLevelFilter(logLevel);
    mSenderSession.getLogger().setLogLevelFilter(logLevel);
  }

void TestSender::testZRINIT_Timeout(const size_t maxTxBytesToProcess, const size_t maxRxBytesToProcess)
  {
    prepare_(false);

    mSenderSession.setMaxTxBytesToProcessOnUpdate(maxTxBytesToProcess);
    mSenderSession.setMaxRxBytesToProcessOnUpdate(maxRxBytesToProcess);

    mReceiverSession.setMaxTxBytesToProcessOnUpdate(maxTxBytesToProcess);
    mReceiverSession.setMaxRxBytesToProcessOnUpdate(maxRxBytesToProcess);

    mSender.set_ZRQINIT_RepeatPeriod(500 /* millisec */); // Speed up test.
    mSender.sendFiles(gfilesToSend);
    ZSender::EVENT senderEvent = ZSender::NONE;


    while (senderEvent == ZSender::NONE) {
      senderEvent = mSender.update();
    }
    TS_ASSERT(senderEvent == ZSender::INITIATED_ZRQINIT);

    senderEvent = ZSender::NONE;

    const uint32_t testStart = millis();
    {
      while (senderEvent == ZSender::NONE) {
        senderEvent = mSender.update();
      }
      while (mReceiverOutputStream.available() || (mSender.getTxFifoSize() > 0)) {
        mSender.update();
      }
    }

    const uint32_t testDuration = millis() - testStart;
    mSenderOutputStream.dumpBuffer(ZMODEM_SERIAL, ": ", __FUNCTION__);

    TS_ASSERT_RANGE(testDuration, 3000ul, 1000ul);
    TS_ASSERT(senderEvent == ZSender::SESSION_ABORTED_BY_RETRY_COUNTER);

    const uint8_t expected[] ={
        0x2a, 0x2a, 0x18, 'B' , '0', '0', '0', '0',  '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', 0x0d, 0x0a, 0x11,
        0x2a, 0x2a, 0x18, 'B' , '0', '0', '0', '0',  '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', 0x0d, 0x0a, 0x11,
        0x2a, 0x2a, 0x18, 'B' , '0', '0', '0', '0',  '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', 0x0d, 0x0a, 0x11,
        0x2a, 0x2a, 0x18, 'B' , '0', '0', '0', '0',  '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', 0x0d, 0x0a, 0x11,
        0x2a, 0x2a, 0x18, 'B' , '0', '0', '0', '0',  '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', 0x0d, 0x0a, 0x11,
        0x2a, 0x2a, 0x18, 'B' , '0', '0', '0', '0',  '0', '0', '0', '0', '0', '0', '0', '0', '0', '0', 0x0d, 0x0a, 0x11,
        CAN , CAN , CAN , CAN , CAN , CAN , CAN , CAN , 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08
    };

    TS_ASSERT(mSenderOutputStream.equals(expected, ARRAY_SIZE(expected)));
    mSenderOutputStream.clear();
  }
} /* namespace ZModemNonBlocking */

#endif // #if not NO_ZMODEM_TEST

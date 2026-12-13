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
#include "TestStateMachines.h"
#include "zsender/ZBatchOfFilesProvider.h"
#include "zutilities/ZModemTestDelay.h"
#include "zlog/ZModemLogSources.h"
#include "zutilities/AnsiiEscape.h"
#include "ztest/SendFunctionProviderStub.h"

namespace ZModemNonBlocking {

const time_t TestStateMachines::utcModifications[] = {
    TEST_UTC_2ND_OF_JANUARY_2000, TEST_UTC_2ND_OF_JANUARY_2000 };

const char *const TestStateMachines::filePaths[] = {
    "Weihnachtsmann.txt",
    "Oma.txt" };

const char *const TestStateMachines::fileContents[] = {
    "Das\r\nist das\r\nHaus vom\r\nNikolaus und nebenan vom Weihnachtsmann.",
    "Meine Oma faehrt im Huehnerstall Motorrad." };

const char *const TestStateMachines::fileContentsUnx[] = {
    "Das\nist das\nHaus vom\nNikolaus und nebenan vom Weihnachtsmann.",
    "Meine Oma faehrt im Huehnerstall Motorrad." };

const ZFileTransferOptions TestStateMachines::mFileTransferOptions[2];

static ZBatchOfFilesProvider<ARRAY_SIZE(TestStateMachines::filePaths)> gfilesToSend;

TestStateMachines::TestStateMachines() : mWriteFileHandling(EOL_TYPE::WIN),
    mReceiverStub(mWriteFileHandling), mReceiverSession(&mReceiverStub, &ZMODEM_DEBUG_SERIAL, "receiver"),
    mReceiverOutputStream(mReceiverSession, "receiverOutput", AnsiiEscape::PREFIX_COLOR_RECEIVER),
    mReadFileHandlingStub(filePaths, utcModifications, fileContents),
    mSenderStub(mReadFileHandlingStub), mSenderSession(&mSenderStub, &ZMODEM_DEBUG_SERIAL, "sender"),
    mSenderOutputStream(mSenderSession, "senderOutput", AnsiiEscape::PREFIX_COLOR_SENDER) {

  mReceiverSession.setTxStream(&mReceiverOutputStream);
  mReceiverSession.setRxStream(&mSenderOutputStream);

  mSenderSession.setTxStream(&mSenderOutputStream);
  mSenderSession.setRxStream(&mReceiverOutputStream);
}

void TestStateMachines::testSubpacketDrop(const uint16_t chunkSize, const uint16_t windowSize,
  const size_t maxTxBytesToProcess, const size_t maxRxBytesToProcess)
  {
    bool bOk = mSenderStub.setZDataChunkSize(chunkSize); // set chunk size
    ZMODEM_ASSERT(bOk);

    mSenderStub.setZDataWindowSize(); // set window size to default
    mReceiverStub.dropSubpacket(2);
    testFileTransfer(mFileTransferOptions, mReadFileHandlingStub, false, 0, 0, 1024);

    mSenderStub.setZDataWindowSize(windowSize); // set window size
    mReceiverStub.dropSubpacket(4);
    testFileTransfer(mFileTransferOptions, mReadFileHandlingStub, false, 0, 0, 1024);


    mSenderStub.setZDataWindowSize(); // set window size to default
    mReceiverSession.getOwnCapabilities().setFileBufferSize(windowSize); // set file buffer size
    mReceiverStub.dropSubpacket(4);
    testFileTransfer(mFileTransferOptions, mReadFileHandlingStub, false, 0, 0, 1024);
    mReceiverSession.getOwnCapabilities().setFileBufferSize(); // reset file buffer size to default

    mSenderStub.setZDataChunkSize(); // reset chunk size
  }

void TestStateMachines::testZRPOS(const ZFileTransferOptions (&fileTransferOptions)[2], const ReadFileHandlingStub &reference, const uint16_t chunkSize,
  const uint16_t windowSize, const size_t zackNumber)
  {
    bool bOk = mSenderStub.setZDataChunkSize(chunkSize); // set chunk size
    ZMODEM_ASSERT(bOk);

    mSenderStub.setZDataWindowSize(windowSize); // set window size
    mSenderStub.filePosErrorUponZack(zackNumber);
    testFileTransfer(fileTransferOptions, reference, false, 0, 0, 1024);

    mSenderStub.setZDataWindowSize(); // reset window size
    mSenderStub.setZDataChunkSize(); // reset chunk size
  }

void TestStateMachines::testWrongReceiverCrc(const uint16_t chunkSize, const uint16_t windowSize)
  {
    bool bOk = mSenderStub.setZDataChunkSize(chunkSize); // set chunk size
    ZMODEM_ASSERT(bOk);

    mSenderStub.setZDataWindowSize(windowSize); // set window size


    testFileTransfer(mFileTransferOptions, mReadFileHandlingStub, false, 0, 0, 1024);

    SendFunctionProviderStub::instance.clearAllCrcModifications();

    mSenderStub.setZDataWindowSize(); // reset window size
    mSenderStub.setZDataChunkSize(); // reset chunk size
  }

void TestStateMachines::run()
  {
    {
      TestStateMachines instance;
      instance.setLogLevelFilter(LOGLEVEL::DEBUG);
      instance.printLogLevels();

      // Enlarge repeat periods, since dumping streams causes timeout.
      instance.mReceiverStub.set_ZRINIT_RepeatPeriod(60000);
      instance.mReceiverStub.set_ZRPOS_RepeatPeriod(60000);

      instance.setReceiverLogSourceFilter(LOGSRC_RECEIVER | LOGSRC_RX_FRAME);
      instance.setSenderLogSourceFilter(LOGSRC_SENDER);

      instance.testFileTransfer(mFileTransferOptions, instance.mReadFileHandlingStub, false, 0, 0, 128);
      instance.testFileTransfer(mFileTransferOptions, instance.mReadFileHandlingStub, true, 0, 0, 128);
      instance.testFileTransfer(mFileTransferOptions, instance.mReadFileHandlingStub, false, 8, 0, 128);
      instance.testFileTransfer(mFileTransferOptions, instance.mReadFileHandlingStub, true, 8, 0, 128);
      instance.testFileTransfer(mFileTransferOptions, instance.mReadFileHandlingStub, false, 0, 8, 128);
      instance.testFileTransfer(mFileTransferOptions, instance.mReadFileHandlingStub, true, 0, 8, 128);
      instance.testFileTransfer(mFileTransferOptions, instance.mReadFileHandlingStub, false, 8, 8, 128);
      instance.testFileTransfer(mFileTransferOptions, instance.mReadFileHandlingStub, true, 8, 8, 128);
    }
    {
      TestStateMachines instance;
      instance.setLogLevelFilter(LOGLEVEL::DEBUG);

      instance.setReceiverLogSourceFilter(LOGSRC_RECEIVER | LOGSRC_RX_FRAME);
      instance.setSenderLogSourceFilter(LOGSRC_SENDER);
      ZModemTest::zdelay(instance.printLogLevels(), USEC_DELAY_PER_CHAR);

      // file pos error on the first ZACK, which is the 3rd chunk
      instance.testZRPOS(mFileTransferOptions, instance.mReadFileHandlingStub, 8, 3 * 8 /* window size */,
        1 /* first ZACK */);

      // file pos error on the second ZACK, which is the 4th chunk
      // Perform CNL conversion.
      ZFileTransferOptions fileTransferOptions[2];
      fileTransferOptions[0].mZF0_ConversionOptions.set(CONVERSION_OPTIONS::ZCNL);
      fileTransferOptions[1].mZF0_ConversionOptions.set(CONVERSION_OPTIONS::ZCNL);

      instance.mReadFileHandlingStub.setFileContents(fileContentsUnx);
      instance.testZRPOS(fileTransferOptions,
        ReadFileHandlingStub(filePaths, utcModifications, fileContents), 8, 2 * 8 /* window size */,
        2 /* first ZACK */);
    }

    {
      TestStateMachines instance;
      instance.setLogLevelFilter(LOGLEVEL::DEBUG);

      instance.setReceiverLogSourceFilter(LOGSRC_RECEIVER | LOGSRC_RX_FRAME);
      instance.setSenderLogSourceFilter(LOGSRC_SENDER);
      ZModemTest::zdelay(instance.printLogLevels(), USEC_DELAY_PER_CHAR);

      instance.testSubpacketDrop(10, 3 * 10, 0, 0);
      instance.testSubpacketDrop(13, 3 * 13, 0, 0);
      instance.testSubpacketDrop(10, 3 * 10, 8, 0);
      instance.testSubpacketDrop(13, 3 * 13, 0, 8);
      instance.testSubpacketDrop(10, 3 * 10, 8, 8);
    }

    {
      TestStateMachines instance;
      instance.setLogLevelFilter(LOGLEVEL::DEBUG);

      instance.setReceiverLogSourceFilter(LOGSRC_RECEIVER | LOGSRC_RX_FRAME);
      instance.setSenderLogSourceFilter(LOGSRC_SENDER | LOGSRC_RX_FRAME);
      ZModemTest::zdelay(instance.printLogLevels(), USEC_DELAY_PER_CHAR);

      // Change repeat period to 1 second for faster test execution
      instance.mSenderStub.set_ZRQINIT_RepeatPeriod(1000);
      instance.mSenderStub.set_ZFILE_RepeatPeriod(3000);
      instance.mSenderStub.set_ZEOF_RepeatPeriod(3000);

      // Switch to stub function provider
      instance.stubZReceiverSendFunctionProvider(&SendFunctionProviderStub::instance);

      // Configure stub function
      SendFunctionProviderStub::instance.enableHeaderCrcModification(FRAME_TYPE::ZRINIT, 2);
      SendFunctionProviderStub::instance.enableHeaderCrcModification(FRAME_TYPE::ZRPOS, 2);
      SendFunctionProviderStub::instance.enableHeaderCrcModification(FRAME_TYPE::ZACK, 2);
//    SendFunctionProviderStub::instance.enableHeaderCrcModification(FRAME_TYPE::ZFIN, 2);
      instance.testWrongReceiverCrc(10, 3 * 10);
      SendFunctionProviderStub::instance.clearAllCrcModifications();

      // Restore original function provider
      instance.unstubZReceiverSendFunctionProvider();

      instance.mSenderStub.set_ZEOF_RepeatPeriod(ZSender::ZEOF_REPEAT_PERIOD_DEFAULT);
      instance.mSenderStub.set_ZFILE_RepeatPeriod(ZSender::ZFILE_REPEAT_PERIOD_DEFAULT);
      instance.mSenderStub.set_ZRQINIT_RepeatPeriod(ZSender::ZRQINIT_REPEAT_PERIOD_DEFAULT);
    }
  }

void TestStateMachines::assertFiles(const ReadFileHandlingStub& reference)
  {
    ReadFileHandling readFileHandling;
    for(size_t i = 0; i < reference.mFileCount; i++) {
      const char* const filePath = reference.mFilePaths[i];

      ZModemLogger& logger = mReceiverSession.getLogger();
      logFileContents(logger, filePath);

      // assert modification time
      TS_ASSERT(readFileHandling.getLastModified(filePath) == reference.mModificationTimes[i]);

      // assert file contents
      const file_handle_t handle = readFileHandling.open(filePath);
      const file_pos_t len = readFileHandling.getSize(filePath);
      const char* const fileCont = reference.mFileContents[i];
      TS_ASSERT(len == std::strlen(fileCont));
      uint8_t *const buffer = new uint8_t[len];
      readFileHandling.readBytes(handle, 0, buffer, len);
      const int cmp = std::memcmp(buffer, fileCont, len);
      TS_ASSERT(cmp == 0);
      delete[] buffer;
    }
  }

void TestStateMachines::prepare(const ZFileTransferOptions (&fileTransferOptions)[2], bool bWithFileBufferLimitation)
  {
    RamFileSystem::formatFileSystem();
    mReceiverSession.getOwnCapabilities().setFileBufferSize(bWithFileBufferLimitation ?
        32 : 0);
    gfilesToSend.clear();
    ReadFileHandling readFileHandling;
    for(size_t i = 0; i < ARRAY_SIZE(filePaths); i++) {
      // assert that files do not exist.
      TS_ASSERT(readFileHandling.open(filePaths[i]) == 0);
      gfilesToSend.push(filePaths[i], fileTransferOptions[i]);
    }
  }

void TestStateMachines::testFileTransfer(const ZFileTransferOptions (&fileTransferOptions)[2],
  const ReadFileHandlingStub &reference, bool bWithFileBufferLimitation, const size_t maxTxBytesToProcess,
  const size_t maxRxBytesToProcess, size_t maxLoops)
  {
    prepare(fileTransferOptions, bWithFileBufferLimitation);

    mSenderSession.setMaxTxBytesToProcessOnUpdate(maxTxBytesToProcess);
    mSenderSession.setMaxRxBytesToProcessOnUpdate(maxRxBytesToProcess);

    mReceiverSession.setMaxTxBytesToProcessOnUpdate(maxTxBytesToProcess);
    mReceiverSession.setMaxRxBytesToProcessOnUpdate(maxRxBytesToProcess);

    ZModemTest::zdelay(printSenderZDataWindowSize(), USEC_DELAY_PER_CHAR);
    ZModemTest::zdelay(printSenderZDataChunkSize(), USEC_DELAY_PER_CHAR);
    ZModemTest::zdelay(printReceiverFileBufferSize(), USEC_DELAY_PER_CHAR);

    mSenderStub.sendFiles(gfilesToSend);

    ZReceiver::EVENT receiverEvent = ZReceiver::NONE;
    size_t i = 0;
    for(; i < maxLoops; i++) {

      mReceiverOutputStream.dumpBuffer(ZMODEM_SERIAL, " before snd update: ", nullptr, true);
      mSenderStub.update();
      mReceiverOutputStream.dumpBuffer(ZMODEM_SERIAL, " after snd update: ", nullptr, true);

      mSenderOutputStream.dumpBuffer(ZMODEM_SERIAL, " before rec update: ", nullptr, true);
      receiverEvent = mReceiverStub.update();
      mSenderOutputStream.dumpBuffer(ZMODEM_SERIAL, " after rec update: ", nullptr, true);

      if(receiverEvent == ZReceiver::SESSION_ABORTED) {
        TS_ASSERT(false);
        break;
      }

      if(receiverEvent == ZReceiver::SESSION_FINISHED) {
        // Send receiver's ZFIN response.
        while(mReceiverSession.updateTxFifo()) {
          mSenderStub.update();
        }

        // Let the sender receover the ZFIN response.
        while(mReceiverOutputStream.size() > mReceiverOutputStream.consumed()) {
          mSenderStub.update();
        }

        // Let the sender issue the OO sequence.
        while(mSenderSession.updateTxFifo());

        assertFiles(reference);
        break;
      }
    }

    // Consume "OO" sequence from sender
    while(mSenderOutputStream.size() > mSenderOutputStream.consumed()) {
      receiverEvent = mReceiverStub.update();
      mSenderOutputStream.dumpBuffer(ZMODEM_SERIAL, " after rec update: ", nullptr, true);
    }

    // Consume ZFIN sequence from receiver
    while(mReceiverOutputStream.size() > mReceiverOutputStream.consumed()) {
      mSenderStub.update();
      mReceiverOutputStream.dumpBuffer(ZMODEM_SERIAL, " after snd update: ", nullptr, true);
    }

    // There shouldn't be anything pending from sender.
    ZMODEM_ASSERT(mSenderOutputStream.size() <= mSenderOutputStream.consumed());

    TS_ASSERT(i < maxLoops);
  }

} /* namespace ZModemNonBlocking */

#endif // #if not NO_ZMODEM_TEST

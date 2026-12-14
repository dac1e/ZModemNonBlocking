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
#include "ztest/TestManagementOptions.h"
#include "zsender/ZBatchOfFilesProvider.h"
#include "zutilities/ZModemTestDelay.h"
#include "zlog/ZModemLogSources.h"
#include "zutilities/AnsiiEscape.h"
#include "ztest/SendFunctionProviderStub.h"

#define DUMP_STREAM_BUFFER false


#if defined SERIAL_BUFFER_SIZE
    // On some Arduinos, a SERIAL_BUFFER_SIZE macro is defined.
#define RX_BUFFER_LIMIT SERIAL_BUFFER_SIZE
#else
  // Define an own limit. Must be small enough to avoid
  // ZMODEM_SERIAL receive buffer overflow could happen.
  #define RX_BUFFER_LIMIT 128
#endif

namespace ZModemNonBlocking {

const time_t TestManagementOptions::utcModifications_rr[] = {
    TEST_UTC_2ND_OF_JANUARY_2000 /* reference */, TEST_UTC_2ND_OF_JANUARY_2000 /* reference */
};

const time_t TestManagementOptions::utcModifications_nn[] = {
    TEST_UTC_3RD_OF_JANUARY_2000 /* newer */    , TEST_UTC_3RD_OF_JANUARY_2000 /* newer */
};

const time_t TestManagementOptions::utcModifications_no[] = {
    TEST_UTC_3RD_OF_JANUARY_2000 /* newer */    , TEST_UTC_FIRST_OF_JANUARY_2000 /* older */
};

const time_t TestManagementOptions::utcModifications_nr[] = {
    TEST_UTC_3RD_OF_JANUARY_2000 /* newer */    , TEST_UTC_2ND_OF_JANUARY_2000 /* reference */
};

const time_t TestManagementOptions::utcModifications_or[] = {
    TEST_UTC_FIRST_OF_JANUARY_2000/* older */    , TEST_UTC_2ND_OF_JANUARY_2000 /* reference */
};


const char *const TestManagementOptions::filePaths[] = {
    "Weihnachtsmann.txt",
    "Oma.txt" };

const char *const TestManagementOptions::fileContents11[] = {
    "Das ist das Haus vom Nikolaus und nebenan vom Weihnachtsmann.",
    "Meine Oma faehrt im Huehnerstall Motorrad." };

const char *const TestManagementOptions::fileContents12[] = {
    "Das ist das Haus vom Nikolaus und nebenan vom Weihnachtsmann.",
    "Meine Oma% faehrt im Huehnerstall* Motorrad#." };

const char *const TestManagementOptions::fileContents21[] = {
    "Das ist das Haus2 vom Nikolaus$ und nebenan vom Weihnachtsmann&.",
    "Meine Oma faehrt im Huehnerstall Motorrad." };

const char *const TestManagementOptions::fileContents22[] = {
    "Das ist das Haus2 vom Nikolaus$ und nebenan vom Weihnachtsmann&.",
    "Meine Oma% faehrt im Huehnerstall* Motorrad#." };

const char *const TestManagementOptions::fileContents2211[] = {
    "Das ist das Haus2 vom Nikolaus$ und nebenan vom Weihnachtsmann&.Das ist das Haus vom Nikolaus und nebenan vom Weihnachtsmann.",
    "Meine Oma% faehrt im Huehnerstall* Motorrad#.Meine Oma faehrt im Huehnerstall Motorrad." };

static ZBatchOfFilesProvider<ARRAY_SIZE(TestManagementOptions::filePaths)> gfilesToSend;

TestManagementOptions::TestManagementOptions() :
    mWriteFileHandling(EOL_TYPE::WIN), mReceiverStub(mWriteFileHandling),
    mReceiverSession(&mReceiverStub, &ZMODEM_DEBUG_SERIAL, "receiver"),
    mReceiverOutputStream(mReceiverSession, "receiverOutput", AnsiiEscape::PREFIX_COLOR_RECEIVER),
    mReadFileHandlingStub(filePaths, utcModifications_rr, fileContents11),
    mSenderStub(mReadFileHandlingStub), mSenderSession(&mSenderStub, &ZMODEM_DEBUG_SERIAL, "sender"),
    mSenderOutputStream(mSenderSession, "senderOutput", AnsiiEscape::PREFIX_COLOR_SENDER)
  {

    mReceiverSession.setTxStream(&mReceiverOutputStream);
    mReceiverSession.setRxStream(&mSenderOutputStream);

    mSenderSession.setTxStream(&mSenderOutputStream);
    mSenderSession.setRxStream(&mReceiverOutputStream);
  }

void TestManagementOptions::assertFiles_(const ReadFileHandlingStub& reference)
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

void TestManagementOptions::prepare_(const ZFileTransferOptions (&fileTransferOptions)[2])
  {
    gfilesToSend.clear();
    for(size_t i = 0; i < ARRAY_SIZE(filePaths); i++) {
      gfilesToSend.push(filePaths[i], fileTransferOptions[i]);
    }
  }

void TestManagementOptions::testFileTransfer_(const ZFileTransferOptions (&fileTransferOptions)[2],
  const ReadFileHandlingStub &expected)
  {
    prepare_(fileTransferOptions);

    ZModemTest::zdelay(printSenderZDataWindowSize_(), USEC_DELAY_PER_CHAR);
    ZModemTest::zdelay(printSenderZDataChunkSize_(), USEC_DELAY_PER_CHAR);
    ZModemTest::zdelay(printReceiverFileBufferSize_(), USEC_DELAY_PER_CHAR);

    mSenderStub.sendFiles(gfilesToSend);

    ZReceiver::EVENT receiverEvent = ZReceiver::NONE;
    size_t i = 0;
    static constexpr size_t MAX_LOOPS = 1024;

    for(; i < MAX_LOOPS; i++) {
#if DUMP_STREAM_BUFFER
      mReceiverOutputStream.dumpBuffer(ZMODEM_SERIAL, " before snd update: ", nullptr, true);
      mSenderStub.update();
      mReceiverOutputStream.dumpBuffer(ZMODEM_SERIAL, " after snd update: ", nullptr, true);

      mSenderOutputStream.dumpBuffer(ZMODEM_SERIAL, " before rec update: ", nullptr, true);
      receiverEvent = mReceiverStub.update();
      mSenderOutputStream.dumpBuffer(ZMODEM_SERIAL, " after rec update: ", nullptr, true);
#else
      mReceiverOutputStream.dropConsumed();
      mSenderStub.update();
      mReceiverOutputStream.dropConsumed();

      mSenderOutputStream.dropConsumed();
      receiverEvent = mReceiverStub.update();
      mSenderOutputStream.dropConsumed();
#endif
      if(receiverEvent == ZReceiver::SESSION_ABORTED) {
        TS_ASSERT(false);
        break;
      }

      if(receiverEvent == ZReceiver::SESSION_FINISHED) {
        while(mReceiverSession.updateTxFifo()) {
          mSenderStub.update();
        }

        // Let the sender receover the ZFIN response.
        while(mReceiverOutputStream.size() > mReceiverOutputStream.consumed()) {
          mSenderStub.update();
        }

        // Let the sender issue the OO sequence.
        while(mSenderSession.updateTxFifo());

        assertFiles_(expected);
        break;
      }
    }

    // Consume "OO" sequence from sender
    while(mSenderOutputStream.size() > mSenderOutputStream.consumed()) {
      receiverEvent = mReceiverStub.update();
#if DUMP_STREAM_BUFFER
      mSenderOutputStream.dumpBuffer(ZMODEM_SERIAL, " after rec update: ", nullptr, true);
#else
      mSenderOutputStream.dropConsumed();
#endif
    }

    // Consume ZFIN sequence from receiver
    while(mReceiverOutputStream.size() > mReceiverOutputStream.consumed()) {
      mSenderStub.update();
#if DUMP_STREAM_BUFFER
      mReceiverOutputStream.dumpBuffer(ZMODEM_SERIAL, " after snd update: ", nullptr, true);
#else
      mReceiverOutputStream.dropConsumed();
#endif
    }

    // There shouldn't be anything pending from sender.
    ZMODEM_ASSERT(mSenderOutputStream.size() <= mSenderOutputStream.consumed());

    TS_ASSERT(i < MAX_LOOPS);
  }

void TestManagementOptions::run()
  {
      TestManagementOptions instance;
      instance.setLogLevelFilter_(LOGLEVEL::DEBUG);
      instance.printLogLevels_();

      instance.setReceiverLogSourceFilter_(LOGSRC_RECEIVER | LOGSRC_RX_FRAME);
      instance.setSenderLogSourceFilter_(LOGSRC_SENDER);

      instance.mReceiverSession.getOwnCapabilities().setFileBufferSize(
        RX_BUFFER_LIMIT - ZMODEM_MAX_HEADER_LEN);

      { // test ZMNEW
        RamFileSystem::formatFileSystem();

        // Default options for both files.
        ZFileTransferOptions fileTransferOptions[2];

        // Transfer default file contents with default management options.
        instance.testFileTransfer_(fileTransferOptions, instance.mReadFileHandlingStub);

        // Transfer new contents with default management options. Both files will be overridden.
        instance.mReadFileHandlingStub.setFileContents(fileContents22);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_rr, fileContents22));

        // First file will only be overridden, if it is newer, but it isn't.
        fileTransferOptions[0].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMNEW);
        instance.mReadFileHandlingStub.setFileContents(fileContents11);
        // Modification time for both files is still the same.
        // First file will be skipped, and second will be overridden.
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_rr, fileContents21));

        // First file is be made newer, so it will be overridden. Second file is made older.
        // It is always overridden (still has management option ZMDEFAULT), so it will
        // get the new modification time.
        instance.mReadFileHandlingStub.setModifications(utcModifications_no);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_no, fileContents11));
      }

      { // test ZMCLOB

        ZFileTransferOptions fileTransferOptions[2];
        // Replace existing files. Note: ZMCLOB will also overwrite modification time.
        fileTransferOptions[1].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMCLOB);
        fileTransferOptions[1].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMCLOB);

        instance.mReadFileHandlingStub.setModifications(utcModifications_rr);
        instance.testFileTransfer_(fileTransferOptions, instance.mReadFileHandlingStub);
      }

      { // test ZMNEWL

        // Both files have the reference modification time from the last test step above.
        // Both files are longer. But only second file has ZMNEWL and will be overridden.
        ZFileTransferOptions fileTransferOptions[2];
        fileTransferOptions[0].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMNEW);
        fileTransferOptions[1].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMNEWL);
        instance.mReadFileHandlingStub.setFileContents(fileContents22);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_rr, fileContents12));

        // Second file is shorter now and keeps modification time. So it will not be overridden.
        // First file has same size but it is newer now. So it will be overridden with its new modification time.
        fileTransferOptions[0].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMNEWL);
        instance.mReadFileHandlingStub.setFileContents(fileContents11);
        instance.mReadFileHandlingStub.setModifications(utcModifications_nr);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_nr, fileContents12));
      }

      { // test ZMDIFF

        // First file has newer modification time and second file has reference modification
        // time from the last test step above.
        // First file has same size and will be skipped. Second file is shorter and will be
        // overridden. Modification times are kept.
        ZFileTransferOptions fileTransferOptions[2];
        fileTransferOptions[0].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMDIFF);
        fileTransferOptions[1].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMDIFF);
        instance.mReadFileHandlingStub.setFileContents(fileContents11);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_nr, fileContents11));

        // First file has same size but modification time older now. So it will be overridden with
        // its new modification time.
        // Second file is larger now and keeps modification time. So it will overridden.
        instance.mReadFileHandlingStub.setModifications(utcModifications_or);
        instance.mReadFileHandlingStub.setFileContents(fileContents12);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_or, fileContents12));

        // First file has same size and keeps modification tiem. So it will not be overridden
        // Second file is smaller now and keeps modification time. So it will overridden.
        instance.mReadFileHandlingStub.setFileContents(fileContents11);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_or, fileContents11));
      }

      { // test ZMPROT
        ZFileTransferOptions fileTransferOptions[2];
        fileTransferOptions[0].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMPROT);
        fileTransferOptions[1].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMPROT);

        // Both files are existing and protected. So they will not change.
        instance.mReadFileHandlingStub.setModifications(utcModifications_no);
        instance.mReadFileHandlingStub.setFileContents(fileContents22);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_or, fileContents11));

        // Both files are not existing and will be written.
        RamFileSystem::formatFileSystem();
        // Transfer large file contents.
        instance.mReadFileHandlingStub.setFileContents(fileContents22);
        instance.mReadFileHandlingStub.setModifications(utcModifications_rr);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_rr, fileContents22));
      }

      { // test ZMAPND
        // Append file short file contents to long file contents.
        ZFileTransferOptions fileTransferOptions[2];
        fileTransferOptions[0].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMAPND);
        fileTransferOptions[1].mZF1_ManagementOptions.set(MANAGEMENT_OPTIONS::ZMAPND);
        instance.mReadFileHandlingStub.setFileContents(fileContents11);
        instance.testFileTransfer_(fileTransferOptions, ReadFileHandlingStub(filePaths, utcModifications_rr, fileContents2211));
      }
  }


} /* namespace ZModemNonBlocking */

#endif // #if not NO_ZMODEM_TEST

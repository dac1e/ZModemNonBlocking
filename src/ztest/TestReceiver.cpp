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

#include <cstring>
#include "zarduino_dependencies/arduinoSerial.h"

#include "ztest/Test.h"
#include "TestReceiver.h"
#include "zreceiver/ZReceiver.h"
#include "zcommon/ZSession.h"
#include "zcrc/zcrc.h"
#include "zcrc/crc16.h"
#include "zencoder/TxFrame.h"
#include "zfilesys/endOfLine.h"
#include "zfilesys/RamFileSystem.h"
#include "ztest/ZStreamStub.h"
#include "ztest/Test.h"
#include "zutilities/hexBin.h"
#include "zcommon/ZModemConstants.h"


namespace ZModemNonBlocking {

static bool isZackExpectedOption(TxFrame::CRC_OPTION crcOption) {
  return (crcOption == TxFrame::FRAME_CONTINUES_ZACK_EXPECTED) || (crcOption == TxFrame::FRAME_ENDS_ZACK_EXPECTED);
}

static bool isFrameEndsOption(TxFrame::CRC_OPTION crcOption) {
  return (crcOption == TxFrame::FRAME_ENDS) || (crcOption == TxFrame::FRAME_ENDS_ZACK_EXPECTED);
}

class FilePosProviderStub : public IFilePosProvider {
public:
  file_pos_t getFilePos() const override {return 0;}
  void setSession(ZSession *session) override {}
};


class FileTransferSubject {
public:
  typedef const char*  file_chunks_t[6];
  typedef const bool   frame_ends_t [6];
  typedef const char*  file_path_t;
  typedef const time_t modification_t;

  const size_t          mFileCount;
  const file_path_t*    mFilePaths;
  const modification_t* mModifications;
  const file_chunks_t*  mFileChunks;
  const frame_ends_t*   mFrameEnds;

  template<size_t N>
  FileTransferSubject(const file_path_t (&filePaths)[N], const time_t (&utcModifications)[N],
      const file_chunks_t (&fileChunks)[N], const frame_ends_t (&frameEnds)[N]) :
      mFileCount(N), mFilePaths(filePaths), mModifications(utcModifications), mFileChunks(fileChunks), mFrameEnds(frameEnds) {
  }

  void concatenateChunks(DynamicByteArray& output, const size_t fileIndex) const {
    for(size_t chunkIndex = 0; chunkIndex < ARRAY_SIZE(mFileChunks[fileIndex]); chunkIndex ++) {
      const char* const chunk = mFileChunks[fileIndex][chunkIndex];
      output.push(reinterpret_cast<const uint8_t*>(chunk), std::strlen(chunk));
    }
  }

  bool equals(const WriteFileHandling& writeFileHandling, const size_t fileIndex, const EOL_TYPE expectedEol) const {
    const char* const contents = RamFileSystem::fileContentsAsString(mFilePaths[fileIndex]);
    if(contents) {
      DynamicByteArray expectedContents;
      concatenateChunks(expectedContents, fileIndex);

      // Normalize to a SINGLE character EOL_TYPE::OLD_MAC. This avoids to get \r\n\n when replacing a \n by \r\n and the
      // contents was already EOL_TYPE::WIN formatted.
      expectedContents.replace(expectedContents.size(), eolTypeToString(EOL_TYPE::WIN),  eolTypeToString(EOL_TYPE::OLD_MAC));
      expectedContents.replace(expectedContents.size(), eolTypeToString(EOL_TYPE::UNIX), eolTypeToString(EOL_TYPE::OLD_MAC));

      if(expectedEol != EOL_TYPE::OLD_MAC) {
        // Now convert from the normalized EOL to the expected EOL.
        expectedContents.replace(expectedContents.size(), eolTypeToString(EOL_TYPE::OLD_MAC), eolTypeToString(expectedEol));
      }

      return expectedContents == contents;
    }
    return false;
  }

  bool equals(const WriteFileHandling& writeFileHandling, const EOL_TYPE expectedEol) const {
    for(size_t fileIndex = 0; fileIndex < mFileCount; fileIndex++) {
      if(not equals(writeFileHandling, fileIndex, expectedEol)) {
        return false;
      }
    }
    return true;
  }
};

void TestReceiver::test(bool withZackExpected, const bool withUnexpectedNewFrame) {
  const ZFileTransferOptions options {CONVERSION_OPTIONS::NORMAL, MANAGEMENT_OPTIONS::ZMNEWL, TRANPORT_OPTIONS::NORMAL};
  WriteFileHandling writeFileHandling;

  const char* const   filePaths[] = {"Weihnachtsmann.txt"     , "Oma.txt"};
  const time_t utcModifications[] = {TEST_UTC_FIRST_OF_JANUARY_2000, TEST_UTC_FIRST_OF_JANUARY_2000};

  const char* const fileChunks[][6] = {
      {"Das ist ", "das Haus ", "vom Nikolaus ", "und nebenan ", "vom ", "Weihnachtsmann."},
      {"Meine ", "Oma ", "faehrt ", "im ", "Huehnerstall ", "Motorrad."},
  };

  // test ZDATA with and without new frame
  const bool  frameEnds[][6] = {
      { false,      true,        false,           false,          true,   false},
      { true,       false,        true,           false,          true,   true },
  };

  FileTransferSubject fileTransferSubject(filePaths, utcModifications, fileChunks, frameEnds);

  RamFileSystem::formatFileSystem();
  test_FileTransfer(writeFileHandling, fileTransferSubject, false, withZackExpected, withUnexpectedNewFrame, options);
  TS_ASSERT(fileTransferSubject.equals(writeFileHandling, EOL_TYPE::WIN));

  RamFileSystem::formatFileSystem();
  test_FileTransfer(writeFileHandling, fileTransferSubject, true, withZackExpected, withUnexpectedNewFrame, options);
  TS_ASSERT(fileTransferSubject.equals(writeFileHandling, EOL_TYPE::WIN));
}

void TestReceiver::testCnl(bool withZackExpected, const bool withUnexpectedNewFrame, const EOL_TYPE targetEol) {
  const ZFileTransferOptions options {CONVERSION_OPTIONS::ZCNL, MANAGEMENT_OPTIONS::ZMNEWL, TRANPORT_OPTIONS::NORMAL};
  WriteFileHandling writeFileHandling;
  writeFileHandling.setEolType(targetEol);

  const char*  filePaths[] =        {"WeihnachtsmannMac.txt", "WeihnachtsmannWin.txt", "WeihnachtsmannUnx.txt"};
  const time_t utcModifications[] = {TEST_UTC_FIRST_OF_JANUARY_2000, TEST_UTC_FIRST_OF_JANUARY_2000, TEST_UTC_FIRST_OF_JANUARY_2000};

  const char* fileChunks[][6] = {
      {"\r\nDas ist ", "\r\ndas \r\nHaus ", "vom \r\nNikolaus \r\n", "\r\nund \r\nnebenan \r", "\nvom Weihnachtsmann.\r", "\n"},
      {"\rDas ist "  , "\rdas \rHaus "    , "vom \rNikolaus \r"    , "\rund \rnebenan "      , "\rvom Weihnachtsmann."  , "\r"},
      {"\nDas ist "  , "\ndas \nHaus "    , "vom \nNikolaus \n"    , "\nund \nnebenan "      , "\nvom Weihnachtsmann."  , "\n"},
  };

  // test ZDATA with and without new frame
  const bool  frameEnds[][6] = {
      { false,         false,                false,                   false,                    false,                    false},
      { false,         false,                false,                   false,                    false,                    false},
      { false,         false,                false,                   false,                    false,                    false},
  };

  FileTransferSubject fileTransferSubject(filePaths, utcModifications, fileChunks, frameEnds);

  RamFileSystem::formatFileSystem();
  test_FileTransfer(writeFileHandling, fileTransferSubject, false, withZackExpected, withUnexpectedNewFrame, options);

  TS_ASSERT(fileTransferSubject.equals(writeFileHandling, targetEol));
}

static HEADER_FORMAT send_ZDATA(const TxFrame &txFrame, const uint8_t *const data, const size_t dataLen,
  file_pos_t &filePos, TxFrame::CRC_OPTION &previousCrcOption, const TxFrame::CRC_OPTION crcOption)
  {
    const bool bNewFrame = ((previousCrcOption == TxFrame::FRAME_ENDS)
        || (previousCrcOption == TxFrame::FRAME_ENDS_ZACK_EXPECTED));
    const HEADER_FORMAT usedHeaderFormat = txFrame.send_ZDATA(data, dataLen, filePos, bNewFrame, crcOption);
    filePos += dataLen;
    previousCrcOption = crcOption;
    return usedHeaderFormat;
  }

static HEADER_FORMAT send_ZDATA(const TxFrame &txFrame, const char *const string, file_pos_t &filePos,
  TxFrame::CRC_OPTION &previousCrcOption, const TxFrame::CRC_OPTION crcOption)
  {
    return send_ZDATA(txFrame, reinterpret_cast<const uint8_t*>(string), strlen(string), filePos,
      previousCrcOption, crcOption);
  }

class FileTransfer {

public:
  typedef const char* file_chunk_t;

  template<int N>
  FileTransfer(const char *filePath, const file_chunk_t (&fileChunks)[N], const bool (&frameEnds)[N],
    time_t utcModification) :
      mFilePath(filePath), mFileChunksCount(N), mFileChunks(fileChunks), mFrameEnds(frameEnds),
      mUtcModification(utcModification), mSenderTxFrame(nullptr), mSenderOutputStream(nullptr),
      mReceiver(nullptr), mReceiverOutputStream(nullptr)
    {
    }

  template<int N>
  FileTransfer(TxFrame &senderTxFrame, ZStreamStub &senderOutputStream, ZReceiver &receiver,
    ZStreamStub &receiverOutputStream, const char *filePath, const file_chunk_t (&fileChunks)[N],
    const bool (&frameEnds)[N], time_t utcModification) :
      mFilePath(filePath), mFileChunksCount(N), mFileChunks(fileChunks), mFrameEnds(frameEnds),
      mUtcModification(utcModification), mSenderTxFrame(&senderTxFrame),
      mSenderOutputStream(&senderOutputStream), mReceiver(&receiver),
      mReceiverOutputStream(&receiverOutputStream)
    {
    }

  FileTransfer(TxFrame &senderTxFrame, ZStreamStub &senderOutputStream, ZReceiver &receiver,
    ZStreamStub &receiverOutputStream) :
      mFilePath(nullptr), mFileChunksCount(0), mFileChunks(nullptr), mFrameEnds(nullptr),
      mUtcModification(0), mSenderTxFrame(&senderTxFrame), mSenderOutputStream(&senderOutputStream),
      mReceiver(&receiver), mReceiverOutputStream(&receiverOutputStream)
    {
    }

  template<int N>
  void transmit_ZFILE(const ZFileTransferOptions& options, size_t filesCount, size_t bytesCount,
      const uint8_t (&expected)[N] ) {
    transmit_ZFILE(options, filesCount, bytesCount, expected, N);
  }

  void transmit_ZFILE(const ZFileTransferOptions &options, size_t filesCount, size_t bytesCount,
    const uint8_t *expected, const size_t expectedCount)
    {

      size_t fileSize = 0;
      for (size_t i = 0; i < mFileChunksCount; i++) {
        fileSize += strlen(mFileChunks[i]);
      }

      mSenderTxFrame->send_ZFILE(HEADER_FORMAT::HEX16, options, mFilePath, fileSize, mUtcModification, 0,
        filesCount, bytesCount);
      mSenderOutputStream->dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, false);

      // Take the sender output an pass it to the receiver
      while (mSenderOutputStream->available()) {
        const ZReceiver::EVENT event = mReceiver->update();
        if (event == ZReceiver::FILE_TRANSFER_STARTED) {
          break;
        }
      }
      mSenderOutputStream->clear();

      // Dump the receiver response
      mReceiverOutputStream->dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, false);

      TS_ASSERT(mReceiverOutputStream->equals(expected, expectedCount));
      mReceiverOutputStream->clear();
    }

  void transmit_ZDATA(bool forceNewFrame, const bool forceZrepos, const bool bZackExpected)
    {
      TxFrame::CRC_OPTION previousCrcOption = frameEndsOptions[bZackExpected];

      size_t fileSize = getFileSize();
      file_pos_t currentPos = 0;

      int lastFakedPosChunk = -1;
      int confirmedChunk = -1;

      for (int i = 0; i < mFileChunksCount; i++) {
        const TxFrame::CRC_OPTION crcOption =
            mFrameEnds[i] || ((currentPos + strlen(mFileChunks[i])) >= fileSize) ?
                frameEndsOptions[bZackExpected] : frameContinuesOptions[bZackExpected];

        const bool sendNewFrame = (forceNewFrame || isFrameEndsOption(previousCrcOption)) ?
            true : false;
        const char *chunk = mFileChunks[i];

        if (forceZrepos) {
          // if next frame has a header
          if (isFrameEndsOption(previousCrcOption) && i > lastFakedPosChunk) {
            lastFakedPosChunk = i;

            // Fake file position so that receiver send a ZREPOS frame.
            file_pos_t fakedPos = currentPos + 1;
            TxFrame::CRC_OPTION prevCrcOptionTemp = previousCrcOption;
            const HEADER_FORMAT headerFormat = sendChunk(chunk, fakedPos, prevCrcOptionTemp, crcOption,
              false);

            // Rewind behind last confirmed chunk
            i = confirmedChunk + 1;
            chunk = mFileChunks[i];
            currentPos = getFileSize(i);

            const uint8_t expectedZRPOSintro[] = {
                ZPAD, ZPAD, ZDLE, 'B', '0', '9' };
            TS_ASSERT(mReceiverOutputStream->beginsWith(expectedZRPOSintro, ARRAY_SIZE(expectedZRPOSintro)));

            // Read file position from ZRPOS message.
            const uint8_t *const hexPos = mReceiverOutputStream->data() + ARRAY_SIZE(expectedZRPOSintro);

            TS_ASSERT(currentPos == hexToBin(hexPos, 8));
            mReceiverOutputStream->clear();
          }
        }

        if (forceNewFrame) {
          // Fake previous frame ends option, so that sendChunk will create a new ZDATA frame
          TxFrame::CRC_OPTION prevCrcOptionTemp = frameEndsOptions[bZackExpected];
          sendChunk(chunk, currentPos, prevCrcOptionTemp, crcOption, true);
          previousCrcOption = prevCrcOptionTemp;
          forceNewFrame = false; // force new frame only once
        } else {
          sendChunk(chunk, currentPos, previousCrcOption, crcOption, true);
        }

        if (sendNewFrame) {
          confirmedChunk = i;
        }

        mReceiverOutputStream->clear();

        ZModemLogger& logger = mReceiver->getSession().getLogger();
        logFileContents(logger, mFilePath);
      }
    }

  void transmit_ZEOF()
    {
      mSenderTxFrame->send_ZEOF(HEADER_FORMAT::HEX16, getFileSize());
      mSenderOutputStream->dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, false);

      // Take the sender output an pass it to the receiver
      while(mSenderOutputStream->available()) {
        mReceiver->update();
      }
      mSenderOutputStream->clear();

      // Dump the receiver response
      mReceiverOutputStream->dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, false);
      mReceiverOutputStream->clear();
    }

  void transmit_ZFIN()
    {
      mSenderTxFrame->send_ZFIN(HEADER_FORMAT::HEX16);
      mSenderOutputStream->dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, false);

      // Take the sender output an pass it to the receiver
      while(mSenderOutputStream->available()) {
        mReceiver->update();
      }
      mSenderOutputStream->clear();

      // Dump the receiver response
      mReceiverOutputStream->dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, false);
      mReceiverOutputStream->clear();
    }


  size_t getFileSize(int endChunk = -1) const
    {
      if(endChunk < 0) {
        endChunk = mFileChunksCount;
      }
      size_t fileSize = 0;
      for(size_t i = 0; i < endChunk; i++) {
        fileSize += strlen(mFileChunks[i]);
      }
      return fileSize;
    }


private:
  const char* mFilePath;
  const file_chunk_t* mFileChunks;
  int mFileChunksCount;
  const bool* mFrameEnds;
  const time_t mUtcModification;

  TxFrame* mSenderTxFrame;
  ZStreamStub* mSenderOutputStream;
  ZReceiver* mReceiver;
  ZStreamStub* mReceiverOutputStream;

  const HEADER_FORMAT sendChunk(const char *const chunk, file_pos_t &currentPos,
    TxFrame::CRC_OPTION &previousCrcOption, const TxFrame::CRC_OPTION crcOption, bool doZackExpectedCheck)
    {
      const HEADER_FORMAT headerFormat = send_ZDATA(*mSenderTxFrame, chunk, currentPos, previousCrcOption,
        crcOption);
      mSenderOutputStream->dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, true);
      // Take the sender output an pass it to the receiver
      while(mSenderOutputStream->available()) {
        mReceiver->update();
      }
//      mSenderOutputStream->clear();
      // Dump the receiver response
      mReceiverOutputStream->dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, true);

      if(isZackExpectedOption(previousCrcOption) && doZackExpectedCheck) {
        // Check for ZACK, if ZACK expected
        size_t i = 0;
        const uint8_t *const buffer = mReceiverOutputStream->data();
        static const uint8_t headerIntro[4] = {
            '*', '*', ZDLE, 'B' };

        TS_ASSERT(std::memcmp(&headerIntro[i], buffer, ARRAY_SIZE(headerIntro)) == 0);
        i += sizeof(headerIntro);

        uint16_t crc = 0;
        for(size_t j = i; j < (i + 5 * 2); j += 2) { // A header body has 5 times 2 nibbles
          const uint8_t byte = hexToBin(buffer[j], buffer[j + 1]);
          crc = ucrc16(byte, crc);
        }

        TS_ASSERT(buffer[i] == '0');
        i += 1;
        TS_ASSERT(buffer[i] == '3');
        i += 1;

        const file_pos_t zackFilePos = hexToBin(&buffer[i], 8);
        TS_ASSERT(currentPos == zackFilePos);
        i += 8;

        const uint8_t binCrc[2] = {
            hexToBin(buffer[i], buffer[i + 1]), hexToBin(buffer[i + 2], buffer[i + 3]) };
        TS_ASSERT(crc == readCrc16(binCrc));
        i += 4;
      }

      return headerFormat;
    }
};

void TestReceiver::test_FileTransfer(WriteFileHandling &writeFileHandling,
  const FileTransferSubject &fileTransferSubject, const bool testFilePosRecovery,
  const bool withZACKExpected, const bool withUnexpectedNewFrame, const ZFileTransferOptions &options)
  {

    FilePosProviderStub filePosProviderStub;
    ZSession senderSession(&filePosProviderStub, &ZMODEM_DEBUG_SERIAL);
    ZStreamStub senderOutputStream(senderSession, "senderOutput", AnsiiEscape::PREFIX_COLOR_SENDER);
    senderSession.setTxStream(&senderOutputStream);
    TxFrame senderTxFrame;
    senderTxFrame.setSession(&senderSession);

    ZReceiver receiver(writeFileHandling);
    ZSession receiverSession(&receiver, &ZMODEM_DEBUG_SERIAL);
    receiver.setSession(&receiverSession);
    ZStreamStub receiverOutputStream(receiverSession, "receiverOutput", AnsiiEscape::PREFIX_COLOR_RECEIVER);
    receiverSession.setTxStream(&receiverOutputStream);
    receiverSession.setRxStream(&senderOutputStream);

    senderSession.getLogger().setLogLevelFilter(LOGLEVEL::DEBUG);
    senderSession.getLogger().setSources(LOGSRC_SENDER | LOGSRC_RX_FRAME);
    receiverSession.getLogger().setLogLevelFilter(LOGLEVEL::DEBUG);
    receiverSession.getLogger().setSources(LOGSRC_RECEIVER | LOGSRC_RX_FRAME);

    // Request init
    senderTxFrame.send_ZRQINIT(HEADER_FORMAT::HEX16);
    senderOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, true);

    // Take the sender output and pass it to the receiver
    while (senderOutputStream.available()) {
      receiver.update();
    }
    senderOutputStream.clear();

    // Dump the receiver response
    receiverOutputStream.dumpBuffer(ZMODEM_SERIAL, ":", __FUNCTION__, true);

    // Expect a ZRINIT header with default capabilities.
    {
      const uint8_t expected[] = {
          ZPAD, ZPAD, ZDLE, ZHEX16, '0', '1', '0', '0', '0', '0', '0', '0', '2', '3', 'b', 'e', '5', '0',
          0x0d, 0x0a, 0x11 };
      TS_ASSERT(receiverOutputStream.equals(expected, ARRAY_SIZE(expected)));
      receiverOutputStream.clear();
      senderSession.getPeerCapabilities().setFlag(
        Capabilities::CANFDX | Capabilities::CANOVIO | Capabilities::CANFC32);
    }

    // Expect a ZRPOS header with file positon 0
    static const uint8_t expected[] = {
        ZPAD, ZPAD, ZDLE, ZHEX16, '0', '9', '0', '0', '0', '0', '0', '0', '0', '0', 'a', '8', '7', 'c',
        0x0d, 0x0a, XON };

    size_t bytesCount = 0;
    for (size_t j = 0; j < fileTransferSubject.mFileCount; j++) {
      for (size_t i = 0; i < ARRAY_SIZE(fileTransferSubject.mFileChunks[j]); i++) {
        bytesCount += strlen(fileTransferSubject.mFileChunks[j][i]);
      }
    }

    for (size_t fileIndex = 0; fileIndex < fileTransferSubject.mFileCount; fileIndex++) {
      FileTransfer fileTransfer(senderTxFrame, senderOutputStream, receiver, receiverOutputStream,
        fileTransferSubject.mFilePaths[fileIndex], fileTransferSubject.mFileChunks[fileIndex],
        fileTransferSubject.mFrameEnds[fileIndex], fileTransferSubject.mModifications[fileIndex]);

      fileTransfer.transmit_ZFILE(options, fileTransferSubject.mFileCount, bytesCount, expected);
      fileTransfer.transmit_ZDATA(withUnexpectedNewFrame, testFilePosRecovery, withZACKExpected);
      fileTransfer.transmit_ZEOF();
    }

    FileTransfer(senderTxFrame, senderOutputStream, receiver, receiverOutputStream).transmit_ZFIN();
  }

void TestReceiver::run()
  {
    test(false, false);
    test(true, false);
    test(false, true);
    test(true, true);
    testCnl(false, false, EOL_TYPE::WIN);
    testCnl(false, false, EOL_TYPE::UNIX);
    testCnl(false, false, EOL_TYPE::OLD_MAC);
  }

} /* namespace ZModemNonBlocking */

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

#ifndef ZTEST_TESTSTATE_MACHINES_H_
#define ZTEST_TESTSTATE_MACHINES_H_

#include "ZSenderStub.h"
#include "ZReceiverStub.h"
#include "zfilesys/RamFileHandling.h"
#include "zreceiver/ZReceiveSession.h"
#include "ztest/ZStreamStub.h"
#include "ReadFileHandlingStub.h"
#include "zlog/ZModemLogSources.h"

namespace ZModemNonBlocking {

class SendFunctionProviderStub;

class TestStateMachines {
  WriteFileHandling mWriteFileHandling;

  ZReceiverStub mReceiverStub;
  ZSession mReceiverSession;
  ZStreamStub mReceiverOutputStream;
  ReadFileHandlingStub mReadFileHandlingStub;

  ZSenderStub mSenderStub;
  ZSession mSenderSession;
  ZStreamStub mSenderOutputStream;

public:
  static const time_t utcModifications[];
  static const char *const filePaths[];
  static const char *const fileContents[];
  static const char *const fileContentsUnx[];
  static const ZFileTransferOptions mFileTransferOptions[];

  TestStateMachines();
  static void run();

private:
  void stubZReceiverSendFunctionProvider(SendFunctionProviderStub *functionProvider)
    {
      mReceiverStub.stubSendFunctionProvider(functionProvider);
    }

  void unstubZReceiverSendFunctionProvider()
    {
    }

  void stubZSenderSendFunctionProvider(SendFunctionProviderStub *functionProvider)
    {
      mSenderStub.stubSendFunctionProvider(functionProvider);
    }

  void unstubZSenderSendFunctionProvider()
    {
    }

  size_t printLogLevels()
    {
      return mReceiverSession.getLogger().printLogLevelFilter()
          + mSenderSession.getLogger().printLogLevelFilter();
    }

  size_t printSenderZDataChunkSize()
    {
      size_t charCount = mSenderSession.getLogger().print("---- Current Sender ZDataChunkSize is ");
      charCount += mSenderSession.getLogger().print(mSenderStub.getZDataChunkSize());
      charCount += mSenderSession.getLogger().println(" ----");
      return charCount;
    }

  size_t printSenderZDataWindowSize()
    {
      size_t charCount = mSenderSession.getLogger().print("---- Current Sender ZDataWindowSize is ");
      charCount += mSenderSession.getLogger().print(mSenderStub.getZDataWindowSize());
      charCount += mSenderSession.getLogger().println(" ----");
      return charCount;
    }

  size_t printReceiverFileBufferSize()
    {
      size_t charCount = mReceiverSession.getLogger().print("---- Current Receiver FileBufferSize is ");
      charCount += mReceiverSession.getLogger().print(
        mReceiverSession.getOwnCapabilities().getFileBufferSize());
      charCount += mReceiverSession.getLogger().println(" ----");
      return charCount;
    }


  void setLogLevelFilter(const LOGLEVEL logLevel)
    {
      mReceiverSession.getLogger().setLogLevelFilter(logLevel);
      mSenderSession.getLogger().setLogLevelFilter(logLevel);
    }

  void disableSenderLogSourceFilter(const uint32_t logSources) {mSenderSession.getLogger().disableSources(logSources);}
  void enableSenderLogSourceFilter(const uint32_t logSources) {mSenderSession.getLogger().enableSources(logSources);}
  void setSenderLogSourceFilter(const uint32_t logSources) {mSenderSession.getLogger().setSources(logSources);}

  void disableReceiverLogSourceFilter(const uint32_t logSources) {mReceiverSession.getLogger().disableSources(logSources);}
  void enableReceiverLogSourceFilter(const uint32_t logSources) {mReceiverSession.getLogger().enableSources(logSources);}
  void setReceiverLogSourceFilter(const uint32_t logSources) {mReceiverSession.getLogger().setSources(logSources);}

  void testFileTransfer(const ZFileTransferOptions (&fileTransferOptions)[2], const ReadFileHandlingStub &reference, bool bWithFileBufferLimitation,
    const size_t maxTxBytesToProcess, const size_t maxRxBytesToProcess, size_t maxLoops);
  void testSubpacketDrop(const uint16_t chunkSize, const uint16_t windowSize,
    const size_t maxTxBytesToProcess, const size_t maxRxBytesToProcess);
  void testZRPOS(const ZFileTransferOptions (&fileTransferOptions)[2], const ReadFileHandlingStub &reference, const uint16_t chunkSize, const uint16_t windowSize,
    const size_t zackNumber);
  void testWrongReceiverCrc(const uint16_t chunkSize, const uint16_t windowSize);

  void assertFiles(const ReadFileHandlingStub& reference);
  void prepare(const ZFileTransferOptions (&fileTransferOptions)[2], bool bWithFileBufferLimitation);
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_TESTSTATE_MACHINES_H_ */

#endif // #if not NO_ZMODEM_TEST

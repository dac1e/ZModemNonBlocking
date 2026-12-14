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
  void testFileTransfer_(const ZFileTransferOptions (&fileTransferOptions)[2],
    const ReadFileHandlingStub &reference, bool bWithFileBufferLimitation, const size_t maxTxBytesToProcess,
    const size_t maxRxBytesToProcess, size_t maxLoops);
  void testSubpacketDrop_(const uint16_t chunkSize, const uint16_t windowSize,
    const size_t maxTxBytesToProcess, const size_t maxRxBytesToProcess);
  void testZRPOS_(const ZFileTransferOptions (&fileTransferOptions)[2],
    const ReadFileHandlingStub &reference, const uint16_t chunkSize, const uint16_t windowSize,
    const size_t zackNumber);
  void testWrongReceiverCrc_(const uint16_t chunkSize, const uint16_t windowSize);

  void stubZReceiverSendFunctionProvider_(SendFunctionProviderStub *functionProvider);
  void unstubZReceiverSendFunctionProvider_();
  void stubZSenderSendFunctionProvider_(SendFunctionProviderStub *functionProvider);
  void unstubZSenderSendFunctionProvider_();

  size_t printReceiverFileBufferSize_();
  size_t printSenderZDataWindowSize_();
  size_t printSenderZDataChunkSize_();
  size_t printLogLevels_();

  void setLogLevelFilter_(const LOGLEVEL logLevel);

  void disableSenderLogSourceFilter_(const uint32_t logSources);
  void enableSenderLogSourceFilter_(const uint32_t logSources);
  void setSenderLogSourceFilter_(const uint32_t logSources);

  void disableReceiverLogSourceFilter_(const uint32_t logSources);
  void enableReceiverLogSourceFilter_(const uint32_t logSources);
  void setReceiverLogSourceFilter_(const uint32_t logSources);

  void assertFiles_(const ReadFileHandlingStub& reference);
  void prepare_(const ZFileTransferOptions (&fileTransferOptions)[2], bool bWithFileBufferLimitation);
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_TESTSTATE_MACHINES_H_ */

#endif // #if not NO_ZMODEM_TEST

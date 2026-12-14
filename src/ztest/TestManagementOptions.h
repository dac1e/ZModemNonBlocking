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

#ifndef ZTEST_TEST_MANAGEMENT_OPTIONS_H_
#define ZTEST_TEST_MANAGEMENT_OPTIONS_H_

#include "ZSenderStub.h"
#include "ZReceiverStub.h"
#include "zfilesys/endOfLine.h"
#include "zfilesys/RamFileHandling.h"
#include "zreceiver/ZReceiveSession.h"
#include "ztest/ZStreamStub.h"
#include "ReadFileHandlingStub.h"
#include "zlog/ZModemLogSources.h"

namespace ZModemNonBlocking {

#if not NO_ZMODEM_TEST

class SendFunctionProviderStub;

class TestManagementOptions {
  WriteFileHandling mWriteFileHandling;

  ZReceiverStub mReceiverStub;
  ZSession mReceiverSession;
  ZStreamStub mReceiverOutputStream;
  ReadFileHandlingStub mReadFileHandlingStub;

  ZSenderStub mSenderStub;
  ZSession mSenderSession;
  ZStreamStub mSenderOutputStream;

public:
  static const time_t utcModifications_rr[];
  static const time_t utcModifications_nn[];
  static const time_t utcModifications_no[];
  static const time_t utcModifications_nr[];
  static const time_t utcModifications_or[];

  static const char *const filePaths[];

  static const char *const fileContents11[];
  static const char *const fileContents12[];
  static const char *const fileContents21[];
  static const char *const fileContents22[];
  static const char *const fileContents2211[];

  TestManagementOptions();
  static void run();

private:
  void stubZReceiverSendFunctionProvider_(SendFunctionProviderStub *functionProvider)
    {
      mReceiverStub.stubSendFunctionProvider(functionProvider);
    }

  void unstubZReceiverSendFunctionProvider_()
    {
    }

  void stubZSenderSendFunctionProvider_(SendFunctionProviderStub *functionProvider)
    {
      mSenderStub.stubSendFunctionProvider(functionProvider);
    }

  void unstubZSenderSendFunctionProvider_()
    {
    }

  size_t printLogLevels_()
    {
      return mReceiverSession.getLogger().printLogLevelFilter()
          + mSenderSession.getLogger().printLogLevelFilter();
    }

  size_t printSenderZDataChunkSize_()
    {
      size_t charCount = mSenderSession.getLogger().print("---- Current Sender ZDataChunkSize is ");
      charCount += mSenderSession.getLogger().print(mSenderStub.getZDataChunkSize());
      charCount += mSenderSession.getLogger().println(" ----");
      return charCount;
    }

  size_t printSenderZDataWindowSize_()
    {
      size_t charCount = mSenderSession.getLogger().print("---- Current Sender ZDataWindowSize is ");
      charCount += mSenderSession.getLogger().print(mSenderStub.getZDataWindowSize());
      charCount += mSenderSession.getLogger().println(" ----");
      return charCount;
    }

  size_t printReceiverFileBufferSize_()
    {
      size_t charCount = mReceiverSession.getLogger().print("---- Current Receiver FileBufferSize is ");
      charCount += mReceiverSession.getLogger().print(
        mReceiverSession.getOwnCapabilities().getFileBufferSize());
      charCount += mReceiverSession.getLogger().println(" ----");
      return charCount;
    }

  void setLogLevelFilter_(const LOGLEVEL logLevel)
    {
      mReceiverSession.getLogger().setLogLevelFilter(logLevel);
      mSenderSession.getLogger().setLogLevelFilter(logLevel);
    }

  void disableSenderLogSourceFilter_(const uint32_t logSources) {mSenderSession.getLogger().disableSources(logSources);}
  void enableSenderLogSourceFilter_(const uint32_t logSources) {mSenderSession.getLogger().enableSources(logSources);}
  void setSenderLogSourceFilter_(const uint32_t logSources) {mSenderSession.getLogger().setSources(logSources);}

  void disableReceiverLogSourceFilter_(const uint32_t logSources) {mReceiverSession.getLogger().disableSources(logSources);}
  void enableReceiverLogSourceFilter_(const uint32_t logSources) {mReceiverSession.getLogger().enableSources(logSources);}
  void setReceiverLogSourceFilter_(const uint32_t logSources) {mReceiverSession.getLogger().setSources(logSources);}

  void testFileTransfer_(const ZFileTransferOptions (&fileTransferOptions)[2], const ReadFileHandlingStub& expected);

  void assertFiles_(const ReadFileHandlingStub& reference);
  void prepare_(const ZFileTransferOptions (&fileTransferOptions)[2]);
};

#endif

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_TEST_MANAGEMENT_OPTIONS_H_ */

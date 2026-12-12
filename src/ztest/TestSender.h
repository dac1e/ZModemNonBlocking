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

#ifndef ZTEST_TESTSENDER_H_
#define ZTEST_TESTSENDER_H_

#include "zsender/ZSender.h"
#include "zfilesys/RamFileHandling.h"
#include "zreceiver/ZReceiveSession.h"
#include "ztest/ZStreamStub.h"
#include "ReadFileHandlingStub.h"
#include "ZReceiverStub.h"

namespace ZModemNonBlocking {

#if not NO_ZMODEM_TEST

class TestSender {
  WriteFileHandling mWriteFileHandling;

  ZReceiverStub mReceiverStub;
  ZSession mReceiverSession;
  ZStreamStub mReceiverOutputStream;
  ReadFileHandlingStub mReadFileHandlingStub;

  ZSender mSender;
  ZSession mSenderSession;
  ZStreamStub mSenderOutputStream;

public:
  static const time_t utcModifications[];
  static const char *const filePaths[];
  static const char *const fileContents[];
  static const ZFileTransferOptions mFileTransferOptions[];

  TestSender();
  static void run();

private:
  size_t printLogLevels()
    {
      return mReceiverSession.getLogger().printLogLevelFilter()
          + mSenderSession.getLogger().printLogLevelFilter();
    }

  void setLogLevelFilter(const LOGLEVEL logLevel)
    {
      mReceiverSession.getLogger().setLogLevelFilter(logLevel);
      mSenderSession.getLogger().setLogLevelFilter(logLevel);
    }

  void testZRINIT_Timeout(const size_t maxTxBytesToProcess = 0, const size_t maxRxBytesToProcess = 0);
  void testZFILE_Timeout(const size_t maxTxBytesToProcess = 0, const size_t maxRxBytesToProcess = 0);
  void testFileTransfer(bool bWithFileBufferLimitation, const size_t maxTxBytesToProcess, const size_t maxRxBytesToProcess);

  void assertFiles();
  void prepare(bool bWithFileBufferLimitation);
};

#endif

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_TESTSENDER_H_ */

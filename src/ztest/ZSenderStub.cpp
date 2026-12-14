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

#include <limits>
#include "ZSenderStub.h"
#include "zlog/ZModemLogSources.h"
#include "zlog/ZModemLogger.h"
#include "ztest/SendFunctionProviderStub.h"

namespace ZModemNonBlocking {

bool ZSenderStub::onZackReceived_(const file_pos_t filePos)
  {
    if(mElicitZrposUponZack) {
      if(not --mElicitZrposUponZack) {
        /* Inject wrong file pos */
        const file_pos_t wrongFilePos = filePos + 1;
        ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_RED, LOGSRC_SENDER, __FUNCTION__, "set wrong file pos", wrongFilePos);
        return mTransmitState.onZackReceived(wrongFilePos, mLastZDataChunkSize);
      }
    }
    return base_class_t::onZackReceived_(filePos);
  }

ZSenderStub::ZSenderStub(const IReadFileHandling &readFileHandling) :
    base_class_t(readFileHandling), mElicitZrposUponZack(0)
  {
  }

void ZSenderStub::filePosErrorUponZack(size_t zackNumber)
  {
    mElicitZrposUponZack = zackNumber;
  }

void ZSenderStub::stubSendFunctionProvider(SendFunctionProviderStub* functionProvider)
  {
    mRxFrame.getTxFrame().setSendFunctionProvider(functionProvider);
  }

void ZSenderStub::unstubSendFunctionProvider()
  {
    mRxFrame.getTxFrame().setSendFunctionProvider(nullptr);
  }
}

#endif

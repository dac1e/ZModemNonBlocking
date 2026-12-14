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

#include "ZReceiverStub.h"
#include "zlog/ZModemLogSources.h"
#include "zlog/ZModemLogger.h"
#include "ztest/SendFunctionProviderStub.h"

namespace ZModemNonBlocking {

ZReceiverStub::ZReceiverStub(const IWriteFileHandling &writeFileHandling) :
    base_class_t(writeFileHandling), mZDataSubpacketDropNumber(0)
  {
  }

void ZReceiverStub::updateReceiveState_(const bool bFilePosAvailable)
  {
    if (mZDataSubpacketDropNumber) {
      if (not --mZDataSubpacketDropNumber) {
        ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_RED, LOGSRC_RECEIVER, __FUNCTION__, "dropping subpacket",
          mSubPacket.payload().toString());
        return;
      }
    }
    base_class_t::updateReceiveState_(bFilePosAvailable);
  }

void ZReceiverStub::dropSubpacket(size_t subpacketNumber)
  {
    mZDataSubpacketDropNumber = subpacketNumber;
  }

void ZReceiverStub::stubSendFunctionProvider(SendFunctionProviderStub* functionProvider)
  {
    mRxFrame.getTxFrame().setSendFunctionProvider(functionProvider);
  }

void ZReceiverStub::unstubSendFunctionProvider()
  {
    mRxFrame.getTxFrame().setSendFunctionProvider(nullptr);
  }

} /* namespace ZModemNonBlocking */

#endif // #if not NO_ZMODEM_TEST

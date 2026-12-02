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

#pragma once

#if not NO_ZMODEM_TEST

#ifndef ZTEST_ZRECEIVERSTUB_H_
#define ZTEST_ZRECEIVERSTUB_H_

#include "zreceiver/ZReceiver.h"

namespace ZModemNonBlocking {

class SendFunctionProviderStub;

class ZReceiverStub: public ZReceiver {
  typedef ZReceiver base_class_t;
  size_t mZDataSubpacketDropNumber;

public:
  ZReceiverStub(const IWriteFileHandling& writeFileHandling);

  // Number of first subpacket[0] is 1
  void dropSubpacket(size_t subpacketNumber) {
    mZDataSubpacketDropNumber = subpacketNumber;
  }

  void stubSendFunctionProvider(SendFunctionProviderStub* functionProvider);
  void unstubSendFunctionProvider();

private:
  void updateReceiveState(const bool bFilePosAvailable) override;
};


} /* namespace ZModemNonBlocking */

#endif /* ZTEST_ZRECEIVERSTUB_H_ */

#endif // #if not NO_ZMODEM_TEST

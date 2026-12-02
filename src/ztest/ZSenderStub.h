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

#ifndef ZTEST_ZSENDERSTUB_H_
#define ZTEST_ZSENDERSTUB_H_


#include "zsender/ZSender.h"

namespace ZModemNonBlocking {

class SendFunctionProviderStub;

class ZSenderStub: public ZSender {
  typedef ZSender base_class_t;
  size_t mElicitZrposUponZack;

  virtual bool onZackReceived(const file_pos_t filePos) override;

public:
  ZSenderStub(const IReadFileHandling &readFileHandling);

  void filePosErrorUponZack(size_t zackNumber) {
      mElicitZrposUponZack = zackNumber;
  }

  void stubSendFunctionProvider(SendFunctionProviderStub* functionProvider);
  void unstubSendFunctionProvider();
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_ZSENDERSTUB_H_ */

#endif

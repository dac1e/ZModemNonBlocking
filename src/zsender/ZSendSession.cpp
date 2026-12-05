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

#include "ZSendSession.h"

namespace ZModemNonBlocking {

ZSendSession::ZSendSession(const IReadFileHandling &readFileHandling) :
    base_class_t("sender"), mSender(readFileHandling)
  {
    initFilePosProvider(&mSender);
  }

bool ZSendSession::begin(Stream &zmodemIoStream)
  {
    if(not hasRxStream()) {
      ZMODEM_ASSERT(hasTxStream() == false);
      setTxStream(&zmodemIoStream);
      setRxStream(&zmodemIoStream);
      return true;
    }
    return false;
  }

bool ZSendSession::end()
  {
    if (!isBusy()) {
      setRxStream(nullptr);
      setTxStream(nullptr);
      return true;
    }
    return false;
  }

bool ZSendSession::isBusy() const
  {
    return isTxFifoBusy() || mSender.isBusy();
  }

void ZSendSession::abortSession()
  {
    mSender.abortSession(ZSender::SESSION_ABORTED);
  }

bool ZSendSession::send(IBatchOfFilesProvider &fileBatchProvider)
  {
    return mSender.sendFiles(fileBatchProvider);
  }

ZSender::EVENT ZSendSession::update()
  {
    if (hasRxStream() && hasTxStream()) {
      return mSender.update();
    }
    return ZSender::NONE;
  }

} /* namespace ZModemNonBlocking */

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

#include "zreceiver/ZReceiveSession.h"

namespace ZModemNonBlocking {

ZReceiveSession::ZReceiveSession(const IWriteFileHandling &writeFileHandling) :
    base_class_t("receiver"), mReceiver(writeFileHandling)
  {
    initFilePosProvider(&mReceiver);
  }

bool ZReceiveSession::begin(Stream &zmodemIoStream)
  {
    if(not hasTxStream()) {
      ZMODEM_ASSERT(hasTxStream() == false);
      setTxStream(&zmodemIoStream);
      setRxStream(&zmodemIoStream);
      return true;
    }
    return false;
  }

bool ZReceiveSession::end()
  {
    if (!isBusy()) {
      setRxStream(nullptr);
      setTxStream(nullptr);
      return true;
    }
    return false;
  }

void ZReceiveSession::kill()
  {
    setRxStream(nullptr);
    setTxStream(nullptr);
    mReceiver.abort_(ZReceiver::SESSION_ABORTED);
  }

bool ZReceiveSession::isBusy() const
  {
    return isTxFifoBusy() || mReceiver.isBusy();
  }

void ZReceiveSession::abortSession()
  {
    mReceiver.abortSession(ZReceiver::SESSION_ABORTED);
  }

ZReceiver::EVENT ZReceiveSession::update()
  {
    if (hasRxStream() && hasTxStream()) {
      return mReceiver.update();
    }
    return ZReceiver::NONE;
  }

} /* namespace ZModemNonBlocking */

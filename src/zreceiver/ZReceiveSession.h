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

#ifndef ZRECEIVER_ZRECEIVESESSION_H_
#define ZRECEIVER_ZRECEIVESESSION_H_

#include "zcommon/ZSession.h"
#include "zreceiver/ZReceiver.h"

namespace ZModemNonBlocking {

class IWriteFileHandling;

class ZReceiveSession: private ZSession {
  typedef ZSession base_class_t;

  ZReceiver mReceiver;

public:
  ZReceiveSession(const IWriteFileHandling& writeFileHandling);

  void begin(Stream &ioStream);
  bool isBusy() const;
  void abort() {mReceiver.abort();}
  bool end();

  // To be called frequently to execute the state machine.
  void update();

  using ZSession::getOwnCapabilities;
  using ZSession::getLogger;
  using ZSession::setMaxTxBytesToProcessOnUpdate;
  using ZSession::getMaxTxBytesToProcess;
  using ZSession::setMaxRxBytesToProcessOnUpdate;
  using ZSession::getMaxRxBytesToProcess;
};

} /* namespace ZModemNonBlocking */

#endif /* ZRECEIVER_ZRECEIVESESSION_H_ */

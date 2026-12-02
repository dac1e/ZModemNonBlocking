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

#ifndef ZSENDER_ZSENDSESSION_H_
#define ZSENDER_ZSENDSESSION_H_

#include "zcommon/ZSession.h"
#include "zsender/ZSender.h"

namespace ZModemNonBlocking {

class IReadFileHandling;

class ZSendSession: private ZSession {
  typedef ZSession base_class_t;

  ZSender mSender;

public:
  ZSendSession(const IReadFileHandling& writeFileHandling);

  void begin(Stream &ioStream);
  bool end();

  // Return true if transmission is in progress.
  bool isBusy() const {return mSender.isBusy();}

  // Abort the current transmission.
  void abort() {mSender.abortSession(ZSender::SESSION_ABORTED_BY_USER);}

  // Return true on success. Return false if sending is already in progress.
  // Note that the file batch provider must exist, as long as the file
  // transfer is in progress.
  bool send(IBatchOfFilesProvider &fileBatchProvider);

  // The file is splitted and transfered in chunks. A chunk the payload
  // of a ZDATA frame sub packet. Default chunk size is 1024. Refer to
  // ZSender::DEFAULT_CHUNK_SIZE.
  // If you try to change the chunk size, while transmission is in progress,
  // the chunk size is not modified, and the function will return false.
  bool setZDataChunkSize(size_t chunkSize) {return mSender.setZDataChunkSize(chunkSize);}
  uint16_t getZDataChunkSize() const {return mSender.getZDataChunkSize();};

  void setZDataWindowSize(size_t windowSize) {mSender.setZDataWindowSize(windowSize);}
  uint16_t getZDataWindowSize() const {return mSender.getZDataWindowSize();}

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

#endif /* ZSENDER_ZSENDSESSION_H_ */

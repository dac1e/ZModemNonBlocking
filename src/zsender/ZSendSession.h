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

#include "zcommon/ZSessionEvent.h"
#include "zcommon/ZSession.h"
#include "zsender/ZSender.h"

namespace ZModemNonBlocking {

class IReadFileHandling;

class ZSendSession: private ZSession {
  typedef ZSession base_class_t;

  ZSender mSender;

public:
  ZSendSession(const IReadFileHandling& writeFileHandling);

  // Connect the session to a communication stream.
  // ioStream can be a Serial port or any other derived Stream type object.
  // Returns true, if there is no ioStream already assigned. Otherwise
  // false. In the latter case the old ioStream must be removed first
  // by calling end().
  // When the ioStream talks to a Telnet client, IacEscape must be
  // enabled: setIacEscape(true);
  bool begin(Stream &ioStream);

  // if your stream is a stream from a Telnet session (port23), you must
  // enable the Telnet IAC Escape feature. When using TeraTerm, you must
  // have TeraTerm Raw TCP mode disabled in that case.
  void setIacEscape(const bool bEnable) {base_class_t::setIacEscape(bEnable);}

  // Return true, if there is an communication stream assigned.
  // Otherwise false;
  bool hasIoStream() const {return base_class_t::hasRxStream();}

  // Return true, if the receiver is listening for a file transfer to
  // begin, or a file transfer is already in progress. Otherwise false.
  bool isActive() const {return hasIoStream();}

  // Disconnect the ioStream from the session.
  void end();

  // Return true if transmission is in progress.
  bool isBusy() const;

  // Abort the current file transmission. The receiver is informed that
  // the transmission is to be aborted. When the function returns,
  // there might still communication going on with the receiver. Hence
  // the update function has still to be called within loop() until
  // the isBusy() call returns false.
  void abortSession();

  // Send files that are provided in the fileBatchProvider.
  // Return true on success. Return false if sending is already in progress.
  // Note that the file batch provider must exist, as long as the file
  // transfer is in progress. Use isBusy() to check whether the file
  // transmission is completed.
  // When the file transmission is completed, the transfer for each
  // file can be evaluated. Refer to TransmissionInfo::TRANSFER_RESULT
  bool send(IBatchOfFilesProvider &fileBatchProvider);

  // The file is transfered in chunks. A chunk the payload of a ZDATA frame
  // sub packet. Default chunk size is 1024. Refer to
  // ZSender::DEFAULT_CHUNK_SIZE.
  // If you try to change the chunk size, while transmission is in progress,
  // the chunk size is not modified, and the function will return false.
  bool setZDataChunkSize(size_t chunkSize) {return mSender.setZDataChunkSize(chunkSize);}
  uint16_t getZDataChunkSize() const {return mSender.getZDataChunkSize();};

  // The window size determines how many bytes without an acknowledgment
  // of the receiver may be transmitted. When the number of window size
  // bytes are transmitted, the sender waits for an acknowledgment of
  // the receiver. If the window size is set to 0, the sender never waits
  // for an acknowledgment, and errors may be detected only after the last
  // byte was sent.
  // The actual window size used for file transmission may be narrowed
  // by the receiver's receive buffer size, that is sent to the sender
  // at session start along with the ZRINIT frame.
  // The window size applies only to the bytes of the file to be transmitted.
  // It has no meaning for any protocol overhead frames.
  void setZDataWindowSize(size_t windowSize) {mSender.setZDataWindowSize(windowSize);}
  uint16_t getZDataWindowSize() const {return mSender.getZDataWindowSize();}

  // To be called frequently to execute the state machine.
  // Note: Also a sender has to receive bytes from the receiver as per
  // ZModem protocol.
  // Important: You need to call this function often enough, so that it can
  // empty the receive buffer fast enough to avoid a receive buffer
  // overrun. However, the packets that a ZModem sender has to receive
  // from a ZModem receiver are relatively small.
  // Here is what KI says:
  // "The largest frame sent by a ZMODEM receiver to the sender during standard
  // operation is a HEX header frame consisting of exactly 21 bytes (or 20 bytes
  // if the sender does not require an XON character). (Exception: If the
  // receiver were to send an error message as part of a ZSTDERR extension or a
  // ZCOMMAND—which is almost never implemented in practice—a data subpacket of
  // up to 1,024 bytes could follow.)"
  ZSESSION_EVENT update();

  // Return a reference to a Capabilities object. That allows to change the
  // ZModem capabilities of this session, which will alter
  // the ZModem protocol options. Refer to the ZModem protocol spec.
  using ZSession::getOwnCapabilities;

  // The update() function has to be called frequently. You can limit
  // how many received bytes and how many bytes to send shall be
  // processed before the update function returns. If you have other
  // time critical tasks to do in your loop() function, you should give
  // a small number here.
  // If the RxBytesToProcess is set to 0, which is default,
  // the update function will not return before all available received
  // bytes are processed.
  // If the TxBytesToProcess is set to 0, which is default,
  // the update function will not return before all bytes that must be
  // be transmitted are processed.
  // In case the ioStream is of type Serial, the update() function
  // may not transmit all bytes it needs to transmit and return early
  // if there is currently no space in the transmit buffer of the Serial
  // port.
  using ZSession::setMaxTxBytesToProcessOnUpdate;
  using ZSession::getMaxTxBytesToProcess;
  using ZSession::setMaxRxBytesToProcessOnUpdate;
  using ZSession::getMaxRxBytesToProcess;

  // When the ioStream talks to a Telnet client, IacEscape must be
  // enabled: setIacEscape(true);
  using ZSession::setIacEscape;
  using ZSession::getIacEscape;

  using ZSession::getLogger;
};

} /* namespace ZModemNonBlocking */

#endif /* ZSENDER_ZSENDSESSION_H_ */

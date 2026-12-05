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

  // Connect the session to a communication stream.
  // ioStream can be a Serial port or any other derived Stream type object.
  // Returns true, if there is no ioStream already assigned. Otherwise
  // false. In the latter case the old ioStream must be removed first
  // by calling end().
  // When the ioStream talks to a Telnet client, IacEscape must be
  // enabled: setIacEscape(true);
  bool begin(Stream &ioStream);

  // Return true, if there is already an communication stream assigned.
  // Otherwise false;
  bool hasIoStream() const {return base_class_t::hasRxStream();}

  // Disconnect the ioStream from the session. Return true on success.
  // A pending transmission does reject the disconnection and false is
  // returned instead. update() must still be called frequently.
  // abortSession() could be called up front in case the file transmission
  // shall be stopped early.
  bool end();

  // Does the same as end(), but will not wait for a pending transmission.
  // Note: This is a last resort. It is recommended to first call
  // end(). If end() returned false, abortSession() shall be called.
  // After some timeout (e.g. 10seconds) end() can be called again.
  // kill() should only be called When the 2nd end() call still returned
  // false.
  void kill();

  // return true, if there is a file transmission in progress.
  bool isBusy() const;

  // Abort the current file transmission. The sender is informed that
  // the transmission is to be aborted. When the function returns,
  // there might still communication going on with the sender. Hence
  // the update function has still to be called within loop() until
  // the isBusy() call returns false.
  void abortSession();

  // Send a ZRINIT frame, so that the. TeraTerm Send dialog opens
  // in case TeraTerm it is is already connected. Note that the
  // update() function already has to be called frequently so that
  // the ZRINIT frame is transmitted over the wire.
  void send_ZRINIT() {mReceiver.send_ZRINIT();}

  // To be called frequently to execute the state machine.
  // Important: You need to call this function often enough, so that it can
  // empty the receive buffer fast enough to avoid a receive buffer
  // overrun. If you see receive buffer overruns happening, you can set
  // the 'own capabilities file buffer size' to value that is small
  // enough and tweak some other own capabilities flags:
  //    getOwnCapabilities().resetCANOVIO();
  //    getOwnCapabilities().resetCANFDX();
  // E.g. if the receive buffer is 128 bytes, you should set the
  // file buffer size to a value not larger than 128 minus 21. 21 is the
  // maximum size of a ZModem frame header.
  // E.g. the 'own capabilities file buffer size' can be set 100  via
  //    getOwnCapabilities().setFileBufferSize(100);
  ZReceiver::EVENT update();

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

#endif /* ZRECEIVER_ZRECEIVESESSION_H_ */

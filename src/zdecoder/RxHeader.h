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

#ifndef ZMODEMRXFRAMEBODY_H_
#define ZMODEMRXFRAMEBODY_H_



#include <stdint.h>
#include <stddef.h>

#include "zdecoder/RxHeader.h"
#include "zcommon/StateMachineState.h"
#include "zdecoder/ByteDecoder.h"
#include "zdecoder/RxHeaderIntro.h"
#include "zutilities/NibbleBuffer.h"
#include "zcommon/Header.h"
#include "zcommon/HeaderFormat.h"

namespace ZModemNonBlocking {

class ZSession;

class RxHeader {
public:
  enum STATE {
    RECEIVING_HEADER_BODY,
    RECEIVING_HEADER_TAIL
  };

  static const char* stateToText(const STATE& state);

  enum EVENT {
    NONE = 0,
    HEADER_RECEIVED,
    INVALID_HEADER_RECEIVED,
    HEADER_CRC_ERROR
  };

  static const char* eventToText(const EVENT& event);

  RxHeader();

  void setSession(ZSession *session);

  // The received header will be stored in passed reference header.
  // header contains only valid data, when returned EVENT is HEADER_RECEIVED
  EVENT onRx(const uint8_t received, Header& header);
  void abort();
  void jumpInto_RECEIVING_HEADER_BODY(HEADER_FORMAT headerFormat);

  const ZSession& getSession() const {return mState.getSession();}
  ZSession& getSession() {return mState.getSession();}
  void setHeaderFormat(HEADER_FORMAT headerFormat) {mHeader.setHeaderFormat(headerFormat);}

private:
  inline EVENT switchState(STATE state) {mState = state; return NONE;}
  inline EVENT keepState(EVENT event = NONE) const {return event;}
  EVENT reset(EVENT event);
  EVENT onTailCharReceived(const uint8_t decoded, Header& headerBody);

  size_t expectedByteCount();
  EVENT do_RECEIVING_BODY(const uint8_t received, Header& headerBody);
  EVENT do_RECEIVING_HEADER_TAIL(const uint8_t received, Header& headerBody);

  HEADER_FORMAT getHeaderFormat() const {return mHeader.getHeaderFormat();}

  StateMachineState<STATE> mState;

  ByteDecoder mByteDecoder;

  NibbleBuffer mNibbleBuffer;
  Header mHeader;

  size_t mTailCharCount;
};

} /* namespace ZModemNonBlocking */

#endif /* ZMODEMRXFRAMEBODY_H_ */

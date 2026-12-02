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

#ifndef ZMODEMRXFRAMEHEADER_H_
#define ZMODEMRXFRAMEHEADER_H_

#include "zcommon/StateMachineState.h"
#include "zdecoder/ByteDecoder.h"

namespace ZModemNonBlocking {

class ZSession;

class RxHeaderIntro {

public:
  enum STATE {
    IDLE,
    ZPAD1_RECEIVED,
    ZPAD2_RECEIVED,
    BIN_ZDLE_RECEIVED,
    HEX_ZDLE_RECEIVED
  };

  static const char* stateToText(const STATE& state);

  enum EVENT {
    NONE,
    BIN_CRC_16_RECEIVED,
    BIN_CRC_32_RECEIVED,
    HEX_CRC_16_RECEIVED,
    INVALID_INTRO_RECEIVED
  };

  static const char* eventToText(const EVENT& event);

  void abort() {reset(NONE);}
  RxHeaderIntro();

  void setSession(ZSession *session);

  EVENT onRx(const uint8_t received);

private:
  const ZSession& getSession() const {return mState.getSession();}
  ZSession& getSession() {return mState.getSession();}

  inline EVENT reset(EVENT event) {mState = IDLE; return event;}
  inline EVENT switchState(STATE state) {mState = state; return NONE;}
  inline EVENT keepState(EVENT event = NONE) const {return event;}
  EVENT do_IDLE(const uint8_t received);
  EVENT do_BIN_ZDLE_RECEIVED(const uint8_t received);
  EVENT do_HEX_ZDLE_RECEIVED(const uint8_t received);
  EVENT do_ZPAD1_RECEIVED(const uint8_t received);
  EVENT do_ZPAD2_RECEIVED(const uint8_t received);

  StateMachineState<STATE> mState;

};

} /* namespace ZModemNonBlocking */

#endif /* ZMODEMRXFRAMEHEADER_H_ */

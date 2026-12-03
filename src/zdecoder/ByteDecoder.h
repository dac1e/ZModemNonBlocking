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

#ifndef ZMODEMESCAPEDECODER_H_
#define ZMODEMESCAPEDECODER_H_

#include <stdint.h>
#include "zcommon/StateMachineState.h"

namespace ZModemNonBlocking {

class ZSession;

class ByteDecoder {
  ZSession* mSession;

  const ZSession& getSession() const {return *mSession;}
  ZSession& getSession() {return *mSession;}

public:
  enum EVENT {
    NONE, BYTE_RECEIVED, ZDLE_SEQUENCE_RECEIVED, ILLEGAL_ZDLE_SEQUENCE_RECEIVED
  };

  static const char* eventToText(const ByteDecoder::EVENT& event);

  enum STATE {
    RECEIVING_BYTE, RECEIVING_ESCAPED_BYTE
  };

  static const char* stateToText(const ByteDecoder::STATE& state);

  static const char* decodeEscapedByte(EVENT &event, const uint8_t received, uint8_t &decoded,
      const bool bEscapeAllControlCharacters);

  void abort() {reset(NONE);}
  ByteDecoder();

  void setSession(ZSession *session);

  EVENT onRx(const uint8_t received, uint8_t& decoded);

private:
  EVENT reset(const EVENT event) {mState = RECEIVING_BYTE; return event;}
  EVENT switchState(const STATE state);
  inline EVENT keepState(const EVENT event = NONE) const {return event;}

  EVENT do_RECEIVING_BYTE(const uint8_t received, uint8_t& decoded);
  EVENT do_RECEIVING_ESCAPED_BYTE(const uint8_t received, uint8_t& decoded);

  StateMachineState<STATE> mState;
};

} // namespace ZModemNonBlocking

#endif /* ZMODEMESCAPEDECODER_H_ */

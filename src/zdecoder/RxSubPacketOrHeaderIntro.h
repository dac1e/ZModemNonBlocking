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

#ifndef DECODER_ZMODEMRXSUBPACKET_H_
#define DECODER_ZMODEMRXSUBPACKET_H_

#include "zcommon/StateMachineState.h"
#include "zdecoder/ByteDecoder.h"
#include "zdecoder/RxHeaderIntro.h"
#include "zencoder/TxFrame.h"
#include "zcommon/HeaderFormat.h"
#include "zcommon/SubPacket.h"

class Session;

namespace ZModemNonBlocking {

class RxSubPacketOrHeaderIntro {
public:
  enum STATE {
    RECEIVING_DATA,
    RECEIVING_CRC
  };

  static const char* stateToText(const STATE& state);

  enum EVENT {
    NONE,
    SUBPACKET_RECEIVED,
    SUBPACKET_CRC_ERROR,
    INVALID_SUBPACKET_RECEIVED,

    // received header intro instead of an expected subpacket.
    BIN_CRC_16_HEADER_INTRO_RECEIVED,
    BIN_CRC_32_HEADER_INTRO_RECEIVED,
    HEX_CRC_16_HEADER_INTRO_RECEIVED
  };

  static const char* eventToText(const EVENT& event);

  RxSubPacketOrHeaderIntro(Stream* outputStream = nullptr);
  void saveHeader(const Header& header) {mSubPacket.saveHeader(header);}

  void setSession(ZSession *session);

  // The subPacket header will be stored in passed reference subPacket.
  // subPacket contains only valid data, when returned EVENT is SUBPACKET_RECEIVED
  EVENT onRx(const uint8_t received, SubPacket& subPacket);

  void reset() {mByteDecoder.reset(); reset_(NONE, true);}

private:
  const ZSession& getSession() const {return mState.getSession();}
  ZSession& getSession() {return mState.getSession();}

  inline EVENT keepState(EVENT event = NONE) const {return event;}
  EVENT reset_(EVENT event, const bool clearSubpacketHeader);
  inline EVENT switchState(STATE state) {mState = state; return NONE;}

  EVENT do_RECEIVING_DATA(const uint8_t received);
  EVENT do_RECEIVING_CRC(const uint8_t received, SubPacket& subPacket);

  StateMachineState<STATE> mState;
  ByteDecoder mByteDecoder;
  SubPacket mSubPacket;
  RxHeaderIntro mHeaderIntro;

};

} /* namespace ZModemNonBlocking */

#endif /* DECODER_ZMODEMRXSUBPACKET_H_ */

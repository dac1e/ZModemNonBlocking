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

#ifndef ZDECODER_RXFRAME_H_
#define ZDECODER_RXFRAME_H_

#include "zcommon/StateMachineState.h"
#include "zdecoder/RxHeader.h"
#include "zdecoder/RxSubPacketOrHeaderIntro.h"
#include "zencoder/TxFrame.h"
#include "zcommon/HeaderFormat.h"

namespace ZModemNonBlocking {

class HeaderBody;
class IFileHandling;
class ZSession;
class SubPacket;

class RxFrame {
public:
  enum STATE {
    RECEIVING_HEADER,
    RECEIVING_SUBPACKET_OR_HEADER_INTRO
  };

  static const char* stateToText(const STATE& state);

  enum EVENT {
    NONE,
    CORRUPTED_HEADER_RECEIVED,
    CORRUPTED_SUBPACKET_RECEIVED,

    // Frames without subpacket
    ZEOF_RECEIVED,
    ZACK_RECEIVED,
    ZNAK_RECEIVED,
    ZRPOS_RECEIVED,
    ZSKIP_RECEIVED,
    ZFERR_RECEIVED,
    ZFIN_RECEIVED,
    ZCOMPL_RECEIVED,
    ZABORT_RECEIVED,

    // Frames with subpacket
    ZFILE_RECEIVED,
    ZDATA_RECEIVED,
    ZCOMMAND_RECEIVED,
    ZSTDERR_RECEIVED
  };

  static const char* eventToText(const EVENT& event);

  RxFrame(const IFileHandling& fileHandling, Stream* outputStream = nullptr);
  void setOutputStream(Stream* outputStream) {mOutputStream = outputStream;}

  EVENT onRx(const uint8_t received, Header &header, SubPacket &subPacket,
    const bool bHandleAckResponse);

  size_t peerCapabilitiesUpdates() const {return mPeerCapabilitiesUpdateCounter;}
  void resetPeerCapabilitiesUpdate() {mPeerCapabilitiesUpdateCounter = 0;}

  const TxFrame& getTxFrame()const {return mTxFrame;}
  TxFrame& getTxFrame() {return mTxFrame;}

  const ZSession& getSession() const {return mState.getSession();}
  void setSession(ZSession *session);

  void reset();

private:
  ZSession& getSession_() {return mState.getSession();}


  EVENT reset_(EVENT event, Header &header);
  EVENT reset_(EVENT event);

  EVENT switchState_(STATE state);
  EVENT switchState_(STATE state, Header &header);

  EVENT onSubPacketReceived_(Header &header, SubPacket &subpacket, const bool bHandleAckResponse);
  EVENT onHeaderReceived_(Header &header);

  EVENT ensureSubPacketZACK_(const uint32_t zpx, const EVENT event, const bool bHandleAckResponse);
  EVENT ensureSubPacketZNAK_(const EVENT event, const bool bHandleAckResponse);

  EVENT do_RECEIVING_SUBPACKET_OR_HEADER_INTRO(const uint8_t received, Header &header, SubPacket &subPacket,
    const bool bHandleAckResponse);
  EVENT do_RECEIVING_HEADER(const uint8_t received, Header &header, const bool bHandleAckResponse);
  EVENT jumpInto_RECEIVING_HEADER(HEADER_FORMAT headerFormat);

  const IFileHandling& mFileHandling;
  StateMachineState<STATE> mState;

  RxSubPacketOrHeaderIntro mRxSubPacketOrHeaderIntro;
  SubPacket mSubPacket;

  RxHeader mRxHeader;
  Header mHeader;

  Stream* mOutputStream;
  TxFrame mTxFrame;

  size_t mPeerCapabilitiesUpdateCounter;
};

} /* namespace ZModemNonBlocking */

#endif /* ZDECODER_RXFRAME_H_ */

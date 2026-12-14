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

#include "zdecoder/RxSubPacketOrHeaderIntro.h"

#include "zcommon/ZSession.h"
#include "zcommon/HeaderFormat.h"
#include "zcommon/ZModemConstants.h"
#include "zlog/ZModemLogger.h"
#include "zlog/ZModemLogSources.h"

static constexpr uint32_t MY_LOG_SOURCE = ZModemNonBlocking::LOGSRC_RX_SUBPACKET;

namespace ZModemNonBlocking {

const char* RxSubPacketOrHeaderIntro::eventToText(const EVENT& event)
  {
    static const char *const szRxSubPacketEvent[] = {
        "NONE", "SUBPACKET_RECEIVED", "SUBPACKET_CRC_ERROR", "INVALID_SUBPACKET_RECEIVED",

        "BIN_CRC_16_HEADER_INTRO_RECEIVED", "BIN_CRC_32_HEADER_INTRO_RECEIVED",
        "HEX_CRC_16_HEADER_INTRO_RECEIVED", };
    return szRxSubPacketEvent[event];
  }

template<> const char* (*const StringableEnum<RxSubPacketOrHeaderIntro::EVENT>::mToString)(
  const RxSubPacketOrHeaderIntro::EVENT&) = RxSubPacketOrHeaderIntro::eventToText;

const char* RxSubPacketOrHeaderIntro::stateToText(const STATE& state)
  {
    static const char *const szRxFrameState[] = {
        "RECEIVING_DATA", "RECEIVING_CRC", };
    return szRxFrameState[state];
  }

template<> const char* (*const StringableEnum<RxSubPacketOrHeaderIntro::STATE>::mToString)(
  const RxSubPacketOrHeaderIntro::STATE&) = RxSubPacketOrHeaderIntro::stateToText;

template<> const uint32_t StateMachineState<RxSubPacketOrHeaderIntro::STATE>::mLogSource = MY_LOG_SOURCE;


RxSubPacketOrHeaderIntro::RxSubPacketOrHeaderIntro(Stream *outputStream) :
    mState(RECEIVING_DATA)
  {
  }

void RxSubPacketOrHeaderIntro::setSession(ZSession *session) {
  mState.setSession(session);
  mByteDecoder.setSession(session);
  mHeaderIntro.setSession(session);
}

RxSubPacketOrHeaderIntro::EVENT RxSubPacketOrHeaderIntro::onRx(const uint8_t received, SubPacket& subPacket) {
  const RxHeaderIntro::EVENT headerIntroEvent = mHeaderIntro.onRx(received);

  // The received header might be a ZACK, ZNAK frame, that shouldn't
  // close the subpacket sequence of a preceeding ZDATA frame. Hence
  // we pass false for the clearHeader parameter of reset().
  switch(headerIntroEvent) {
    case RxHeaderIntro::BIN_CRC_16_RECEIVED:
      subPacket.clear();
      return reset_(BIN_CRC_16_HEADER_INTRO_RECEIVED, false);
    case RxHeaderIntro::BIN_CRC_32_RECEIVED:
      subPacket.clear();
      return reset_(BIN_CRC_32_HEADER_INTRO_RECEIVED, false);
    case RxHeaderIntro::HEX_CRC_16_RECEIVED:
      subPacket.clear();
      return reset_(HEX_CRC_16_HEADER_INTRO_RECEIVED, false);
  }

  if(mSubPacket.getHeader().isValid()) {
    // There is a header for a subpacket
    switch(mState) {
      case RECEIVING_DATA:
        return do_RECEIVING_DATA(received);

      case RECEIVING_CRC:
        return do_RECEIVING_CRC(received, subPacket);
    }
    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledState, mState));
    // Although the header is already invalid, we clean it up here by
    // passing pass false for the clearHeader parameter of reset().
    return reset_(NONE, true);
  }
  return NONE;
}

ZModemNonBlocking::RxSubPacketOrHeaderIntro::EVENT RxSubPacketOrHeaderIntro::reset_(EVENT event,
  const bool clearSubpacketHeader)
  {
    mByteDecoder.reset();
    mHeaderIntro.abort();
    mSubPacket.clear();
    if(clearSubpacketHeader) {
      mSubPacket.clearHeader();
    }
    mState = RECEIVING_DATA;
    return event;
  }

RxSubPacketOrHeaderIntro::EVENT RxSubPacketOrHeaderIntro::do_RECEIVING_DATA(const uint8_t received) {
  uint8_t decoded;
  const ByteDecoder::EVENT byteEvent = mByteDecoder.onRx(received, decoded);
  switch(byteEvent) {
    case ByteDecoder::NONE:
      return keepState();

    case ByteDecoder::BYTE_RECEIVED: {
      mSubPacket.push(decoded);
      return keepState();
    }

    case ByteDecoder::ZDLE_SEQUENCE_RECEIVED: {
      if(isCrcNext(received)) {
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(byteEvent),
          dleSeqToText(received));
        mSubPacket.establishCrcPos(received);
        return switchState(RECEIVING_CRC);
      }

      ZMODEM_LOG_WARNING(MY_LOG_SOURCE, "invalid ZDLE in subpacket", ByteDecoder::eventToText(byteEvent));
      // We stay conservative and do not clear the subpacket's associated frame
      // header by passing false for the clearHeader parameter of reset().
      return reset_(INVALID_SUBPACKET_RECEIVED, false);
    }

    case ByteDecoder::ILLEGAL_ZDLE_SEQUENCE_RECEIVED: {
      // We stay conservative and do not clear the subpacket's associated frame
      // header by passing false for the clearHeader parameter of reset().
      return reset_(INVALID_SUBPACKET_RECEIVED, false);
    }
  }

  ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledEvent, byteEvent));
  return reset_(NONE, true);
}

RxSubPacketOrHeaderIntro::EVENT RxSubPacketOrHeaderIntro::do_RECEIVING_CRC(const uint8_t received, SubPacket& subPacket) {
  uint8_t decoded;
  const ByteDecoder::EVENT byteEvent = mByteDecoder.onRx(received, decoded);
  switch(byteEvent) {
    case ByteDecoder::NONE:
      return keepState();

    case ByteDecoder::BYTE_RECEIVED: {
      mSubPacket.push(decoded);
      if(mSubPacket.isCrcReceived()) {
        const bool bCrcOk = mSubPacket.isCrcOk();
        const EVENT result = bCrcOk ? SUBPACKET_RECEIVED : SUBPACKET_CRC_ERROR;

        if (bCrcOk) {
          subPacket.move(mSubPacket);
          // Increment for the next associated subpacket.
          mSubPacket.getHeader().incrementSubPacketIndex();
          return reset_(result, not isFrameContinued(mSubPacket.getCrcDleSequence()));
        }

        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum("subpacket crc error", byteEvent));
        // We stay conservative and do not clear the subpacket's associated frame
        // header by passing false for the clearHeader parameter of reset().
        return reset_(result, false);
      }
      return keepState();
    }

    case ByteDecoder::ILLEGAL_ZDLE_SEQUENCE_RECEIVED: {
      ZMODEM_LOG_WARNING(MY_LOG_SOURCE, __FUNCTION__, "illegal ZDLE in crc",
        ByteDecoder::eventToText(byteEvent));
      // We stay conservative and do not clear the subpacket's associated frame
      // header by passing false for the clearHeader parameter of reset().
      return reset_(INVALID_SUBPACKET_RECEIVED, false);
    }

    case ByteDecoder::ZDLE_SEQUENCE_RECEIVED: {
      ZMODEM_LOG_WARNING(MY_LOG_SOURCE, __FUNCTION__, "invalid ZDLE in crc",
        ByteDecoder::eventToText(byteEvent));
      // We stay conservative and do not clear the subpacket's associated frame
      // header by passing false for the clearHeader parameter of reset().
      return reset_(INVALID_SUBPACKET_RECEIVED, false);
    }
  }

  ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledEvent, byteEvent));
  return reset_(NONE, true);
}

} /* namespace ZModemNonBlocking */

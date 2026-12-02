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

#include "zdecoder/ByteDecoder.h"

#include "zcommon/ZSession.h"
#include "zcommon/ZModemConstants.h"
#include "zlog/ZModemLogSources.h"
#include "zlog/ZModemLogger.h"

namespace ZModemNonBlocking {

const char* const szWarnDroppingUnescapedChar = "dropping unescaped ctrl char";

const char* ByteDecoder::eventToText(const ByteDecoder::EVENT& event) {
  static const char *const szByteEvent[] = {
      "NONE",
      "BYTE_RECEIVED",
      "ZDLE_SEQUENCE_RECEIVED",
      "ILLEGAL_ZDLE_SEQUENCE_RECEIVED",
  };
  return szByteEvent[event];
}

template<> const char* (*const StringableEnum<ByteDecoder::EVENT>::mToString)(const ByteDecoder::EVENT&) = ByteDecoder::eventToText;

const char* ByteDecoder::stateToText(const ByteDecoder::STATE &state)
  {
    static const char *const szByteState[] = {
        "RECEIVING_BYTE", "RECEIVING_ESCAPED_BYTE" };
    return szByteState[state];
  }

template<> const char* (*const StringableEnum<ByteDecoder::STATE>::mToString)(const ByteDecoder::STATE&) = ByteDecoder::stateToText;

template<> const uint32_t StateMachineState<ByteDecoder::STATE>::mLogSource = LOGSRC_BYTE_DECODER;

ByteDecoder::ByteDecoder() :
    mSession(nullptr), mState(RECEIVING_BYTE)
  {
  }

void ByteDecoder::setSession(ZSession *session)
  {
    mState.setSession(session);
    mSession = session;
  }

inline ZModemNonBlocking::ByteDecoder::EVENT ByteDecoder::switchState(const STATE state)
  {
    mState = state;
    return NONE;
  }

ByteDecoder::EVENT ByteDecoder::do_RECEIVING_BYTE(const uint8_t received, uint8_t &decoded)
  {
    switch(received) {
      case ZDLE:
        return switchState(RECEIVING_ESCAPED_BYTE);
      case XON:
      case (XON | 0x80):
        /* XON is frequently dropped as it appears often after a frame header, so we issue an info only. */
        ZMODEM_LOG_DEBUG(LOGSRC_BYTE_DECODER, "dropping flow ctrl char", received);
        return keepState();

      case XOFF:
      case (XOFF | 0x80): {
        ZMODEM_LOG_WARNING(LOGSRC_BYTE_DECODER, "dropping flow ctrl char", received);
        return keepState();
      }
      default:
        /*
         * if all control characters should be escaped
         * and this one wasn't then its spurious and
         * should be dropped.
         */
        if(getSession().isEscapeAllControlCharacters() && (received & 0x60) == 0) {
          ZMODEM_LOG_WARNING(LOGSRC_BYTE_DECODER, szWarnDroppingUnescapedChar, received);
          return keepState();
        }
        /*
         * normal character; return it.
         */
        decoded = received;
        return keepState(BYTE_RECEIVED);
    }
  }

const char* ByteDecoder::decodeEscapedByte(ByteDecoder::EVENT &event, const uint8_t received,
  uint8_t &decoded, const bool bEscapeAllControlCharacters)
  {
    switch(received) {
      case ZDLE:
      case XON:
      case (XON | 0x80):
      case XOFF:
      case (XOFF | 0x80):
        event = ByteDecoder::NONE;
        return "dropping escaped flow ctrl char";
      case ZCRCE:
      case ZCRCG:
      case ZCRCQ:
      case ZCRCW:
        decoded = received;
        event = ByteDecoder::ZDLE_SEQUENCE_RECEIVED;
        return nullptr;
      case ZRUB0:
        decoded = 0x7f;
        event = ByteDecoder::BYTE_RECEIVED;
        return nullptr;
      case ZRUB1:
        decoded = 0xff;
        event = ByteDecoder::BYTE_RECEIVED;
        return nullptr;
    }

    if(bEscapeAllControlCharacters && (received & 0x60) == 0) {
      /*
       * a not escaped control character;
       * probably something from a network.
       * just drop it.
       */
      event = ByteDecoder::NONE;
      return szWarnDroppingUnescapedChar;
    }

    /*
     * legitimate escape sequence.
     * rebuild the original and return it.
     */
    if((received & 0x60) == 0x40) {
      decoded = received ^ 0x40;
      event = ByteDecoder::BYTE_RECEIVED;
      return nullptr;
    }

    event = ByteDecoder::ILLEGAL_ZDLE_SEQUENCE_RECEIVED;
    return "Illegal sequence: ZDLE ";
  }

ByteDecoder::EVENT ByteDecoder::do_RECEIVING_ESCAPED_BYTE(const uint8_t received, uint8_t &decoded)
  {
    EVENT event;
    const char *const logMessage = decodeEscapedByte(event, received, decoded,
      getSession().isEscapeAllControlCharacters());
    if(logMessage) {
      ZMODEM_LOG_WARNING(LOGSRC_BYTE_DECODER, logMessage, received);
      if(event == ILLEGAL_ZDLE_SEQUENCE_RECEIVED) {
        return reset(NONE);
      }
      return keepState();
    }
    return reset(event);
  }

ByteDecoder::EVENT ByteDecoder::onRx(const uint8_t received, uint8_t &decoded)
  {
    switch(mState) {
      case RECEIVING_ESCAPED_BYTE:
        return do_RECEIVING_ESCAPED_BYTE(received, decoded);

      case RECEIVING_BYTE:
        return do_RECEIVING_BYTE(received, decoded);
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledState, mState));
    return reset(NONE);
  }

} // namespace ZModemNonBlocking

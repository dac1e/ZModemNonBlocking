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

#include "zdecoder/RxHeader.h"

#include "zcommon/ZSession.h"
#include "zdecoder/RxHeaderIntro.h"
#include "zutilities/hexBin.h"
#include "zcommon/Capabilities.h"
#include "zcommon/ZModemConstants.h"
#include "zlog/ZModemLogSources.h"
#include "zlog/ZModemLogger.h"

static constexpr uint32_t MY_LOG_SOURCE = ZModemNonBlocking::LOGSRC_RX_HEADER;

namespace ZModemNonBlocking {

static const char* const szInvalidHeaderCrcWarn = "invalid header crc";

const char* RxHeader::eventToText(const RxHeader::EVENT& event)
  {
    static const char *const szRxHeaderEvent[] = {
        "NONE", "HEADER_RECEIVED",
        "INVALID_HEADER_RECEIVED",
        "HEADER_CRC_ERROR",
    };
    return szRxHeaderEvent[event];
  }

template<> const char* (*const StringableEnum<RxHeader::EVENT>::mToString)(const RxHeader::EVENT&) = RxHeader::eventToText;

const char* RxHeader::stateToText(const RxHeader::STATE& state)
  {
    static const char *const szRxFrameState[] = {
        "RECEIVING_HEADER_BODY",
        "RECEIVING_HEADER_TAIL",
    };
    return szRxFrameState[state];
  }

template<> const char* (*const StringableEnum<RxHeader::STATE>::mToString)(
  const RxHeader::STATE&) = RxHeader::stateToText;

template<> const uint32_t StateMachineState<RxHeader::STATE>::mLogSource = MY_LOG_SOURCE;

RxHeader::RxHeader() :
    mState(RECEIVING_HEADER_BODY), mTailCharCount(0)
  {
  }

void RxHeader::setSession(ZSession *session)
  {
    mState.setSession(session);
    mByteDecoder.setSession(session);
  }

RxHeader::EVENT RxHeader::onRx(const uint8_t received, Header &header)
  {
    switch(mState) {
      case RECEIVING_HEADER_BODY:
        return do_RECEIVING_BODY(received, header);

      case RECEIVING_HEADER_TAIL:
        return do_RECEIVING_HEADER_TAIL(received, header);
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledState, mState));
    return reset(NONE);
  }

RxHeader::EVENT RxHeader::do_RECEIVING_HEADER_TAIL(const uint8_t received, Header &header)
  {
    uint8_t decoded;
    const ByteDecoder::EVENT rxByteEvent = mByteDecoder.onRx(received, decoded);
    switch(rxByteEvent) {

      case ByteDecoder::NONE:
        return keepState();

      case ByteDecoder::ZDLE_SEQUENCE_RECEIVED: {
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, "invalid header received", received);
        return reset(INVALID_HEADER_RECEIVED);
      }

      case ByteDecoder::BYTE_RECEIVED:
        return onTailCharReceived(decoded, header);

    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledEvent, rxByteEvent));
    return reset(NONE);
  }

RxHeader::EVENT RxHeader::do_RECEIVING_BODY(const uint8_t received, Header &header)
  {
    uint8_t decoded;
    const ByteDecoder::EVENT rxByteEvent = mByteDecoder.onRx(received, decoded);
    switch(rxByteEvent) {
      case ByteDecoder::NONE:
        return keepState();

      case ByteDecoder::ZDLE_SEQUENCE_RECEIVED: {
        // return the header, even if it is invalid. The header is required for sending ZNAK
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, "invalid ZDLE in header", decoded);
        header = mHeader;
        return reset(INVALID_HEADER_RECEIVED);
      }

      case ByteDecoder::BYTE_RECEIVED: {
        if(getHeaderFormat() == HEADER_FORMAT::HEX16) {
          ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(rxByteEvent), static_cast<char>(decoded));
          if(mNibbleBuffer.push(decoded)) {
            const uint8_t bin = hexToBin(mNibbleBuffer.upperNibble(), mNibbleBuffer.lowerNibble());
            ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(rxByteEvent), " push hexToBin", bin);
            mHeader.push(bin);
          }
        } else {
          ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(rxByteEvent), " push decoded", decoded);
          mHeader.push(decoded);
        }

        if(mHeader.size() < expectedByteCount()) {
          return keepState();
        }

        if(getHeaderFormat() == HEADER_FORMAT::HEX16) {
          return switchState(RECEIVING_HEADER_TAIL);
        }

        /* return the header, even if it is invalid. The header is required for sending ZACK and ZNAK */
        header = mHeader;

        const bool bCrcOk = mHeader.isCrcOk();
        const EVENT event = bCrcOk ?
            HEADER_RECEIVED : HEADER_CRC_ERROR;
        if(bCrcOk && (getHeaderFormat() == HEADER_FORMAT::BIN32)) {
          Capabilities &peerCapabilities = getSession().getPeerCapabilities();
          peerCapabilities.setCANFC32();
        }

        if(not bCrcOk) {
          ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szInvalidHeaderCrcWarn, rxByteEvent));
        }
        return reset(event);
      }
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledEvent, rxByteEvent));
    return reset(NONE);
  }

void RxHeader::abort()
  {
    mByteDecoder.abort();
    reset(NONE);
  }

void RxHeader::jumpInto_RECEIVING_HEADER_BODY(HEADER_FORMAT headerFormat)
  {
    mByteDecoder.abort();
    mState = RECEIVING_HEADER_BODY;
    mTailCharCount = 0;
    mNibbleBuffer.clear();
    mHeader.clear(headerFormat);
  }

ZModemNonBlocking::RxHeader::EVENT RxHeader::reset(EVENT event)
  {
    mState = RECEIVING_HEADER_BODY;
    mTailCharCount = 0;
    mNibbleBuffer.clear();
    mHeader.clear();
    return event;
  }

ZModemNonBlocking::RxHeader::EVENT RxHeader::onTailCharReceived(const uint8_t tailChar, Header &header)
  {
    switch(mTailCharCount) {
      case 0:
        switch(tailChar) {
          case (CR | 0x80):
          case CR:
            mTailCharCount++;
            return keepState();

          case (LF | 0x80): {
            case LF:
            /* return the header, even if it is invalid. The header is required for sending ZACK and ZNAK */
            header = mHeader;
            const bool bCrcOk = mHeader.isCrcOk();
            if(not bCrcOk) {
              ZMODEM_LOG_WARNING(MY_LOG_SOURCE, szInvalidHeaderCrcWarn, mTailCharCount);
            }
            return reset(bCrcOk ?
                HEADER_RECEIVED : HEADER_CRC_ERROR);
          }
        }
        break;

      case 1:
        switch(tailChar) {
          case (LF | 0x80):
          case LF:
            /* return the header, even if it is invalid. The header is required for sending ZACK and ZNAK */
            header = mHeader;
            const bool bCrcOk = mHeader.isCrcOk();
            if(not bCrcOk) {
              ZMODEM_LOG_WARNING(MY_LOG_SOURCE, szInvalidHeaderCrcWarn, mTailCharCount);
            }
            return reset(bCrcOk ?
                HEADER_RECEIVED : HEADER_CRC_ERROR);
        }
        break;
    }

    return reset(INVALID_HEADER_RECEIVED);
  }

size_t RxHeader::expectedByteCount()
  {
    switch(getHeaderFormat()) {
      case HEADER_FORMAT::HEX16:
      case HEADER_FORMAT::BIN16:
        return 7;

      case HEADER_FORMAT::BIN32:
        return 9;
    }

    return 0;
  }

} /* namespace ZModemNonBlocking */

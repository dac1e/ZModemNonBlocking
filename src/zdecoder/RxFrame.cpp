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

#include "zdecoder/RxFrame.h"

#include "zcommon/ZSession.h"
#include "zfilesys/IFileHandling.h"
#include "zcommon/Capabilities.h"
#include "zcommon/ZModemConstants.h"
#include "zlog/ZModemLogSources.h"
#include "zlog/ZModemLogger.h"
#include "zutilities/StringableEnum.h"

static constexpr uint32_t MY_LOG_SOURCE = ZModemNonBlocking::LOGSRC_RX_FRAME;

namespace ZModemNonBlocking {

static const char* const szUnhandledFrameType = "unhandled frame type";
static const char* const szRxHeaderEventName = "rxHeaderEvent";
static const char* const szRxSubPacketEventName = "rxSubPacketEvent";

const char* RxFrame::eventToText(const RxFrame::EVENT& event)
  {
    static const char* const szRxFrameEvent[] = {
      "NONE",
      "CORRUPTED_HEADER_RECEIVED",
      "CORRUPTED_SUBPACKET_RECEIVED",

      // Frames without subpacket
      "ZEOF_RECEIVED",
      "ZACK_RECEIVED",
      "ZNAK_RECEIVED",
      "ZRPOS_RECEIVED",
      "ZSKIP_RECEIVED",
      "ZFERR_RECEIVED",
      "ZFIN_RECEIVED",
      "ZCOMPL_RECEIVED",
      "ZABORT_RECEIVED",

      // Frames with subpacket
      "ZFILE_RECEIVED",
      "ZDATA_RECEIVED",
      "ZCOMMAND_RECEIVED",
      "ZSTDERR_RECEIVED",
  };
  return szRxFrameEvent[event];
}

template<> const char* (*const StringableEnum<RxFrame::EVENT>::mToString)(const RxFrame::EVENT&) = RxFrame::eventToText;

const char* RxFrame::stateToText(const RxFrame::STATE& state)
  {
    static const char *const szRxFrameState[] = {
        "RECEIVING_HEADER", "RECEIVING_SUBPACKET_OR_HEADER_INTRO" };
    return szRxFrameState[state];
  }

template<> const char* (*const StringableEnum<RxFrame::STATE>::mToString)(const RxFrame::STATE&) = RxFrame::stateToText;

template<> const uint32_t StateMachineState<RxFrame::STATE>::mLogSource = MY_LOG_SOURCE;

RxFrame::RxFrame(const IFileHandling &fileHandling, Stream *outputStream) :
    mFileHandling(fileHandling), mState(RECEIVING_SUBPACKET_OR_HEADER_INTRO),
    mOutputStream(outputStream), mPeerCapabilitiesUpdateCounter(0)
  {
  }

void RxFrame::setSession(ZSession *session)
  {
    mState.setSession(session);
    mRxHeader.setSession(session);
    mTxFrame.setSession(session);
    mRxSubPacketOrHeaderIntro.setSession(session);
  }

RxFrame::EVENT RxFrame::onRx(const uint8_t received, Header &header, SubPacket &subPacket,
  const bool bHandleAckResponse)
  {
    switch(mState) {
      case RECEIVING_HEADER:
        return do_RECEIVING_HEADER(received, header, bHandleAckResponse);

      case RECEIVING_SUBPACKET_OR_HEADER_INTRO:
        return do_RECEIVING_SUBPACKET_OR_HEADER_INTRO(received, header, subPacket, bHandleAckResponse);
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledState, mState));
    return reset(NONE);
  }

inline RxFrame::EVENT RxFrame::ensureSubPacketZACK(const uint32_t zpx, const EVENT event,
  const bool bHandleAckResponse)
  {
    if (bHandleAckResponse) {
      const uint8_t crcDleSeq = mSubPacket.getCrcDleSequence();
      if (isZackExpected(crcDleSeq)) {
        ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE,
          make_StringableEnum("ZACK as reaction upon", event), zpx);
        mTxFrame.send_ZACK(zpx);
      }
    }
    return event;
  }

inline RxFrame::EVENT RxFrame::ensureSubPacketZNAK(const EVENT event, const bool bHandleAckResponse)
  {
    // In case of a ZDATA subpacket the response will not be handled here (bHandleAckResponse = false).
    if (bHandleAckResponse) {
      // We respond with a ZNAK, independent of the received ZDLE sequence (ZACK expected or not)
      // of the subpacket.
      // All non ZDATA subpackets end anyway with ZCRW according to ZModem specification.
      ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum("send_ZNAK() as reaction upon", event));
      mTxFrame.send_ZNAK();
    }
    return event;
  }

RxFrame::EVENT RxFrame::do_RECEIVING_HEADER(const uint8_t received, Header &header,
  const bool bHandleAckResponse)
  {
    const RxHeader::EVENT rxHeaderEvent = mRxHeader.onRx(received, mHeader);

    switch (rxHeaderEvent) {
      case RxHeader::INVALID_HEADER_RECEIVED:
      case RxHeader::HEADER_CRC_ERROR: {
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szRxHeaderEventName, rxHeaderEvent));
        if (bHandleAckResponse) {
          ZMODEM_LOG_DEBUG(MY_LOG_SOURCE,
              make_StringableEnum("send_ZNAK() as reaction upon", rxHeaderEvent));
          mTxFrame.send_ZNAK();
        }
        return reset(CORRUPTED_HEADER_RECEIVED);
      }

      case RxHeader::HEADER_RECEIVED: {
        return onHeaderReceived(header);
      }

      case RxHeader::NONE:
        return keepState();
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledEvent, rxHeaderEvent));
    return reset(NONE);
  }

RxFrame::EVENT RxFrame::do_RECEIVING_SUBPACKET_OR_HEADER_INTRO(const uint8_t received, Header &header,
  SubPacket &subPacket, const bool bHandleAckResponse)
  {
    const RxSubPacketOrHeaderIntro::EVENT rxSubPacketEvent = mRxSubPacketOrHeaderIntro.onRx(received, mSubPacket);

    switch(rxSubPacketEvent) {
      case RxSubPacketOrHeaderIntro::INVALID_SUBPACKET_RECEIVED:
      case RxSubPacketOrHeaderIntro::SUBPACKET_CRC_ERROR: {
        // Note: Here we send or do not send a ZNAK frame, according to the sub packet's ZDLE CRC sequence.
        // The caller may react with a ZRPOS frame.
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szRxSubPacketEventName, rxSubPacketEvent));
        return ensureSubPacketZNAK(CORRUPTED_SUBPACKET_RECEIVED, bHandleAckResponse);
      }

      case RxSubPacketOrHeaderIntro::SUBPACKET_RECEIVED: {
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxSubPacketEventName, rxSubPacketEvent),
          dleSeqToSemantics(mSubPacket.getCrcDleSequence()));
        const EVENT result = onSubPacketReceived(header, subPacket, bHandleAckResponse);

        if(isFrameContinued(mSubPacket.getCrcDleSequence())) {
          return result;
        }
        return reset(result);
      }

      case RxSubPacketOrHeaderIntro::BIN_CRC_16_HEADER_INTRO_RECEIVED:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxSubPacketEventName, rxSubPacketEvent));
        return jumpInto_RECEIVING_HEADER(HEADER_FORMAT::BIN16);

      case RxSubPacketOrHeaderIntro::BIN_CRC_32_HEADER_INTRO_RECEIVED:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxSubPacketEventName, rxSubPacketEvent));
        return jumpInto_RECEIVING_HEADER(HEADER_FORMAT::BIN32);

      case RxSubPacketOrHeaderIntro::HEX_CRC_16_HEADER_INTRO_RECEIVED:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxSubPacketEventName, rxSubPacketEvent));
        return jumpInto_RECEIVING_HEADER(HEADER_FORMAT::HEX16);

      case RxSubPacketOrHeaderIntro::NONE:
        return keepState();
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledEvent, rxSubPacketEvent));
    return reset(NONE);
  }

RxFrame::EVENT RxFrame::onHeaderReceived(Header &header)
  {
    const FRAME_TYPE ftype = mHeader.getFrameType();

    // Frames that come with a subpacket:
    if(ftypeHasSubPacket(ftype)) {
      ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));
      // Subpackets fill follow. Hence we save the associated header.
      ZMODEM_ASSERT(mHeader.subPacketIndex() == 0);
      mRxSubPacketOrHeaderIntro.saveHeader(mHeader);
      return switchState(RECEIVING_SUBPACKET_OR_HEADER_INTRO, header);
    }

    // Frames that come without subpacket:
    switch (ftype) {
      case ZCHALLENGE:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "respond_ZCHALLANGE()");
        mTxFrame.respond_ZCHALLANGE(mHeader);
        return reset(NONE);

      case ZFREECNT:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));

        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "respond_ZFREECNT()", mFileHandling.fileSystemCurrentFreeBytes());
        mTxFrame.respond_ZFREECNT(mFileHandling.fileSystemCurrentFreeBytes());
        return reset(NONE);

      case ZRINIT: {
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));
        Capabilities &peerCapabilities = getSession().getPeerCapabilities();
        peerCapabilities.setFlags(mHeader[ZF0], mHeader[ZF1]);
        peerCapabilities.setFileBufferSize(mHeader[ZP0], mHeader[ZP1]);
        mPeerCapabilitiesUpdateCounter++;
        return reset(NONE, header);
      }

      case ZRQINIT: {
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));

        char zf[15];
        char zp[15];
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, getSession().getOwnCapabilities().zfToString(zf),
          getSession().getOwnCapabilities().zpToString(zp), "send_ZRINIT()");

        mTxFrame.send_ZRINIT(HEADER_FORMAT::HEX16);
        return reset(NONE);
      }

      case ZEOF:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype), mHeader.getFilePos());
        return reset(ZEOF_RECEIVED, header);

      case ZFIN:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));
        return reset(ZFIN_RECEIVED, header);

      case ZCOMPL:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));
        return reset(ZCOMPL_RECEIVED, header);

      case ZABORT:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));
        return reset(ZABORT_RECEIVED, header);

      case ZACK:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype), mHeader.getFilePos());
        return reset(ZACK_RECEIVED, header);

      case ZNAK:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));
        return reset(ZNAK_RECEIVED, header);

      case ZRPOS:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype), mHeader.getFilePos());
        return reset(ZRPOS_RECEIVED, header);

      case ZSKIP:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));
        return reset(ZSKIP_RECEIVED, header);

      case ZFERR:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));
        return reset(ZFERR_RECEIVED, header);

      default:
        break;
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledFrameType, ftype));
    return NONE;
  }

inline ZModemNonBlocking::RxFrame::EVENT RxFrame::jumpInto_RECEIVING_HEADER(HEADER_FORMAT headerFormat)
  {
    mRxHeader.jumpInto_RECEIVING_HEADER_BODY(headerFormat);
    return switchState(RECEIVING_HEADER);
  }

inline ZModemNonBlocking::HEADER_FORMAT RxFrame::headerToSubPacketCrcFormat()
  {
    return subPacketCrcFormat(mHeader.getHeaderFormat());
  }

inline ZModemNonBlocking::RxFrame::EVENT RxFrame::reset(EVENT event, Header &header)
  {
    header = mHeader;
    return reset(event);
  }

ZModemNonBlocking::RxFrame::EVENT RxFrame::reset(EVENT event)
  {
    mState = RECEIVING_SUBPACKET_OR_HEADER_INTRO;
    mSubPacket.clear();
    mHeader.clear();
    return event;
  }

inline ZModemNonBlocking::RxFrame::EVENT RxFrame::switchState(STATE state, Header &header)
  {
    header = mHeader;
    return switchState(state);
  }

inline ZModemNonBlocking::RxFrame::EVENT RxFrame::switchState(STATE state)
  {
    mState = state;
    return NONE;
  }

inline ZModemNonBlocking::RxFrame::EVENT RxFrame::keepState(EVENT event, Header &header) const
  {
    header = mHeader;
    return event;
  }

inline ZModemNonBlocking::RxFrame::EVENT RxFrame::keepState(EVENT event) const
  {
    return event;
  }

RxFrame::EVENT RxFrame::onSubPacketReceived(Header &header, SubPacket &subPacket, const bool bHandleAckResponse)
  {
    const FRAME_TYPE ftype = mSubPacket.getFrameType();
    switch (ftype) {

      case ZSINIT: {
        Capabilities &peerCapabilities = getSession().getPeerCapabilities();
        if (peerCapabilities.setAttn(mSubPacket.data(), mSubPacket.crcPos())) {
          return ensureSubPacketZACK(0 /* ZACK upon ZSINIT contains 0 for ZP0..ZP3 */, NONE,
            bHandleAckResponse);
        }
        // Do not bother the upper layer with this event.
        return ensureSubPacketZNAK(NONE, bHandleAckResponse);
      }

        // ZCHALLENGE frames do not carry a subpacket. But we handle it here anyway
        // to be on the safe side.
      case ZCHALLENGE:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));

        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "respond_ZCHALLANGE()");
        mTxFrame.respond_ZCHALLANGE(mHeader);
        return (NONE); // Do not bother the upper layer with this event.

        // ZFREECNT frames do not carry a subpacket. But we handle it here anyway
        // to be on the safe side.
      case ZFREECNT:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(RxHeader::HEADER_RECEIVED),
          make_StringableEnum("frame type", ftype));

        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "respond_ZFREECNT()", mFileHandling.fileSystemCurrentFreeBytes());
        mTxFrame.respond_ZFREECNT(mFileHandling.fileSystemCurrentFreeBytes());
        return (NONE); // Do not bother the upper layer with this event.

      case ZFILE:
        // Pass the subpacket and header to the upper layer.
        subPacket.move(mSubPacket);
        header = subPacket.getHeader();
        // ZFILE is an exception. Never respond with ZACK on a ZFILE frame.
        // So we don't call ensureSubPacketZACK() here.
        return ZFILE_RECEIVED;

      case ZDATA:
        // Pass the subpacket and to the upper layer.
        subPacket.move(mSubPacket);
        header = subPacket.getHeader();
        // ZACK upon ZDATA contains current file position for ZP0..ZP3
        return ensureSubPacketZACK(getSession().getFilePos(), ZDATA_RECEIVED, bHandleAckResponse);
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledFrameType, ftype));
    return NONE;
  }

} /* namespace ZModemNonBlocking */

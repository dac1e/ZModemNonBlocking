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

#include "zreceiver/ZReceiver.h"

#include "zarduino_dependencies/arduinoMillis.h"
#include "zdecoder/ZfileSubPacketParser.h"
#include "zcommon/ZModemConstants.h"
#include "zcommon/ZSession.h"
#include "zlog/ZModemLogSources.h"
#include "zfilesys/IFileHandling.h"

static constexpr uint32_t MY_LOG_SOURCE = ZModemNonBlocking::LOGSRC_RECEIVER;

namespace ZModemNonBlocking {

const char* const szUnhandledOverwriteLogic = "unhandled overwrite logic";
const char* const szRxReceiverEventName = "receiverEvent";
const char* const szRxFrameEventName = "rxFrameEvent";

const char* ZReceiver::eventToText(const ZReceiver::EVENT& event) {
  static const char* const szReceiverEvent[] = {
    "NONE",
    "SESSION_FINISHED",
    "SESSION_ABORTED",
    "SESSION_ABORTED_BY_RETRY_COUNTER",
    "SESSION_ABORTED_BY_PEER",
    "SESSION_ABORTED_BY_DISK_FULL",

    "FILE_SKIPPED",
    "FILE_TRANSFER_STARTED",
    "FILE_DATA_WRITTEN",
    "FILE_TRANSFER_COMPLETED",
    "FILE_BATCH_COMPLETED",
    "FATAL_FILE_ERROR",
    "UNEXPECTED_FRAME",
    "CORRUPTED_FRAME_RECEIVED",
    "ATTN_RECEIVED",
  };

  return szReceiverEvent[event];
}

template<> const char* (*const StringableEnum<ZReceiver::EVENT>::mToString)(const ZReceiver::EVENT&) = ZReceiver::eventToText;

const char* ZReceiver::stateToText(const ZReceiver::STATE& state) {
  static const char* const szReceiverState[] = {
      "WAITING_FOR_ZFILE",
      "RECEIVING_ZDATA",
      "WAITING_FOR_TX_FIFO_EMPTY",
      "WAITING_FOR_OO",
  };

  return szReceiverState[state];
}

template<> const char* (*const StringableEnum<ZReceiver::STATE>::mToString)(
  const ZReceiver::STATE&) = ZReceiver::stateToText;

template<> const uint32_t StateMachineState<ZReceiver::STATE>::mLogSource = MY_LOG_SOURCE;

ZReceiver::ZReceiver(const IWriteFileHandling &writeFileHandling) :
    mWriteFileHandling(writeFileHandling), mSession(nullptr), mState(WAITING_FOR_ZFILE),
    mRxFrame(writeFileHandling), mZRINIT_RepeatPeriod(ZRINIT_REPEAT_PERIOD),
    mZRPOS_RepeatPeriod(ZRPOS_REPEAT_PERIOD), mTimerActive(false), mTimer(0),
    mRetryCounter(MAX_RETRIES), mOOCounter(0), mSessionClosureEvent(SESSION_FINISHED)
  {
  }

void ZReceiver::setSession(ZSession *session)
  {
    mSession = session;
    mState.setSession(session);
    mRxFrame.setSession(session);
  }

ZReceiver::EVENT ZReceiver::beginFileTransfer(const char *const szFilePath, file_pos_t startPos,
  file_pos_t expectedFileLen, const ZfileSubPacketParser &subPacketParser)
  {
    ReceiveState &receiveState = getReceiveState();
    ZMODEM_ASSERT(not receiveState.getFileHandle());
    const bool bFileExists = mWriteFileHandling.exists(szFilePath) ?
        true : mWriteFileHandling.createFile(szFilePath, subPacketParser.getFileMode());
    if(bFileExists) {
      receiveState.setFileHandle(mWriteFileHandling.open(szFilePath, startPos, true));
    }

    if(not receiveState.getFileHandle()) {
      ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "send_ZFERR(), cannot open file", szFilePath);
      getTxFrame().send_ZFERR(HEADER_FORMAT::HEX16);
      return FATAL_FILE_ERROR;
    }

    mWriteFileHandling.fixLastModified(szFilePath, subPacketParser.getModificationTime());
    receiveState.setFilePath(szFilePath);
    receiveState.mExpectedFileLen = expectedFileLen;
    receiveState.mStartPos = startPos;
    receiveState.mBusy = true;
    ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, "send_ZRPOS()", receiveState.mBytesReceived);
    getTxFrame().send_ZRPOS(HEADER_FORMAT::HEX16, receiveState.mBytesReceived);
    mRetryCounter = 0;
    startTimer();
    return switchState(RECEIVING_ZDATA, FILE_TRANSFER_STARTED);
  }

inline ZReceiver::EVENT ZReceiver::skipFileTransfer()
  {
    ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "send_ZSKIP()");
    getTxFrame().send_ZSKIP(HEADER_FORMAT::HEX16);
    return reset(FILE_SKIPPED);
  }

inline void ZReceiver::ensureCurrentFileClosed(const bool busy)
  {
    file_handle_t fileHandle = mReceiveState.clear(busy);
    if(fileHandle) {
      mWriteFileHandling.onTransferAborted(fileHandle);
    }
  }

ZReceiver::EVENT ZReceiver::evaluateZfileFrame(const ZfileSubPacketParser &subPacketParser,
  ReceiveState &receiveState, const char *const szFilePath)
  {
    const bool bFileExists = mWriteFileHandling.exists(szFilePath);
    if(receiveState.getManagementOptions().isZMSKNOLOC() && !bFileExists) {
      return skipFileTransfer();
    }

    const MANAGEMENT_OPTIONS &managementOptions = receiveState.getManagementOptions();
    const file_pos_t expectedFileLen = subPacketParser.getFileLen();
    if(mWriteFileHandling.getFreeSpace() < expectedFileLen) {
      return abortSession(SESSION_ABORTED_BY_DISK_FULL);
    }

    const bool isResume = receiveState.getConversionOptions().get() == CONVERSION_OPTIONS::ZCRESUM;
    if(isResume) {
      switch(managementOptions.getOverwriteLogic()) {
        case MANAGEMENT_OPTIONS::ZMAPND:
          // Cannot resume a file that was originally transfered with append mode.
          return skipFileTransfer();

        default:
          break;
      }

      // Consistency check whether we can resume.
      const char *const remoteFilePath = subPacketParser.getFilePath();
      if(std::strcmp(receiveState.getLastTransferredFilePath(), remoteFilePath) == 0) {
        receiveState.mBytesReceived = mWriteFileHandling.getSize(remoteFilePath);
        // Go forward with the conversion options that we received in the ZFILE frame of the aborted transfer.
        return beginFileTransfer(szFilePath, receiveState.mBytesReceived, expectedFileLen, subPacketParser);
      }

      // Start at the end of the file in resume mode.
      receiveState.mBytesReceived = bFileExists ? mWriteFileHandling.getSize(szFilePath) : 0;
    }

    switch(managementOptions.getOverwriteLogic()) {
      case MANAGEMENT_OPTIONS::ZMAPND: /* Append contents to existing file (if any) */
        return beginFileTransfer(szFilePath, mWriteFileHandling.getSize(szFilePath), expectedFileLen,
          subPacketParser);

      case MANAGEMENT_OPTIONS::ZMNEWL: {/* Transfer if source newer or longer */
        const bool bDoFileTransfer = (subPacketParser.getFileLen()
            > mWriteFileHandling.getSize(szFilePath))
            || (subPacketParser.getModificationTime() > mWriteFileHandling.getLastModified(szFilePath));
        return
            bDoFileTransfer ?
                beginFileTransfer(szFilePath, receiveState.mBytesReceived, expectedFileLen,
                  subPacketParser) :
                skipFileTransfer();
      }

      case MANAGEMENT_OPTIONS::ZMCRC:/* Transfer if different file CRC or length */
        /* ZCRC frame is not supported. The save way is to start the file transfer regardless of CRC and file length. */
        return beginFileTransfer(szFilePath, receiveState.mBytesReceived, expectedFileLen, subPacketParser);

      case MANAGEMENT_OPTIONS::ZMDEFAULT:
      case MANAGEMENT_OPTIONS::ZMCLOB:  /* Replace existing file */
        return beginFileTransfer(szFilePath, receiveState.mBytesReceived, expectedFileLen, subPacketParser);

      case MANAGEMENT_OPTIONS::ZMNEW: { /* Transfer if source newer */
        const bool bDoFileTransfer = subPacketParser.getModificationTime()
            > mWriteFileHandling.getLastModified(szFilePath);
        return bDoFileTransfer ?
                beginFileTransfer(szFilePath, receiveState.mBytesReceived, expectedFileLen,
                  subPacketParser) :
                skipFileTransfer();
      }

      case MANAGEMENT_OPTIONS::ZMDIFF: {/* Transfer if dates or lengths different */
        const bool bDoFileTransfer = subPacketParser.getFileLen() != mWriteFileHandling.getSize(szFilePath)
            || subPacketParser.getModificationTime() != mWriteFileHandling.getLastModified(szFilePath);
        return bDoFileTransfer ?
                beginFileTransfer(szFilePath, receiveState.mBytesReceived, expectedFileLen,
                  subPacketParser) : skipFileTransfer();
      }

      case MANAGEMENT_OPTIONS::ZMPROT:  /* Protect destination file */
        return (not bFileExists) ?
                beginFileTransfer(szFilePath, receiveState.mBytesReceived, expectedFileLen,
                  subPacketParser) : skipFileTransfer();

      case MANAGEMENT_OPTIONS::ZMCHNG:  /* Change filename if destination exists */
        /* Not supported, skip. */
        return skipFileTransfer();
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledOverwriteLogic, managementOptions));
    return NONE;
  }

ZReceiver::EVENT ZReceiver::onZFileReceived()
  {
    // There might be an old transfer pending. If so, abort it.
    ensureCurrentFileClosed(true);
    stopTimer();

    const ZfileSubPacketParser &subPacketParser(mSubPacket);
    const char *const szFilePath = subPacketParser.getFilePath();

    // Transport options will be stored but ignored, because most
    // ZModem emulators support just NORMAL transport.
    ReceiveState &receiveState = getReceiveState();
    receiveState.getConversionOptions().set(mHeader[ZF0]);
    receiveState.getManagementOptions().set(mHeader[ZF1]);
    receiveState.getTransportOptions().set(mHeader[ZF2]);
    return evaluateZfileFrame(subPacketParser, receiveState, szFilePath);
  }

inline void ZReceiver::startTimer()
  {
    mTimerActive = true;
    mTimer = millis();
  }

void ZReceiver::stopTimer()
  {
    mTimerActive = false;
  }

inline bool ZReceiver::isTimerElapsed(const uint32_t elapseTime)
  {
    if(mTimerActive) {
      const uint32_t delta = millis() - mTimer;
      return delta >= elapseTime;
      mTimerActive = false;
    }
    return false;
  }

ZReceiver::EVENT ZReceiver::do_WAITING_FOR_ZFILE(const RxFrame::EVENT rxFrameEvent)
  {
    switch(rxFrameEvent) {
      case RxFrame::CORRUPTED_HEADER_RECEIVED:
      case RxFrame::CORRUPTED_SUBPACKET_RECEIVED: {
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent));
        return reset(CORRUPTED_FRAME_RECEIVED);
      }

      case RxFrame::ZFILE_RECEIVED: {
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent));
        return onZFileReceived();
      }

      case RxFrame::ZDATA_RECEIVED:
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent),
          make_StringableEnum(UNEXPECTED_FRAME));
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum("send_ZNAK() as reaction upon", rxFrameEvent));
        getTxFrame().send_ZNAK();
        return reset(UNEXPECTED_FRAME);

      case RxFrame::ZEOF_RECEIVED: {
        // Just ignore a ZEOF here, because it might be a
        // timeout based repeated one from the sender.
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent),
          make_StringableEnum(UNEXPECTED_FRAME));
        return UNEXPECTED_FRAME;
      }

      case RxFrame::ZCOMPL_RECEIVED:
      case RxFrame::ZFIN_RECEIVED: {
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum("send_ZFIN() upon", rxFrameEvent));
        getTxFrame().send_ZFIN(HEADER_FORMAT::HEX16);
        mSessionClosureEvent = SESSION_FINISHED;
        return reset(FILE_BATCH_COMPLETED, WAITING_FOR_TX_FIFO_EMPTY);
      }

      case RxFrame::ZABORT_RECEIVED: {
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent));
        ensureCurrentFileClosed(false);
        return reset(SESSION_ABORTED_BY_PEER);
      }

      case RxFrame::NONE: {
        if(isTimerElapsed(mZRINIT_RepeatPeriod)) {
          if(mRetryCounter >= (MAX_RETRIES - 1)) {
            return abortSession(SESSION_ABORTED_BY_RETRY_COUNTER);
          }
          ++mRetryCounter;
          ZMODEM_LOG_WARNING(MY_LOG_SOURCE, __FUNCTION__, "mRetryCounter", mRetryCounter);
          ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, "send_ZRINIT()");
          getTxFrame().send_ZRINIT(HEADER_FORMAT::HEX16);
          startTimer();
        }
        return NONE;
      }
    }

    ZMODEM_LOG_FATAL_ERROR( make_StringableEnum(szUnhandledEvent, rxFrameEvent));
    return reset(NONE);
  }

bool ZReceiver::writeFileTransparent()
  {
    const size_t payloadSize = mSubPacket.payloadSize();
    if(payloadSize) {
      ReceiveState &receiveState = getReceiveState();
      return mWriteFileHandling.writeBytes(receiveState.getFileHandle(), mSubPacket.data(), payloadSize);
    }
    return true;
  }

bool ZReceiver::writeFileWithCnlConversion()
  {
    size_t payloadSize = mSubPacket.payloadSize();
    if(payloadSize) {
      ReceiveState &receiveState = getReceiveState();
      const uint8_t *data = mSubPacket.data();

      const uint8_t *prefix = boolToEolFirstChar(receiveState.mZdataEndedWithWinEolFirstChar);
      const bool zdataEndsWithWinEolFirstChar = endsWithWinEolFirstChar(data, payloadSize);

      bool bWriteFileSuccess = true;
      while(payloadSize) {
        size_t skippedEolCharsCnt;
        const uint8_t *const dataNext = findEolEnd(data, payloadSize, prefix, skippedEolCharsCnt);

        const uint8_t *const dataEnd = dataNext - skippedEolCharsCnt;
        const size_t len = dataEnd - data;
        if(len) {
          bWriteFileSuccess = mWriteFileHandling.writeBytes(receiveState.getFileHandle(), data, len);
        }

        if((prefix || skippedEolCharsCnt) && bWriteFileSuccess) {
          size_t eolLen = 0;
          const uint8_t *const eol = eolTypeToString(mWriteFileHandling.eolType(), eolLen);
          bWriteFileSuccess = mWriteFileHandling.writeBytes(receiveState.getFileHandle(), eol, eolLen);
        }

        if(not bWriteFileSuccess) {
          break;
        }

        data = dataNext;
        payloadSize -= len + skippedEolCharsCnt;
        prefix = nullptr;
      }

      if(bWriteFileSuccess) {
        receiveState.mZdataEndedWithWinEolFirstChar = zdataEndsWithWinEolFirstChar;
      }

      return bWriteFileSuccess;
    }
    return true;
  }

ZReceiver::EVENT ZReceiver::rewindToConfirmedFilePos(const bool bFilePosAvailable, const RxFrame::EVENT rxFrameEvent)
  {
    ReceiveState &receiveState = getReceiveState();

    mWriteFileHandling.seek(receiveState.getFileHandle(), receiveState.rewindToConfirmed());

    // Skip sending ZRPOS if we received a file pos that already matches our last confirmed file pos.
    if(not bFilePosAvailable || (mHeader.getFilePos() != receiveState.mConfirmed.mBytesReceived)) {
      ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, "send_ZRPOS()", receiveState.mBytesReceived);
      getTxFrame().send_ZRPOS(HEADER_FORMAT::HEX16, receiveState.mBytesReceived);
      return NONE;
    }

    return writeFile(bFilePosAvailable, rxFrameEvent);
  }

void ZReceiver::updateReceiveState_(const bool bFilePosAvailable)
  {
    // write file was successful, update current file position.
    ReceiveState &receiveState = getReceiveState();
    receiveState.mBytesReceived += mSubPacket.payloadSize();
    if(bFilePosAvailable) {
      receiveState.confirmBytesReceived(mWriteFileHandling.position(receiveState.getFileHandle()));
      ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, mWriteFileHandling, receiveState.getFileHandle(),
        "receiveState.mConfirmed.mBytesReceived", receiveState.mConfirmed.mBytesReceived);
    }
  }

ZReceiver::EVENT ZReceiver::writeFile(const bool bFilePosAvailable, const RxFrame::EVENT rxFrameEvent)
  {
    const ReceiveState &receiveState = getReceiveState();

    ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_GREEN, MY_LOG_SOURCE, mWriteFileHandling,
      receiveState.getFileHandle(), "mSubPacket.payload()", mSubPacket.payload().toString());

    const bool bWriteFileSuccess = receiveState.getConversionOptions().get() == CONVERSION_OPTIONS::ZCNL ?
        writeFileWithCnlConversion() : writeFileTransparent();

    if (bWriteFileSuccess) {
      // write file was successful, update current file position.
      updateReceiveState_(bFilePosAvailable);

      if (isZackExpected(mSubPacket.getCrcDleSequence())) {
        /* ZACK upon ZDATA contains current file position for ZP0..ZP3 */
        ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE,
          make_StringableEnum("send_ZACK as reaction upon", rxFrameEvent), getSession().getFilePos());
        getTxFrame().send_ZACK(getSession().getFilePos());
      }

      return FILE_DATA_WRITTEN;
    }

    // write file failed.
    ZMODEM_LOG_ERROR(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, FATAL_FILE_ERROR));
    ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "send_ZFERR(), write file failed. File handle",
      receiveState.getFileHandle());
    getTxFrame().send_ZFERR(HEADER_FORMAT::HEX16);
    return reset(FATAL_FILE_ERROR);
  }

ZReceiver::EVENT ZReceiver::do_RECEIVING_ZDATA(const RxFrame::EVENT rxFrameEvent)
  {
    switch(rxFrameEvent) {
      case RxFrame::CORRUPTED_SUBPACKET_RECEIVED:
      case RxFrame::CORRUPTED_HEADER_RECEIVED: {
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent));
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum("send_ATTN() as reaction upon", rxFrameEvent));
        getTxFrame().send_ATTN();

        ZMODEM_LOGC_WARNING(AnsiiEscape::ANSI_RED, MY_LOG_SOURCE, mWriteFileHandling,
          getReceiveState().getFileHandle(), "getReceiveState().mConfirmed.mWriteFilePos",
          getReceiveState().mConfirmed.mWriteFilePos);

        mRetryCounter = 0;
        startTimer();

        return rewindToConfirmedFilePos(false, rxFrameEvent);
      }

      case RxFrame::ZFILE_RECEIVED: {
        // Unexpected ZFILE frame received, respond with the last ZRPOS frame.
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent));
        ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, "repeat send_ZRPOS() upon ZFILE_RECEIVED",
          getReceiveState().mBytesReceived);

        mRetryCounter = 0;
        startTimer();

        getTxFrame().send_ZRPOS(HEADER_FORMAT::HEX16, getReceiveState().mBytesReceived);
        return UNEXPECTED_FRAME;
      }

      case RxFrame::ZDATA_RECEIVED: {
        const bool bFilePosAvailable = mHeader.subPacketIndex() == 0;
        const ReceiveState &receiveState = getReceiveState();
        const file_pos_t filePos = bFilePosAvailable ?
            mHeader.getFilePos() : receiveState.mBytesReceived;

        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent),
          "mSubPacket.payloadSize()", mSubPacket.payloadSize());

        mRetryCounter = 0;
        startTimer();

        if(receiveState.mBytesReceived == filePos) {
          return writeFile(bFilePosAvailable, rxFrameEvent);
        }

        // file position differs from expected one
        return rewindToConfirmedFilePos(bFilePosAvailable, rxFrameEvent);
      }

      case RxFrame::ZEOF_RECEIVED: {
        const file_pos_t zdataFilePos = mHeader.getFilePos();
        ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE,
          make_StringableEnum(szRxFrameEventName, rxFrameEvent), zdataFilePos);

        ReceiveState &receiveState = getReceiveState();
        if(receiveState.mBytesReceived == zdataFilePos) {
          const uint8_t *prefix = boolToEolFirstChar(receiveState.mZdataEndedWithWinEolFirstChar);
          if(prefix) {
            // write last pending eol.
            receiveState.mZdataEndedWithWinEolFirstChar = false;
            size_t eolLen = 0;
            const uint8_t *const eol = eolTypeToString(mWriteFileHandling.eolType(), eolLen);
            if(not mWriteFileHandling.writeBytes(receiveState.getFileHandle(), eol, eolLen)) {
              // write file failed.
              ensureCurrentFileClosed(true);
              ZMODEM_LOG_ERROR(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, FATAL_FILE_ERROR));
              ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "send_ZFERR(), write file failed. File handle",
                receiveState.getFileHandle());
              getTxFrame().send_ZFERR(HEADER_FORMAT::HEX16);
              return reset(FATAL_FILE_ERROR);
            }
          }

          // File transfer completed successfully.
          if(mWriteFileHandling.onTransferComplete(receiveState.getFileHandle())) {
            char zf[15]; char zp[15];
            ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, getSession().getOwnCapabilities().zfToString(zf),
              getSession().getOwnCapabilities().zpToString(zp), "send_ZRINIT()");
            getTxFrame().send_ZRINIT(HEADER_FORMAT::HEX16);
            receiveState.clear(true);

            mRetryCounter = 0;
            startTimer();

            return switchState(WAITING_FOR_ZFILE, FILE_TRANSFER_COMPLETED);
          }

          // File couldn't be closed
          ZMODEM_LOG_ERROR(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, FATAL_FILE_ERROR));
          ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "File couldn't be closed. File handle is", receiveState.getFileHandle());
          getTxFrame().send_ZFERR(HEADER_FORMAT::HEX16);
          return reset(FATAL_FILE_ERROR);
        }

        // file position differs from expected one
        mRetryCounter = 0;
        startTimer();

        return rewindToConfirmedFilePos(false, rxFrameEvent);
      }

      case RxFrame::ZABORT_RECEIVED: {
        ensureCurrentFileClosed(false);
        return reset(SESSION_ABORTED_BY_PEER);
      }

      case RxFrame::ZFIN_RECEIVED: {
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent),
          make_StringableEnum(UNEXPECTED_FRAME));
        const ReceiveState &receiveState = getReceiveState();
        ensureCurrentFileClosed(false);
        return reset(UNEXPECTED_FRAME);
      }

      case RxFrame::ZNAK_RECEIVED:
        if (isZackExpected(mSubPacket.getCrcDleSequence())) {
          /* ZACK upon ZDATA contains current file position for ZP0..ZP3 */
          ZMODEM_LOGC_WARNING(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE,
            make_StringableEnum("repeat last ZACK as reaction upon", rxFrameEvent), getSession().getFilePos());
          getTxFrame().send_ZACK(getSession().getFilePos());
        }
        mRetryCounter = 0;
        startTimer();

        return NONE;

      case RxFrame::NONE: {
        if(isTimerElapsed(mZRPOS_RepeatPeriod)) {
          if(mRetryCounter >= (MAX_RETRIES - 1)) {
            return abortSession(SESSION_ABORTED_BY_RETRY_COUNTER);
          }
          ++mRetryCounter;
          ZMODEM_LOG_WARNING(MY_LOG_SOURCE, __FUNCTION__, "mRetryCounter", mRetryCounter);
          ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, "send_ZRINIT()");
          getTxFrame().send_ZRPOS(HEADER_FORMAT::HEX16, getReceiveState().mBytesReceived);
          startTimer();
        }
        return NONE;
      }
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledEvent, rxFrameEvent));
    return reset(NONE);
  }

ZModemNonBlocking::ZReceiver::EVENT ZReceiver::abortSession(EVENT event)
  {
    ZMODEM_LOG_DEBUG(MY_LOG_SOURCE);
    getTxFrame().send_SESSION_ABORT();
    mSessionClosureEvent = event;
    return abort_(NONE, WAITING_FOR_TX_FIFO_EMPTY);
  }

ZReceiver::EVENT ZReceiver::onRx(const uint8_t received)
  {
    if(mSessionAbortDetector.onRx(received) == SessionAbortDetector::SESSION_ABORT_RECEIVED) {
      const EVENT receiverEvent = abort_(SESSION_ABORTED_BY_PEER);
      if(receiverEvent != ZReceiver::NONE) {
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxReceiverEventName, receiverEvent));
      }
      return receiverEvent;
    }

    switch(mState) {
      case WAITING_FOR_ZFILE: {
        /* Enable ack handling by RxFrame */
        const RxFrame::EVENT rxFrameEvent = mRxFrame.onRx(received, mHeader, mSubPacket, true);
        const EVENT receiverEvent = do_WAITING_FOR_ZFILE(rxFrameEvent);
        return receiverEvent;
      }

      case RECEIVING_ZDATA: {
        /* Disable ZACK/ZNAK handling by RxFrame, so that the Receiver class can
         * send a ZACK AFTER the data has been written to the file system.
         */
        const RxFrame::EVENT rxFrameEvent = mRxFrame.onRx(received, mHeader, mSubPacket, false);
        const EVENT receiverEvent = do_RECEIVING_ZDATA(rxFrameEvent);
        return receiverEvent;
      }
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledState, mState));
    return reset(NONE);
  }

ZModemNonBlocking::file_pos_t ZReceiver::getFilePos() const
  {
    return mReceiveState.mBytesReceived;
  }

ZReceiver::EVENT ZReceiver::update()
  {
    switch(mState) {
      case WAITING_FOR_TX_FIFO_EMPTY: {
        if(mSession->updateTxFifo()) {
          return ZReceiver::NONE;
        }
        // Tx fifo empty.
        mOOCounter = 0;
        startTimer();
        return switchState(WAITING_FOR_OO, NONE);
      }

      case WAITING_FOR_OO: {
        if(not isTimerElapsed(OO_TIMEOUT)) {
          const size_t maxRxBytesToProcess = getSession().getMaxRxBytesToProcess();
          size_t i = maxRxBytesToProcess;
          while((not maxRxBytesToProcess || i--) && getSession().rxAvailable()) {
            const char c = getSession().rxPeek();
            ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "Character received: ", c);
            if(c != 'O') {
              // Finish early, in case of an unexpected character.
              mOOCounter = 2; // fake a 2nd 'O' character.
              break;
            }

            // Drop the 'O' character.
            getSession().rxRead();

            if(mOOCounter++) {
              // Finish in case the second 'O' character was received.
              break;
            }
          }

          if(mOOCounter < 2) {
            // No two 'O' characters received yet.
            return NONE;
          }
        }

        // Timer elapsed or two 'O' characters received.
        ZMODEM_ASSERT(mSessionClosureEvent !=NONE);
        const EVENT event = mSessionClosureEvent;
        mSessionClosureEvent = NONE;
        return reset(event);
      }
    }

    // default handling
    {
      const size_t maxRxBytesToProcess = getSession().getMaxRxBytesToProcess();
      size_t i = maxRxBytesToProcess;
      while((not maxRxBytesToProcess || i--) && getSession().rxAvailable()) {
        const int c = getSession().rxRead();
        const EVENT event = onRx(c);
        if(event != NONE) {
          mSession->updateTxFifo();
          return event;
        }
      }
    }
    mSession->updateTxFifo();
    return NONE;
  }

ZReceiver::EVENT ZReceiver::reset(const EVENT event, const STATE state)
  {
    mSubPacket.clear();
    mHeader.clear();
    mState = state;
    stopTimer();
    return event;
  }

ZReceiver::EVENT ZReceiver::abort_(const EVENT event, const STATE state)
  {
    ensureCurrentFileClosed(false);
    mRxFrame.reset();
    return reset(event, state);
  }

} /* namespace ZModemNonBlocking */

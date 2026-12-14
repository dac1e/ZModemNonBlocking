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

#include <limits>
#include <algorithm>

#include "zarduino_dependencies/arduinoMillis.h"

#include "IBatchOfFilesProvider.h"
#include "zsender/ZSender.h"
#include "zcommon/ZSession.h"
#include "zfilesys/IFileHandling.h"
#include "zlog/ZModemLogSources.h"
#include "zlog/ZModemLogger.h"


#undef min
#undef max

static constexpr uint32_t MY_LOG_SOURCE = ZModemNonBlocking::LOGSRC_SENDER;

namespace ZModemNonBlocking {

static const char* const szRxSenderEventName = "senderEvent";
static const char* const szRxFrameEventName = "rxFrameEvent";

const char* ZSender::eventToText(const ZSender::EVENT& event) {
  static const char* const szSenderEvent[] = {
    "NONE",
    "SESSION_FINISHED",
    "SESSION_ABORTED",
    "SESSION_ABORTED_BY_OPEN_FILE_ERROR",
    "SESSION_ABORTED_BY_RETRY_COUNTER",
    "SESSION_ABORTED_BY_PEER",
    "SESSION_ABORTED_BY_PEER_ZFERR",

    "INITIATED_ZRQINIT",
    "INITIATED_ZFILE_TRANSFER",
    "ELICITED_ZACK_UPON_ZDATA",
    "CONTINUED_ZDATA_UPON_ZACK",
    "ZFIN_SENT",
  };

  return szSenderEvent[event];
}

template<> const char* (*const StringableEnum<ZSender::EVENT>::mToString)(const ZSender::EVENT&) = ZSender::eventToText;

const char* ZSender::stateToText(const ZSender::STATE& state) {
    static const char* const  szSenderState[] = {
    "IDLE",
    "WAITING_FOR_ZRINIT",
    "WAITING_FOR_ZRPOS",
    "TRANSMITTING_ZDATA",
    "WAITING_FOR_ZACK",
    "WAITING_FOR_ZFIN",
    "WAITING_FOR_LAST_CHUNK_RESPONSE",
  };
  return szSenderState[state];
}

template<> const char* (*const StringableEnum<ZSender::STATE>::mToString)(const ZSender::STATE&) = ZSender::stateToText;

template<> const uint32_t StateMachineState<ZSender::STATE>::mLogSource = MY_LOG_SOURCE;

ZSender::ZSender(const IReadFileHandling &readFileHandling) :
    mReadFileHandling(readFileHandling), mFilesToSend(nullptr), mSession(nullptr), mState(IDLE),
    mRxFrame(readFileHandling), mZDataWindowSize(WINDOW_SIZE_DEFAULT), mZackExpected(false),
    mLastZDataChunkSize(0), mFileTransferErrorCounter(0), mZDataChunkSize(CHUNK_SIZE_DEFAULT), mTimer(0),
    mRetryCounter(MAX_RETRIES), mZRQINIT_RepeatPeriod(ZRQINIT_REPEAT_PERIOD_DEFAULT),
    mZFILE_RepeatPeriod(ZFILE_REPEAT_PERIOD_DEFAULT), mZEOF_RepeatPeriod(ZEOF_REPEAT_PERIOD_DEFAULT),
    mZFIN_ResponseTimeout(ZFIN_REPEAT_PERIOD_DEFAULT)
  {
  }

ZModemNonBlocking::file_pos_t ZSender::getFilePos() const
  {
    return mTransmitState.getFilePos();
  }

inline bool ZSender::selectNextFile(bool bCurrentFileSkipped)
  {
    if (mFilesToSend != nullptr) {
      if (mLastTransferredFile.isNull()) {
        mLastTransferredFile = mFilesToSend->begin();
      } else {
        mLastTransferredFile->setTransferResult(bCurrentFileSkipped ?
            TransmissionInfo::SKIPPED : TransmissionInfo::TRANSFERRED);
        ++mLastTransferredFile;
      }
      return mLastTransferredFile != mFilesToSend->end();
    }
    return false;
  }

void ZSender::setSession(ZSession *session)
  {
    mSession = session;
    mState.setSession(session);
    mRxFrame.setSession(session);
  }

bool ZSender::setAttnSequence(const char *const attn)
  {
    const size_t count = std::strlen(attn) + 1; // count includes the terminating zero.
    return getSession().getOwnCapabilities().setAttn(reinterpret_cast<const uint8_t*>(attn), count);
  }

ZSender::EVENT ZSender::update()
  {
    mSession->updateTxFifo();

    switch (mState) {
      case IDLE:
        return do_IDLE();
      case WAITING_FOR_ZRINIT:
        return do_WAITING_FOR_ZRINIT();
      case WAITING_FOR_ZRPOS:
        return do_WAITING_FOR_ZRPOS();
      case TRANSMITTING_ZDATA:
        return do_TRANSMITTING_ZDATA();
      case WAITING_FOR_ZACK:
        return do_WAITING_FOR_ZACK();
      case WAITING_FOR_LAST_CHUNK_RESPONSE:
        return do_WAITING_FOR_LAST_CHUNK_RESPONSE();
      case WAITING_FOR_ZFIN:
        return do_WAITING_FOR_ZFIN();
    }
    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledState, mState));
    return NONE;
  }

ZModemNonBlocking::ZSender::EVENT ZSender::do_IDLE()
  {
    const size_t filesCount = mFilesToSend ?
        mFilesToSend->getRemainingFilesCount(mLastTransferredFile) : 0;
    if (filesCount) {
      mRxFrame.reset();
      mRxFrame.resetPeerCapabilitiesUpdate();
      ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "send_ZRQINIT()");
      getTxFrame().send_ZRQINIT(HEADER_FORMAT::HEX16);
      startTimer_();
      return switchState_(WAITING_FOR_ZRINIT, INITIATED_ZRQINIT);
    }
    return NONE;
  }

ZSender::EVENT ZSender::send_ZFILE(ZSender::EVENT event)
  {
    ZMODEM_ASSERT(mFilesToSend);

    const size_t remainingBytesCount = mFilesToSend->getRemainingBytesCount(mReadFileHandling,
      mLastTransferredFile);
    const size_t remainingFilesCount = mFilesToSend->getRemainingFilesCount(mLastTransferredFile);
    const ZFileTransferOptions &options = mLastTransferredFile->fileTransferOptions();
    const char *const filePath = mLastTransferredFile->filePath();
    const std::time_t modificationTime = mReadFileHandling.getLastModified(filePath);

    ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, filePath, "file length", mReadFileHandling.getSize(filePath));
    getTxFrame().send_ZFILE(HEADER_FORMAT::HEX16, options, filePath, mReadFileHandling.getSize(filePath),
      modificationTime, 0, remainingFilesCount, remainingBytesCount);
    return event;
  }

ZSender::EVENT ZSender::repeat_ZRQINIT()
  {
    if (mRetryCounter >= (MAX_RETRIES - 1)) {
      return abortSession(SESSION_ABORTED_BY_RETRY_COUNTER);
    }
    ++mRetryCounter;
    ZMODEM_LOG_WARNING(MY_LOG_SOURCE, __FUNCTION__, "mRetryCounter", mRetryCounter);
    ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "send_ZRQINIT()");

    getTxFrame().send_ZRQINIT(HEADER_FORMAT::HEX16);
    startTimer_();
    return NONE;
  }

ZSender::EVENT ZSender::repeat_ZEOF()
  {
    if (mRetryCounter >= (MAX_RETRIES - 1)) {
      return abortSession(SESSION_ABORTED_BY_RETRY_COUNTER);
    }
    ++mRetryCounter;
    ZMODEM_LOG_WARNING(MY_LOG_SOURCE, __FUNCTION__, "mRetryCounter", mRetryCounter);
    ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, "send_ZEOF()", "file pos", mTransmitState.getFilePos());
    getTxFrame().send_ZEOF(HEADER_FORMAT::HEX16, mTransmitState.getFilePos());
    startTimer_();
    return NONE;
  }

ZSender::EVENT ZSender::repeat_ZFIN()
  {
    if (mRetryCounter >= (MAX_ZFIN_RETRIES - 1)) {
      // We flush the "OO" string so that we don't need another state
      // to wait until the two "OO" characters are processed by the
      // update() function. There will be anyway not any bytes in
      // the Tx fifo, since we are just waiting for ZFIN here, after
      // we sent out our ZFIN. So we would only ignore the
      // maxTxBytesToSent setting, if it was set to 1, which doesn't
      // make sense at all.
      getTxFrame().send_OverAndOut(true);
      return abortSession(SESSION_ABORTED_BY_RETRY_COUNTER);
    }
    ++mRetryCounter;
    ZMODEM_LOG_WARNING(MY_LOG_SOURCE, __FUNCTION__, "mRetryCounter", mRetryCounter);
    ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, "send_ZFIN()", "file pos", mTransmitState.getFilePos());
    getTxFrame().send_ZFIN(HEADER_FORMAT::HEX16);
    startTimer_();
    return NONE;
  }

ZSender::EVENT ZSender::checkPeerCapabilitiesUpdate_()
  {
    // Check if the peer capabilities have been updated by a received ZRINIT frame.
    if (mRxFrame.peerCapabilitiesUpdates()) {
      const EVENT event = processNextFile_(false);
      if (event == INITIATED_ZFILE_TRANSFER) {
        return switchState_(WAITING_FOR_ZRPOS, INITIATED_ZFILE_TRANSFER);
      }
      return event;
    }
    return NONE;
  }

ZSender::EVENT ZSender::do_WAITING_FOR_LAST_CHUNK_RESPONSE()
  {
    if (not mSession->rxAvailable()) {
      if (isTimerElapsed(mZEOF_RepeatPeriod)) {
        return repeat_ZEOF();
      }
      return NONE;
    }

    const RxFrame::EVENT rxFrameEvent = receive_();
    switch (rxFrameEvent) {
      case RxFrame::NONE:
        break;

      case RxFrame::ZFERR_RECEIVED:
        return onAbortReceived_(SESSION_ABORTED_BY_PEER_ZFERR);

      case RxFrame::ZNAK_RECEIVED:
        return repeat_ZEOF();

      case RxFrame::ZABORT_RECEIVED:
        return onAbortReceived_(SESSION_ABORTED_BY_PEER);

      case RxFrame::ZRPOS_RECEIVED: {
        const file_pos_t filePos = mHeader.getFilePos();
        ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE,
          make_StringableEnum(szRxFrameEventName, rxFrameEvent), filePos);
        mTransmitState.onFilePosReceived(filePos);
        return send_ZDATA();
      }
      default:
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum("dropping frame event", rxFrameEvent));
        break;

    }

    return checkPeerCapabilitiesUpdate_();
  }

ZSender::EVENT ZSender::do_WAITING_FOR_ZRINIT()
  {
    if (not mSession->rxAvailable()) {
      if (isTimerElapsed(mZRQINIT_RepeatPeriod)) {
        return repeat_ZRQINIT();
      }
      return NONE;
    }

    const RxFrame::EVENT event = receive_();
    switch (event) {
      case RxFrame::NONE:
        break;

      case RxFrame::ZFERR_RECEIVED:
        return onAbortReceived_(SESSION_ABORTED_BY_PEER_ZFERR);

      case RxFrame::ZNAK_RECEIVED:
        return repeat_ZRQINIT();

      case RxFrame::ZABORT_RECEIVED:
        return onAbortReceived_(SESSION_ABORTED_BY_PEER);

      default:
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum("dropping frame event", event));
        break;
    }

    return checkPeerCapabilitiesUpdate_();
  }

ZSender::EVENT ZSender::processNextFile_(bool bCurrentFileSkipped)
  {
    // We sent the complete file contents. There might still be bytes to send
    // in the deferred output stream that might be processed later.
    mFileTransferErrorCounter = 0;

    ensureCurrentFileClosed_();
    if (selectNextFile(bCurrentFileSkipped)) {
      const char *const szFilePath = mLastTransferredFile->filePath();
      mTransmitState.setFileHandle(mReadFileHandling.open(szFilePath));
      if (not mTransmitState.getFileHandle()) {
        // File cannot be opened, so abort the transfer.
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "send_ATTN()");
        getTxFrame().send_ATTN();
        return abortSession(SESSION_ABORTED_BY_OPEN_FILE_ERROR);
      }

      startTimer_();
      return send_ZFILE(INITIATED_ZFILE_TRANSFER);
    }

    // No more files to send
    ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "no more files to send");
    getTxFrame().send_ZFIN(HEADER_FORMAT::HEX16);
    mRetryCounter = 0;
    startTimer_();
    return switchState_(WAITING_FOR_ZFIN, ZFIN_SENT);
  }

bool ZSender::setZDataChunkSize(uint16_t chunkSize)
  {
    if (!isBusy() && chunkSize >= MIN_CHUNK_SIZE) {
      mZDataChunkSize = chunkSize;
      return true;
    }
    return false;
  }

bool ZSender::sendFiles(IBatchOfFilesProvider &fileBatchProvider)
  {
    if (not mFilesToSend) {
      fileBatchProvider.resetTransferResults();
      mFilesToSend = &fileBatchProvider;
      return true;
    }
    return false;
  }


ZSender::EVENT ZSender::reset(EVENT event)
  {
    ensureCurrentFileClosed_();
    mRxFrame.reset();
    return reset_(event);
  }


ZSender::EVENT ZSender::abortSession(EVENT event)
  {
    ZMODEM_LOG_DEBUG(MY_LOG_SOURCE);
    getTxFrame().send_SESSION_ABORT();
    return reset(event);
  }

ZSender::EVENT ZSender::repeat_ZFILE()
  {
    if (mRetryCounter >= (MAX_RETRIES - 1)) {
      return abortSession(SESSION_ABORTED_BY_RETRY_COUNTER);
    }
    ++mRetryCounter;
    ZMODEM_LOG_WARNING(MY_LOG_SOURCE, __FUNCTION__, "mRetryCounter", mRetryCounter);
    startTimer_();
    return send_ZFILE(NONE);
  }

ZSender::EVENT ZSender::do_WAITING_FOR_ZACK()
  {
    if (not mSession->rxAvailable()) {
      if (isTimerElapsed(ZACK_WAIT_PERIOD)) {
        // No ZACK for last file, so retry transfer.
        if (++mFileTransferErrorCounter >= MAX_FILE_TRANSFER_ERRORS) {
          ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, "send_ATTN()");
          getTxFrame().send_ATTN();
          return abortSession(SESSION_ABORTED_BY_RETRY_COUNTER);
        }
        return switchState_(WAITING_FOR_ZRPOS, send_ZFILE(INITIATED_ZFILE_TRANSFER));
      }
    }

    const RxFrame::EVENT event = receive_();
    switch (event) {
      case RxFrame::NONE:
        break;

      case RxFrame::ZRPOS_RECEIVED: {
        const file_pos_t filePos = mHeader.getFilePos();
        mTransmitState.onFilePosReceived(filePos);
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum("send_ZDATA() as reaction upon ", event));
        return send_ZDATA();
      }

      case RxFrame::ZACK_RECEIVED:
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum("send_ZDATA_UPON_ZACK() as reaction upon ", event));
        return send_ZDATA_UPON_ZACK();

      case RxFrame::ZNAK_RECEIVED:
        // ZNAK for last file, so retry transfer.
        if (++mFileTransferErrorCounter >= MAX_FILE_TRANSFER_ERRORS) {
          return onAbortReceived_(SESSION_ABORTED_BY_RETRY_COUNTER);
        }
        // Repeat the last chunk
        send_ZDATA_();
        break;

      case RxFrame::ZABORT_RECEIVED:
        return onAbortReceived_(SESSION_ABORTED_BY_PEER);

      case RxFrame::CORRUPTED_HEADER_RECEIVED:
        getTxFrame().send_ZNAK();
        break;

      default:
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum("dropping frame event", event));
        break;
    }

    return NONE;
  }

ZSender::EVENT ZSender::concludeLastChunkSent_()
  {
    ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE, "file pos", mTransmitState.getFilePos());
    getTxFrame().send_ZEOF(HEADER_FORMAT::HEX16, mTransmitState.getFilePos());
    mRxFrame.resetPeerCapabilitiesUpdate();
    startTimer_();
    return switchState_(WAITING_FOR_LAST_CHUNK_RESPONSE, INITIATED_ZRQINIT);
  }

bool ZSender::onZackReceived_(const file_pos_t filePos)
  {
    const bool filePosOk = mTransmitState.onZackReceived(filePos, mLastZDataChunkSize);
    if(not filePosOk) {
      ZMODEM_LOGC_WARNING(AnsiiEscape::ANSI_RED, MY_LOG_SOURCE, "rewind from file pos", mHeader.getFilePos());
      mTransmitState.rewindToLastFrameEndFilePos();
    }
    return filePosOk;
  }

ZSender::EVENT ZSender::send_ZDATA_UPON_ZACK()
  {
    onZackReceived_(mHeader.getFilePos());

    if (send_ZDATA_() == 0) {
      // Data already completely sent -> the first sent chunk was also
      // the last one. The last chunk does not expect an ZACK.
      ZMODEM_ASSERT(mZackExpected == false);
      mTransmitState.onDataSent(mLastZDataChunkSize);
      return concludeLastChunkSent_();
    }

    if(not mZackExpected) {
      mTransmitState.onDataSent(mLastZDataChunkSize);
      return switchState_(TRANSMITTING_ZDATA, CONTINUED_ZDATA_UPON_ZACK);
    }

    return CONTINUED_ZDATA_UPON_ZACK;
  }

ZSender::EVENT ZSender::send_ZDATA()
  {
    // Send the first ZDATA chunk.
    if (send_ZDATA_() == 0) {
      // File already completely sent -> the first sent chunk was also
      // the last one. The last chunk does not expect an ZACK.
      ZMODEM_ASSERT(mZackExpected == false);
      mTransmitState.onDataSent(mLastZDataChunkSize);
      return concludeLastChunkSent_();
    }

    if (mZackExpected) {
      startTimer_();
      return switchState_(WAITING_FOR_ZACK, ELICITED_ZACK_UPON_ZDATA);
    }

    mTransmitState.onDataSent(mLastZDataChunkSize);
    return switchState_(TRANSMITTING_ZDATA, NONE);
  }

ZSender::EVENT ZSender::do_WAITING_FOR_ZFIN()
  {
    if (not mSession->rxAvailable()) {
      if (isTimerElapsed(mZFIN_ResponseTimeout)) {
        return repeat_ZFIN();
      }
      return NONE;
    }

    const RxFrame::EVENT event = receive_();
    switch (event) {
      case RxFrame::NONE:
        break;

      case RxFrame::ZFIN_RECEIVED: {
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, event));
        getTxFrame().send_OverAndOut(true);
        return reset_(SESSION_FINISHED);
      }

      default:
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum("dropping frame event", event));
        break;
    }

    return NONE;
  }


ZSender::EVENT ZSender::do_WAITING_FOR_ZRPOS()
  {
    if (not mSession->rxAvailable()) {
      if (isTimerElapsed(mZFILE_RepeatPeriod)) {
        return repeat_ZFILE();
      }
      return NONE;
    }

    const RxFrame::EVENT event = receive_();
    switch (event) {
      case RxFrame::NONE:
        break;

      case RxFrame::ZABORT_RECEIVED:
        return onAbortReceived_(SESSION_ABORTED_BY_PEER);

      case RxFrame::ZRPOS_RECEIVED: {
        const file_pos_t filePos = mHeader.getFilePos();
        mTransmitState.onFilePosReceived(filePos);
        return send_ZDATA();
      }

      case RxFrame::ZSKIP_RECEIVED:
        return processNextFile_(true);

      case RxFrame::ZACK_RECEIVED:
        mRetryCounter = 0;
        break;

      case RxFrame::ZNAK_RECEIVED:
        return repeat_ZFILE();

      default:
        ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum("dropping frame event", event));
        break;
    }

    return NONE;
  }

inline ZSender::EVENT ZSender::switchState_(STATE state, EVENT event)
  {
    mRetryCounter = 0;
    mState = state;
    return event;
  }

inline TxFrame::CRC_OPTION ZSender::getCrcOption_(const bool isLastChunk,
  const bool zdataWindowSizeReached) const
  {
    const Capabilities &peerCapabilities = mSession->getPeerCapabilities();
    if (not isLastChunk) {
      const bool bZackExpected = zdataWindowSizeReached || (not peerCapabilities.isCANOVIO());
      return frameContinuesOptions[bZackExpected];
    }

    // last chunk does not elicit a ZACK
    return frameEndsOptions[false];
  }

size_t ZSender::send_ZDATA_()
  {
    const char *const filePath = mLastTransferredFile->filePath();
    const file_pos_t fileLen = mReadFileHandling.getSize(filePath);
    const file_pos_t filePos = mTransmitState.getFilePos();

    ZMODEM_ASSERT(mZDataChunkSize >= MIN_CHUNK_SIZE);

    if(fileLen >= filePos) {
      const file_pos_t remaining = fileLen - filePos;
      if (remaining) {
        const size_t peerFileBufferSize = mSession->getPeerCapabilities().getFileBufferSize();

        const file_pos_t zdataWindowSize = mZDataWindowSize && peerFileBufferSize ?
            /* none is zero */ std::min(mZDataWindowSize, peerFileBufferSize) :
            /* one or both are zero */ mZDataWindowSize + peerFileBufferSize;

        const file_pos_t lastZackFilePos = mTransmitState.getLastZackFilePos();
        ZMODEM_ASSERT(filePos >= lastZackFilePos);

        // If there is neither a mZDataWindowSize nor a peerFileBufferSize,
        // the window size is assumed to be infinite.
        const file_pos_t zdataWindowGap = zdataWindowSize > 0 ?
            zdataWindowSize - (filePos - lastZackFilePos) : std::numeric_limits<file_pos_t>::max();

        const file_pos_t chunkSizeUpperLimit = std::min(remaining, zdataWindowGap);

        mLastZDataChunkSize = std::min(chunkSizeUpperLimit, mZDataChunkSize);

        const file_pos_t nextPos = (filePos + mLastZDataChunkSize);
        ZMODEM_ASSERT(nextPos <= fileLen);

        // If mZDataWindowSize is 0, we want a ZACK after each chunk. Otherwise
        // we request a ZACK when the window size is reached.
        const bool zdataWindowSizeReached = (not mZDataWindowSize)
            || (nextPos - lastZackFilePos) >= zdataWindowSize;

        const TxFrame::CRC_OPTION crcOption = getCrcOption_((fileLen - nextPos) == 0,
          zdataWindowSizeReached);

        {
          uint8_t *buffer = new uint8_t[mLastZDataChunkSize];

          mReadFileHandling.readBytes(mTransmitState.getFileHandle(), filePos, buffer, mLastZDataChunkSize);
          const bool bNewFrameRequest = mTransmitState.onSendingZDATA(nextPos);

          ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, dleSeqToSemantics(crcDleSeq(crcOption)[1]), "filePos", filePos);
          getTxFrame().send_ZDATA(buffer, mLastZDataChunkSize, filePos, bNewFrameRequest, crcOption);

          delete[] buffer;
        }

        mZackExpected = TxFrame::isZackExpected(crcOption);
        return fileLen - nextPos;
      }
    }

    mZackExpected = false;
    return 0;
  }

ZSender::EVENT ZSender::do_TRANSMITTING_ZDATA()
  {
    ZMODEM_ASSERT(mTransmitState.getFileHandle());
    if (mSession->rxAvailable()) {
      const RxFrame::EVENT rxFrameEvent = receive_();

      // Note that a ZACK or ZNAK is not expected in the ZDATA transmission state.
      // In case of an error, a ZRPOS is expected instead.
      switch (rxFrameEvent) {
        case RxFrame::NONE:
          break;

        case RxFrame::ZRPOS_RECEIVED: {
          const file_pos_t filePos = mHeader.getFilePos();
          ZMODEM_LOGC_DEBUG(AnsiiEscape::ANSI_CYAN, MY_LOG_SOURCE,
            make_StringableEnum(szRxFrameEventName, rxFrameEvent), filePos);
          mTransmitState.onFilePosReceived(filePos);
          break;
        }

        case RxFrame::ZABORT_RECEIVED:
          return onAbortReceived_(SESSION_ABORTED_BY_PEER);

        default:
          ZMODEM_LOG_WARNING(MY_LOG_SOURCE, make_StringableEnum(szRxFrameEventName, rxFrameEvent));
          break;
      }
    }

    return send_ZDATA();
  }

inline void ZSender::startTimer_()
  {
    mTimer = millis();
  }

inline bool ZSender::isTimerElapsed(const uint32_t elapseTime)
  {
    const uint32_t delta = millis() - mTimer;
    return delta >= elapseTime;
  }

RxFrame::EVENT ZSender::receive_()
  {
    const size_t maxRxBytesToProcess = mSession->getMaxRxBytesToProcess();
    size_t i = maxRxBytesToProcess;
    while ((not maxRxBytesToProcess || i--) && mSession->rxAvailable()) {
      const int received = mSession->rxRead();
      if (mSessionAbortDetector.onRx(received) == SessionAbortDetector::SESSION_ABORT_RECEIVED) {
        const EVENT senderEvent = onAbortReceived_(SESSION_ABORTED_BY_PEER);
        ZMODEM_LOG_DEBUG(MY_LOG_SOURCE, make_StringableEnum(szRxSenderEventName, senderEvent));
        return RxFrame::ZABORT_RECEIVED;
      }

      const RxFrame::EVENT event = mRxFrame.onRx(received, mHeader, mSubPacket, false);
      if (event != RxFrame::NONE) {
        return event;
      }
    }

    // no bytes available
    return RxFrame::NONE;
  }

ZSender::EVENT ZSender::reset_(EVENT event)
  {
    mLastTransferredFile.clear();
    mFilesToSend = nullptr;
    mSubPacket.clear();
    mHeader.clear();
    mRetryCounter = 0;
    mState = IDLE;
    return event;
  }

inline void ZSender::ensureCurrentFileClosed_()
  {
    const file_handle_t fileHandle = mTransmitState.clear();
    if (fileHandle) {
      mReadFileHandling.close(fileHandle);
    }
  }

ZSender::EVENT ZSender::onAbortReceived_(EVENT event)
  {
    ensureCurrentFileClosed_();
    mRxFrame.reset();
    getTxFrame().abort();
    return reset_(event);
  }

} /* namespace ZModemNonBlocking */

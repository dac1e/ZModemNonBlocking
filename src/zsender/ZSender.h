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

#ifndef ZSENDER_ZSENDER_H_
#define ZSENDER_ZSENDER_H_

#include "zcommon/ZSessionEvent.h"
#include "zcommon/StateMachineState.h"
#include "zcommon/IFilePosProvider.h"
#include "zdecoder/RxFrame.h"
#include "zencoder/TxFrame.h"
#include "zsender/TransmitState.h"
#include "zdecoder/SessionAbortDetector.h"

namespace ZModemNonBlocking {

class ZSession;
class IReadFileHandling;
class IBatchOfFilesProvider;

class ZSender: public IFilePosProvider {
public:
  static constexpr uint32_t ZRQINIT_REPEAT_PERIOD_DEFAULT = 10000; // milliseconds
  static constexpr uint32_t ZFILE_REPEAT_PERIOD_DEFAULT = 10000;   // milliseconds
  static constexpr uint32_t ZEOF_REPEAT_PERIOD_DEFAULT = 10000;    // milliseconds
  static constexpr uint32_t ZFIN_RESPONSE_TIMEOUT_DEFAULT = 1000; // milliseconds

  static constexpr uint16_t DEFAULT_WINDOW_SIZE = 8192;
  static constexpr uint16_t DEFAULT_CHUNK_SIZE  = 1024;
  static constexpr uint16_t MIN_CHUNK_SIZE = 8;

  enum EVENT {
    NONE,
    SESSION_FINISHED,
    SESSION_ABORTED,
    SESSION_ABORTED_BY_OPEN_FILE_ERROR,
    SESSION_ABORTED_BY_RETRY_COUNTER,
    SESSION_ABORTED_BY_PEER,
    SESSION_ABORTED_BY_PEER_ZFERR,

    INITIATED_ZRQINIT,
    INITIATED_ZFILE_TRANSFER,
    ELICITED_ZACK_UPON_ZDATA,
    CONTINUED_ZDATA_UPON_ZACK,
    ZFIN_SENT,
  };

  static ZSESSION_EVENT toSessionEvent(const enum EVENT event)
    {
      if(event == SESSION_FINISHED) {
        return ZSESSION_EVENT::FINISHED;
      }
      if(event >= SESSION_ABORTED && event <= SESSION_ABORTED_BY_OPEN_FILE_ERROR) {
        return ZSESSION_EVENT::ABORTED;
      }
      return ZSESSION_EVENT::NONE;
    }

  enum STATE {
    IDLE,
    WAITING_FOR_ZRINIT,
    WAITING_FOR_ZRPOS,
    TRANSMITTING_ZDATA,
    WAITING_FOR_ZACK,
    WAITING_FOR_ZFIN,
    WAITING_FOR_LAST_CHUNK_RESPONSE,
  };

  static const char* stateToText(const STATE& state);

  static const char* eventToText(const EVENT& event);

  ZSender(const IReadFileHandling& readFileHandling);
  void setSession(ZSession *session);

  bool isBusy() const {return ((mFilesToSend != nullptr) || (getTxFifoSize() > 0));}

  EVENT abortSession(EVENT event);
  EVENT abort_(EVENT event);

  EVENT update();

  // Must be a zero terminated string
  bool setAttnSequence(const char *const attn);

  // Set the number of payload bytes that are placed in all sub packets of a single ZDATA frame.
  void setZDataWindowSize(uint16_t value = DEFAULT_WINDOW_SIZE) {mZDataWindowSize = value;}
  uint16_t getZDataWindowSize() const {return mZDataWindowSize;}

  // The number of payload bytes that are transmitted in a single ZDATA frame sub packet.
  bool setZDataChunkSize(uint16_t chunkSize = DEFAULT_CHUNK_SIZE);
  uint16_t getZDataChunkSize() const {return mZDataChunkSize;};

  // Return true on success. Return false if other file batch in progress.
  // Note that the file batch provider must exist, as long as the file
  // transfer is in progress.
  bool sendFiles(IBatchOfFilesProvider &fileBatchProvider);

  // Return the number of bytes pending in the transmission fifo.
  size_t getTxFifoSize() const {return getSession().getTxFifoSize();}

  void set_ZRQINIT_RepeatPeriod(uint32_t millisec){mZRQINIT_RepeatPeriod = millisec;}
  void set_ZFILE_RepeatPeriod(uint32_t millisec){mZFILE_RepeatPeriod = millisec;}
  void set_ZEOF_RepeatPeriod(uint32_t millisec){mZEOF_RepeatPeriod = millisec;}
  void set_ZFIN_ResponseTimeout(uint32_t millisec){mZFIN_ResponseTimeout = millisec;}

  const ZSession& getSession() const {return *mSession;}
  ZSession& getSession() {return *mSession;}

#if not NO_ZMODEM_TEST
protected:
  virtual bool onZackReceived(const file_pos_t filePos);
#else
private:
  inline bool onZackReceived(const file_pos_t filePos);
#endif
  EVENT do_IDLE();
  EVENT do_TRANSMITTING_ZDATA();
  EVENT do_WAITING_FOR_ZRINIT();
  EVENT do_WAITING_FOR_ZRPOS();
  EVENT do_WAITING_FOR_ZACK();
  EVENT do_WAITING_FOR_ZFIN();
  EVENT do_WAITING_FOR_LAST_CHUNK_RESPONSE();

  EVENT switchState(STATE state, EVENT event);
  EVENT reset(EVENT desiredFormat);
  EVENT onAbortReceived(EVENT event);

  TxFrame::CRC_OPTION getCrcOption(const bool isLastChunk, const bool zdataWindowSizeReached) const;
  size_t send_ZDATA_();
  void ensureCurrentFileClosed();

  // All possible bytes will be received if maxRxBytesToProcess is 0
  RxFrame::EVENT receive();
  EVENT processNextFile(bool bCurrentFileSkipped);
  EVENT concludeLastChunkSent();
  EVENT checkPeerCapabilitiesUpdate();

  void startTimer();
  bool isTimerElapsed(const uint32_t elapseTime);

  EVENT repeat_ZRQINIT();
  EVENT repeat_ZFILE();
  EVENT repeat_ZEOF();
  EVENT repeat_ZFIN();

  EVENT send_ZFILE(EVENT event);
  EVENT send_ZDATA();
  EVENT send_ZDATA_UPON_ZACK();

  bool selectNextFile(bool bCurrentFileSkipped);
  file_pos_t getFilePos() const override;

  const TxFrame& getTxFrame()const {return mRxFrame.getTxFrame();}
  TxFrame& getTxFrame() {return mRxFrame.getTxFrame();}

  static constexpr uint32_t ZACK_WAIT_PERIOD = 10000;

  const IReadFileHandling& mReadFileHandling;
  IBatchOfFilesProvider* mFilesToSend;

  ZSession* mSession;
  TransmitState mTransmitState;
  StateMachineState<STATE> mState;
  SessionAbortDetector mSessionAbortDetector;

  RxFrame mRxFrame;

  SubPacket mSubPacket;
  Header mHeader;

  // The maximum number of ZData frame subpacket before a new ZData frame is
  // created. No limit if set to 0.
  size_t mZDataWindowSize;

  bool mZackExpected;

  file_pos_t mZDataChunkSize;
  file_pos_t mLastZDataChunkSize;

  static constexpr size_t MAX_FILE_TRANSFER_ERRORS = 3;
  size_t mFileTransferErrorCounter;

  static constexpr size_t MAX_ZFIN_RETRIES = 3;
  static constexpr size_t MAX_RETRIES = 6;
  uint32_t mTimer;
  int mRetryCounter;

  uint32_t mZRQINIT_RepeatPeriod;// in milliseconds
  uint32_t mZFILE_RepeatPeriod;  // in milliseconds
  uint32_t mZEOF_RepeatPeriod;   // in milliseconds
  uint32_t mZFIN_ResponseTimeout;// in milliseconds

  IBatchOfFilesProvider::iterator mLastTransferredFile;
};

} /* namespace ZModemNonBlocking */

#endif /* ZSENDER_ZSENDER_H_ */

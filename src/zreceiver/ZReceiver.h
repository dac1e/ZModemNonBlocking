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

#pragma one

#ifndef DECODER_RECEIVER_H_
#define DECODER_RECEIVER_H_

#include "zcommon/ZSessionEvent.h"
#include "zcommon/StateMachineState.h"
#include "zdecoder/RxFrame.h"
#include "zencoder/TxFrame.h"
#include "zdecoder/SessionAbortDetector.h"
#include "zreceiver/ReceiveState.h"
#include "zcommon/IFilePosProvider.h"

namespace ZModemNonBlocking {

static constexpr size_t ZMODEM_MAX_HEADER_LEN = 21;

class ZSession;
class IWriteFileHandling;
class ZfileSubPacketParser;

class ZReceiver : public IFilePosProvider {
public:
  static constexpr uint32_t ZRINIT_REPEAT_PERIOD = 10000; // milliseconds
  static constexpr uint32_t ZRPOS_REPEAT_PERIOD =  10000; // milliseconds
  static constexpr uint32_t OO_TIMEOUT = 30000; // milliseconds, Over And Out sequence

  enum EVENT {
    NONE,
    SESSION_FINISHED,
    SESSION_ABORTED,
    SESSION_ABORTED_BY_RETRY_COUNTER,
    SESSION_ABORTED_BY_PEER,
    SESSION_ABORTED_BY_DISK_FULL,

    FILE_SKIPPED,
    FILE_TRANSFER_STARTED,
    FILE_DATA_WRITTEN,
    FILE_TRANSFER_COMPLETED,
    FILE_BATCH_COMPLETED,
    FATAL_FILE_ERROR,
    UNEXPECTED_FRAME,
    CORRUPTED_FRAME_RECEIVED,
    ATTN_RECEIVED
  };

  static ZSESSION_EVENT toSessionEvent(const enum EVENT event)
    {
      if(event == SESSION_FINISHED) {
        return ZSESSION_EVENT::FINISHED;
      }

      if(event == SESSION_ABORTED_BY_DISK_FULL) {
        return ZSESSION_EVENT::ABORTED_DISK_FULL;
      }

      if(event >= SESSION_ABORTED && event <= SESSION_ABORTED_BY_PEER) {
        return ZSESSION_EVENT::ABORTED;
      }

      return ZSESSION_EVENT::NONE;
    }

  static const char* eventToText(const EVENT& event);

  enum STATE {
    WAITING_FOR_ZFILE,
    RECEIVING_ZDATA,
    WAITING_FOR_TX_FIFO_EMPTY,
    WAITING_FOR_OO, // Over And Out sequence
  };

  static const char* stateToText(const STATE& state);

  ZReceiver(const IWriteFileHandling& writeFileHandling);
  void setSession(ZSession *session) override;

  bool isBusy() const  {return mReceiveState.isBusy();}
  EVENT abortSession(EVENT event);

  EVENT abort_(const EVENT event, const STATE state);
  EVENT abort_(const EVENT event) {return abort_(event, WAITING_FOR_ZFILE);};

  // Must be called frequently to drive the state machine
  EVENT update();

  const IWriteFileHandling& getWriteFileHandling() const {return mWriteFileHandling;}
  const ReceiveState& getReceiveState() const { return mReceiveState; }
  ReceiveState& getReceiveState() { return mReceiveState; }
  file_pos_t getFilePos() const override;
  EVENT rewindToConfirmedFilePos(const bool bFilePosAvailable, const RxFrame::EVENT rxFrameEvent);

  // Return the number of bytes pending in the transmission fifo.
  size_t getTxFifoSize() const {return getSession().getTxFifoSize();}
  const ZSession& getSession() const {return *mSession;}
  ZSession& getSession() {return *mSession;}

  void set_ZRINIT_RepeatPeriod(uint32_t millisec){mZRINIT_RepeatPeriod = millisec;}
  void set_ZRPOS_RepeatPeriod(uint32_t millisec){mZRPOS_RepeatPeriod = millisec;}

  void send_ZRINIT() {getTxFrame().send_ZRINIT(HEADER_FORMAT::HEX16);}

#if not NO_ZMODEM_TEST
protected:
  virtual void updateReceiveState_(const bool bFilePosAvailable);
#else
private:
  inline void updateReceiveState_(const bool bFilePosAvailable);
#endif

  EVENT onRx(const uint8_t received);
  EVENT onZFileReceived();

  inline EVENT do_WAITING_FOR_ZFILE(const RxFrame::EVENT rxFrameEvent);
  inline EVENT do_RECEIVING_ZDATA(const RxFrame::EVENT rxFrameEvent);

  EVENT reset(const EVENT event, const STATE state);
  EVENT reset(const EVENT event) {return reset(event, WAITING_FOR_ZFILE);};

  EVENT beginFileTransfer(const char *const szFilePath, file_pos_t startPos, file_pos_t expectedFileLen,
    const ZfileSubPacketParser &subPacketParser);
  EVENT skipFileTransfer();
  EVENT evaluateZfileFrame(const ZfileSubPacketParser &subPacketParser, ReceiveState &receiveState,
    const char *const szFilePath);

  inline EVENT switchState(STATE state, EVENT event = NONE) {mState = state; return event;}

  EVENT writeFile(const bool bFilePosAvailable, const RxFrame::EVENT rxFrameEvent);
  bool writeFileWithCnlConversion();
  bool writeFileTransparent();
  void ensureCurrentFileClosed(const bool busy);

  const TxFrame& getTxFrame()const {return mRxFrame.getTxFrame();}
  TxFrame& getTxFrame() {return mRxFrame.getTxFrame();}
  void startTimer();
  void stopTimer();
  bool isTimerElapsed(const uint32_t elapseTime);

  const IWriteFileHandling& mWriteFileHandling;
  ZSession* mSession;
  ReceiveState mReceiveState;
  StateMachineState<STATE> mState;
  SessionAbortDetector mSessionAbortDetector;
  RxFrame mRxFrame;

  SubPacket mSubPacket;
  Header mHeader;

  uint32_t mZRINIT_RepeatPeriod;
  uint32_t mZRPOS_RepeatPeriod;

  static constexpr size_t MAX_RETRIES = 6;
  bool mTimerActive;
  uint32_t mTimer;
  int mRetryCounter;
  int mOOCounter; // Over And Out sequence

  // Buffer closure event across WAITING_TX_FIFO_EMPTY state.
  EVENT mSessionClosureEvent;

};

extern const char* const szUnhandledOverwriteLogic;
extern const char* const szRxReceiverEventName;
extern const char* const szRxFrameEventName;

} /* namespace ZModemNonBlocking */

#endif /* DECODER_RECEIVER_H_ */

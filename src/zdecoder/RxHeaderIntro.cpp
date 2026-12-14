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

#include "zdecoder/RxHeaderIntro.h"

#include "zcommon/ZSession.h"
#include "zcommon/ZModemConstants.h"
#include "zlog/ZModemLogger.h"
#include "zlog/ZModemLogSources.h"

static constexpr uint32_t MY_LOG_SOURCE = ZModemNonBlocking::LOGSRC_RX_HEADER_INTRO;

namespace ZModemNonBlocking {

const char* RxHeaderIntro::stateToText(const RxHeaderIntro::STATE& state)
  {
    static const char *const szRxFrameState[] = {
        "IDLE", "ZPAD1_RECEIVED", "ZPAD2_RECEIVED", "BIN_ZDLE_RECEIVED", "HEX_ZDLE_RECEIVED", };
    return szRxFrameState[state];
  }

template<> const char* (*const StringableEnum<RxHeaderIntro::EVENT>::mToString)(const RxHeaderIntro::EVENT&) = RxHeaderIntro::eventToText;

const char* RxHeaderIntro::eventToText(const RxHeaderIntro::EVENT& event) {
  static const char *const szRxFrameEvent[] = {
  "NONE",
  "BIN_CRC_16_RECEIVED",
  "BIN_CRC_32_RECEIVED",
  "HEX_CRC_16_RECEIVED",
  "INVALID_INTRO_RECEIVED",
  };
  return szRxFrameEvent[event];
};

template<> const char* (*const StringableEnum<RxHeaderIntro::STATE>::mToString)(
  const RxHeaderIntro::STATE&) = RxHeaderIntro::stateToText;

template<> const uint32_t StateMachineState<RxHeaderIntro::STATE>::mLogSource = MY_LOG_SOURCE;

RxHeaderIntro::RxHeaderIntro() :
    mState(IDLE)
  {
  }

void RxHeaderIntro::setSession(ZSession *session)
  {
    mState.setSession(session);
  }


RxHeaderIntro::EVENT RxHeaderIntro::do_ZPAD1_RECEIVED(const uint8_t received)
  {
    switch (received) {
      case ZPAD:
        return switchState_(ZPAD2_RECEIVED);

      case ZDLE:
        return switchState_(BIN_ZDLE_RECEIVED);
    }
    return reset_(INVALID_INTRO_RECEIVED);
  }

RxHeaderIntro::EVENT RxHeaderIntro::do_ZPAD2_RECEIVED(const uint8_t received)
  {
    switch (received) {
      case ZDLE:
        return switchState_(HEX_ZDLE_RECEIVED);
    }
    return reset_(INVALID_INTRO_RECEIVED);
  }

RxHeaderIntro::EVENT RxHeaderIntro::do_IDLE(const uint8_t received)
  {
    switch (received) {
      case ZPAD:
        return switchState_(ZPAD1_RECEIVED);
    }
    // Drop any other character than ZPAD
    return keepState_();
  }

RxHeaderIntro::EVENT RxHeaderIntro::do_BIN_ZDLE_RECEIVED(const uint8_t received)
  {
    switch (received) {
      case ZBIN16:
        return reset_(BIN_CRC_16_RECEIVED);

      case ZBIN32:
        return reset_(BIN_CRC_32_RECEIVED);
    }
    return reset_(INVALID_INTRO_RECEIVED);
  }

RxHeaderIntro::EVENT RxHeaderIntro::do_HEX_ZDLE_RECEIVED(const uint8_t received)
  {
    switch (received) {
      case ZHEX16:
        return reset_(HEX_CRC_16_RECEIVED);
    }
    return reset_(INVALID_INTRO_RECEIVED);
  }

RxHeaderIntro::EVENT RxHeaderIntro::onRx(const uint8_t received)
  {
    switch (mState) {
      case IDLE:
        return do_IDLE(received);

      case BIN_ZDLE_RECEIVED:
        return do_BIN_ZDLE_RECEIVED(received);

      case HEX_ZDLE_RECEIVED:
        return do_HEX_ZDLE_RECEIVED(received);

      case ZPAD1_RECEIVED:
        return do_ZPAD1_RECEIVED(received);

      case ZPAD2_RECEIVED:
        return do_ZPAD2_RECEIVED(received);
    }

    ZMODEM_LOG_FATAL_ERROR(make_StringableEnum(szUnhandledState, mState));
    return reset_(NONE);
  }

} /* namespace ZModemNonBlocking */

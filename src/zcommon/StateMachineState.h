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

#ifndef ZDECODER_STATEMACHINESTATE_H_
#define ZDECODER_STATEMACHINESTATE_H_

#include <stdint.h>

#include "zlog/StateTransitionString.h"
#include "zlog/ZModemLogger.h"

namespace ZModemNonBlocking {

class ZSession;

template<typename STATE>
class StateMachineState : public StringableEnum<STATE> {
  typedef StringableEnum<STATE> base_class_t;
  typedef STATE state_t;
  ZSession* mSession;
  static const uint32_t mLogSource;

public:
  StateMachineState(const state_t state, const char *const prefix = nullptr) :
    base_class_t(state, prefix), mSession(nullptr)
    {
    }

  inline void setSession(ZSession *session) {mSession = session;}
  inline const ZSession& getSession() const {return *mSession;}
  inline ZSession& getSession() {return *mSession;}

  inline const StateMachineState& operator=(const state_t newValue)
    {
      if(newValue != base_class_t::mValue) {
        ZMODEM_LOG_STATE_TRANSITION(mLogSource,
          StateTransitionString(base_class_t::mToString(base_class_t::mValue),
            base_class_t::mToString(newValue)));
        base_class_t::mValue = newValue;
      }
    }

  inline operator const state_t&() const {return base_class_t::mValue;}
};

template<typename STATE>
inline StringableEnum<STATE> make_StringableEnum(const StateMachineState<STATE> &value)
  {
    return StringableEnum<STATE>(static_cast<const STATE&>(value), nullptr);
  }

template<typename STATE>
inline StringableEnum<STATE> make_StringableEnum(const char *const prefix, const StateMachineState<STATE> &value)
  {
    return StringableEnum<STATE>(static_cast<const STATE&>(value), prefix);
  }

} /* namespace ZModemNonBlocking */

#endif /* ZDECODER_STATEMACHINESTATE_H_ */

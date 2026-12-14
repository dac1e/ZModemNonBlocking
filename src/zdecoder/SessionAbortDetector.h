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

#ifndef ZDECODER_SESSIONABORTDETECTOR_H_
#define ZDECODER_SESSIONABORTDETECTOR_H_

#include <stddef.h>
#include <stdint.h>

namespace ZModemNonBlocking {

class SessionAbortDetector {

public:
  enum EVENT {
    NONE, SESSION_ABORT_RECEIVED
  };

  EVENT onRx(const uint8_t received);

  SessionAbortDetector();

private:
  EVENT reset_(EVENT event) {mCANcharCounter = 0; return event;}
  size_t mCANcharCounter;

};

} /* namespace ZModemNonBlocking */

#endif /* ZDECODER_SESSIONABORTDETECTOR_H_ */

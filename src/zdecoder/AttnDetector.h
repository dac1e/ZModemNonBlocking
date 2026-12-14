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

#ifndef ZDECODER_ATTNDETECTOR_H_
#define ZDECODER_ATTNDETECTOR_H_

#pragma once

#include <stdint.h>
#include <stddef.h>

#include "zutilities/RingBuffer.h"

namespace ZModemNonBlocking {

class ZSession;

class AttnDetector {
public:
  enum EVENT {
    NONE, ATTN_RECEIVED
  };

  AttnDetector(ZSession* session);
  EVENT onRx(const uint8_t received);

private:
  EVENT reset_(EVENT event) {mReceived.reset(); return event;}
  const ZSession& getSession_() const {return *mSession;}
  ZSession& getSession_() {return *mSession;}

  ZSession* mSession;
  RingBuffer<uint8_t, 32> mReceived;
};

} /* namespace ZModemNonBlocking */

#endif /* ZDECODER_ATTNDETECTOR_H_ */

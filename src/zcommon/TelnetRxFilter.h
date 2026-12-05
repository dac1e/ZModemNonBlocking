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

#ifndef ZCOMMON_TELNETRXFILTER_H_
#define ZCOMMON_TELNETRXFILTER_H_

#include <stdint.h>

class TelnetRxFilter {
private:
  int mResult;

  enum State {
    DATA,       // Normal data stream
    IAC,        // 0xFF (IAC) received
    OPTION,     // 0xFB..0xFE received, waiting for 1 option byte
    SUBNEG,     // 0xFA (SB) received, ignoring bytes until IAC SE
    SUBNEG_IAC  // 0xFF received inside a subnegotiation block
  };

  State state;

  // Processes a single received byte.
  // Returns:
  //   0..255 : Valid payload byte for ZMODEM
  //   -1     : Byte was consumed/discarded by the Telnet filter
  int processByte_(uint8_t b);

public:
  TelnetRxFilter() :
    mResult(-1), state(DATA)
    {
    }

  inline bool processByte(uint8_t b)
    {
      mResult = processByte_(b);
      return mResult >= 0;
    }

  inline bool available() const {
      return mResult >= 0;
  }

  inline int read()
    {
      const int result = mResult;
      mResult = -1;
      return result;
    }

  // Optional: Reset state on disconnect/reconnect
  void reset();

};
#endif /* ZCOMMON_TELNETRXFILTER_H_ */

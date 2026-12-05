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

#include "zcommon/TelnetRxFilter.h"

int TelnetRxFilter::processByte_(uint8_t b)
  {
    switch(state) {
      case DATA:
        if(b == 0xFF) {
          // IAC
          state = IAC;
          return -1;
        }
        return b;
      case IAC:
        if(b == 0xFF) {
          // Escaped 0xFF -> pass through as a literal 0xFF payload byte
          state = DATA;
          return 0xFF;
        }
        if(b >= 0xFB && b <= 0xFE) {
          // WILL (0xFB), WONT (0xFC), DO (0xFD), DONT (0xFE)
          // -> Exactly 1 option byte follows
          state = OPTION;
          return -1;
        }
        if(b == 0xFA) {
          // SB (Subnegotiation) -> Ignore everything until IAC SE (0xFF 0xF0)
          state = SUBNEG;
          return -1;
        }
        // Discard all other 2-byte Telnet commands (NOP, AYT, GA, DM, etc.)
        state = DATA;
        return -1;
      case OPTION:
        // Discard the option byte and return to normal data mode
        state = DATA;
        return -1;
      case SUBNEG:
        if(b == 0xFF) {
          state = SUBNEG_IAC;
        }
        return -1;
      case SUBNEG_IAC:
        if(b == 0xF0) {
          // SE (End of Subnegotiation) reached
          state = DATA;
        } else if(b != 0xFF) {
          // If not an escaped 0xFF inside SB, continue ignoring
          state = SUBNEG;
        }

        return -1;
    }
    state = DATA;
    return -1;
  }

void TelnetRxFilter::reset()
  {
    mResult = -1;
    state = DATA;
  }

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

#ifndef ZUTILITIES_TERMINAL_H_
#define ZUTILITIES_TERMINAL_H_

namespace ZModemNonBlocking {

namespace AnsiiEscape {

extern const char* const ANSI_RESET;
extern const char* const ANSI_BOLD;
extern const char* const ANSI_MAGENTA;
extern const char* const ANSI_CYAN;
extern const char* const ANSI_YELLOW;
extern const char* const ANSI_RED;
extern const char* const ANSI_ORANGE;
extern const char* const ANSI_DARK_ORANGE;
extern const char* const ANSI_GREEN;
extern const char* const ANSI_BLUE;
extern const char* const ANSI_GREY;
extern const char* const ANSI_LIGHT_GREY;

}

} /* namespace ZModemNonBlocking */

#endif /* ZUTILITIES_TERMINAL_H_ */

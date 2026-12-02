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

#include "AnsiiEscape.h"

namespace ZModemNonBlocking {

namespace AnsiiEscape {

const char *const ANSI_RESET =        "\x1B[0m";
const char *const ANSI_BOLD =         "\x1B[1m";
const char* const ANSI_MAGENTA =      "\033[35m";
const char* const ANSI_CYAN =         "\033[36m";
const char* const ANSI_YELLOW =       "\033[33m";
const char *const ANSI_RED =          "\x1B[31m";
const char *const ANSI_ORANGE =       "\033[38;5;208m";
const char *const ANSI_DARK_ORANGE =  "\033[38;5;202m";
const char *const ANSI_GREEN =        "\x1B[32m";
const char *const ANSI_BLUE =         "\x1B[34m";
const char *const ANSI_GREY =         "\x1B[90m";
const char *const ANSI_LIGHT_GREY =   "\033[38;2;200;200;200m";

}

}

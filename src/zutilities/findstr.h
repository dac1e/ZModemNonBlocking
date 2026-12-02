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

#ifndef ZUTILITIES_FINDSTR_H_
#define ZUTILITIES_FINDSTR_H_

#include <stdint.h>
#include <stddef.h>

namespace ZModemNonBlocking {

const uint8_t* findchr(const uint8_t *data, const size_t len, const uint8_t c);
const uint8_t* findstr(const uint8_t *data, const size_t len, const char *str);

}

#endif /* ZUTILITIES_FINDSTR_H_ */

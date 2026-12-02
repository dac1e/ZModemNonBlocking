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

#ifndef ZUTILITIES_PRINTTIMESTAMP_H_
#define ZUTILITIES_PRINTTIMESTAMP_H_

#include <stdlib.h>
#include <stdint.h>

#include "zarduino_dependencies/arduinoStream.h"

namespace ZModemNonBlocking {

extern size_t printTimeStamp(Print &output, const uint32_t timeStamp, const size_t digits);

} /* namespace ZModemNonBlocking */

#endif /* ZUTILITIES_PRINTTIMESTAMP_H_ */

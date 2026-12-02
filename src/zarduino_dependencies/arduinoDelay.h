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

#ifndef ZARDUINO_ARDUINODELAY_H_
#define ZARDUINO_ARDUINODELAY_H_

#ifdef ARDUINO_SAM_DUE

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern uint32_t delay( uint32_t ) ;

#ifdef __cplusplus
}
#endif

#else // #ifdef ARDUINO_SAM_DUE
#include <Arduino.h>
#endif // #ifdef ARDUINO_SAM_DUE

#undef min
#undef max

#endif /* ZARDUINO_ARDUINODELAY_H_ */

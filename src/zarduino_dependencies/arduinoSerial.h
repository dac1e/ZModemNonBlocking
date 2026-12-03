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

#ifndef ZARDUINO_SERIALMAPPING_H_
#define ZARDUINO_SERIALMAPPING_H_

#include <stdint.h>

#ifdef ARDUINO_SAM_DUE

#ifdef __cplusplus

#include <UARTClass.h>
#include <USARTClass.h>

extern UARTClass Serial;
extern USARTClass Serial1;
extern USARTClass Serial2;
extern USARTClass Serial3;

#endif

#else // #ifdef ARDUINO_SAM_DUE

#include <Arduino.h>

#endif // #ifdef ARDUINO_SAM_DUE


// Serial mapping
#ifdef ARDUINO_GIGA
namespace arduino {
class HardwareSerial;
}
typedef arduino::HardwareSerial hardware_serial_t;

#	define RX0_TX0 	Serial1 // connnector label TX , RX
#	define RX1_TX1 	Serial2 // connnector label TX1, RX1
#	define RX2_TX2 	Serial3 // connnector label TX2, RX2
#	define RX3_TX3 	Serial4 // connnector label TX3, RX3
#else
class HardwareSerial;
typedef HardwareSerial hardware_serial_t;

#	define RX0_TX0 	Serial	// connnector label TX , RX
#	define RX1_TX1 	Serial1 // connnector label TX1, RX1
#	define RX2_TX2 	Serial2 // connnector label TX2, RX2
#	define RX3_TX3 	Serial3 // connnector label TX3, RX3
#endif

namespace ZModemNonBlocking {

// Debug Serial baudrate.
static constexpr uint32_t ZMODEM_DEBUG_SERIAL_BAUDRATE  = 115200;

// Delay, so that all printed chars have been sent. Used for logger.
static constexpr unsigned USEC_DELAY_PER_CHAR =
    (15000000L / ZMODEM_DEBUG_SERIAL_BAUDRATE) + 10;

}

#undef min
#undef max

#endif /* ZARDUINO_SERIALMAPPING_H_ */

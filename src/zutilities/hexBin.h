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

#ifndef HEXBIN_H_
#define HEXBIN_H_

#include <stdint.h>
#include <stddef.h>

namespace ZModemNonBlocking {

extern size_t   binToHex(uint8_t *hex, const uint8_t *bin, const size_t len);
extern uint8_t  hexToBin(uint8_t high, uint8_t low);
extern uint32_t hexToBin(const uint8_t *hex, const size_t len);

} // namespace ZModemNonBlocking


#endif /* HEXBIN_H_ */

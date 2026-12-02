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

#ifndef LOGSOURCES_H_
#define LOGSOURCES_H_

#include <stdint.h>

namespace ZModemNonBlocking {

class DynamicByteArray;

/* Each source represented by a bit */
static constexpr uint32_t LOGSRC_BYTE_DECODER    = 0x0001;
static constexpr uint32_t LOGSRC_RX_HEADER_INTRO = 0x0002;
static constexpr uint32_t LOGSRC_RX_HEADER       = 0x0004;
static constexpr uint32_t LOGSRC_RX_SUBPACKET    = 0x0008;
static constexpr uint32_t LOGSRC_RX_FRAME        = 0x0010;
static constexpr uint32_t LOGSRC_RECEIVER        = 0x0020;
static constexpr uint32_t LOGSRC_SENDER          = 0x0040;

static constexpr uint32_t LOGSRC_ALL          =
                          LOGSRC_BYTE_DECODER    |
                          LOGSRC_RX_HEADER_INTRO |
                          LOGSRC_RX_HEADER       |
                          LOGSRC_RX_SUBPACKET    |
                          LOGSRC_RX_FRAME        |
                          LOGSRC_RECEIVER        |
                          LOGSRC_SENDER;

static constexpr uint32_t LOGSRC_DEFAULT      =
                          LOGSRC_RX_FRAME        |
                          LOGSRC_RECEIVER        |
                          LOGSRC_SENDER;

extern const char* logSourcesToString(DynamicByteArray& buffer, const uint32_t logSources);

} // namespace ZModemNonBlocking

#endif /* LOGSOURCES_H_ */

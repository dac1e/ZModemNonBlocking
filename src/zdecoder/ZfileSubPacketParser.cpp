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

#include <cstring>
#include "zdecoder/ZfileSubPacketParser.h"

/**
 * Parses a string token and converts it to a uint64_t.
 * Automatically handles and advances past leading whitespace characters.
 *
 * @param str      Input pointer. Will be updated to point to the character
 *                 immediately following the parsed number.
 * @param base     The numeric base to use (typically 10 for decimal, 8 for octal).
 * @return         The parsed uint32_t value. Returns 0 if no valid digits are found.
 */
static uint64_t strtoull_(const char *&str, int base)
  {
    uint64_t result = 0;

    if(!str)
      return 0;

    // 1. Skip any leading whitespace characters (spaces, tabs)
    while(*str == ' ' || *str == '\t' || *str == '\r' || *str == '\n') {
      str++;
    }

    // 2. Process digits matching the chosen base system
    while(*str != '\0') {
      int digit = -1;

      if(*str >= '0' && *str <= '7') {
        digit = *str - '0';
      } else if(base == 10 && *str >= '8' && *str <= '9') {
        digit = *str - '0';
      } else {
        // Invalid character encountered for the active numeric base system
        break;
      }

      // Keep moving to accumulate the value shifts
      result = (result * base) + digit;
      str++;
    }

    return result;
  }


namespace ZModemNonBlocking {

ZfileSubPacketParser::ZfileSubPacketParser(const SubPacket &subPacket) :
    mSubPacket(subPacket)
  {
    const char *ptr = mSubPacket.toString() + std::strlen(mSubPacket.toString()) + 1;

    // Field 1: File Size (Base 10 Decimal)
    mFileSize = strtoull_(ptr, 10);

    // Field 2: Modification Time (Base 8 Octal)
    mModificationTime = strtoull_(ptr, 8);

    // Field 3: File Mode / Permissions (Base 8 Octal)
    mFileMode = strtoull_(ptr, 8);

    // Field 4: Files Remaining in Batch (Base 10 Decimal)
    mFilesRemaining = strtoull_(ptr, 10);

    mBytesRemaining = strtoull_(ptr, 10);
  }

} /* namespace ZModemNonBlocking */

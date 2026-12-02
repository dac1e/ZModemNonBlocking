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

#include "ZFileSubPacketEncoder.h"
#include "zutilities/StaticArray.h"

namespace ZModemNonBlocking {

typedef StaticArray<uint8_t, 24> byte_array_24_t;

static void reverseBuffer(byte_array_24_t &buffer)
  {
    if(buffer.size() == 0)
      return;

    size_t start = 0;
    size_t end = buffer.size() - 1;
    while(start < end) {
      char c = buffer.at(start);
      buffer[start] = buffer.data()[end];
      buffer[end] = c;
      start++;
      end--;
    }
  }

static size_t uintToDecimalStr(uint64_t value, byte_array_24_t &buffer)
  {
    if(value == 0) {
      buffer.push('0');
      return buffer.size();
    }
    size_t len = 0;
    while(value > 0) {
      buffer.push(static_cast<char>('0' + (value % 10)));
      value /= 10;
    }
    reverseBuffer(buffer);
    return buffer.size();
  }

static size_t uintToOctalStr(uint64_t value, byte_array_24_t &buffer)
  {
    if(value == 0) {
      buffer.push('0');
      return 1;
    }
    while(value > 0) {
      buffer.push(static_cast<char>('0' + (value & 7))); // value % 8
      value >>= 3; // value / 8
    }
    reverseBuffer(buffer);
    return buffer.size();
  }

ZFileSubPacketEncoder::ZFileSubPacketEncoder(const char *const filename, uint64_t fileSize,
  uint64_t utcModification, uint32_t unixMode, uint32_t filesCount, uint64_t bytesCount)
  {

    mValue.push(reinterpret_cast<const uint8_t*>(filename), strlen(filename));
    mValue.push('\0'); // Null terminator for the file name

    // Copy metadata: File size
    {
      byte_array_24_t size_buf;
      uintToDecimalStr(fileSize, size_buf);
      mValue.push(size_buf.data(), size_buf.size());
      mValue.push(static_cast<uint8_t>(' ')); // Separator character
    }

    // Copy metadata: Modification time (Octal format)
    {
      byte_array_24_t time_buf;
      uintToOctalStr(utcModification, time_buf);
      mValue.push(time_buf.data(), time_buf.size());
      mValue.push(static_cast<uint8_t>(' ')); // Separator character
    }

    // Copy metadata: unixMode (Octal format)
    {
      byte_array_24_t mode_buf;
      uintToOctalStr(unixMode, mode_buf);
      mValue.push(mode_buf.data(), mode_buf.size());
      mValue.push(static_cast<uint8_t>(' ')); // Separator character
    }

    // Copy metadata: files count (Decimal format)
    {
      byte_array_24_t files_count_buf;
      const size_t unixModelen = uintToDecimalStr(filesCount, files_count_buf);
      mValue.push(files_count_buf.data(), files_count_buf.size());
      mValue.push(static_cast<uint8_t>(' ')); // Separator character
    }

    // Copy metadata: bytes count (Decimal format)
    {
      byte_array_24_t bytes_count_buf;
      const size_t unixModelen = uintToDecimalStr(bytesCount, bytes_count_buf);
      mValue.push(bytes_count_buf.data(), bytes_count_buf.size());
      mValue.push(static_cast<uint8_t>(' ')); // Separator character
    }
  }
} // namespace ZModemNonBlocking

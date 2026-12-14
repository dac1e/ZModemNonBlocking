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

#ifndef HEADER_H_
#define HEADER_H_

#include <stdint.h>
#include <stddef.h>

#include "zutilities/StaticArray.h"
#include "zfilesys/file_pos_t.h"
#include "zcommon/HeaderFormat.h"
#include "zcommon/ZModemConstants.h"

namespace ZModemNonBlocking {

class ZModemLogger;

class Header : public StaticArray<uint8_t, 9> {
  typedef StaticArray<uint8_t, 9> base_class_t;

  static constexpr int CRC_OFFSET = 5;

  HEADER_FORMAT mHeaderFormat;
  uint16_t mCalculatedCrc16;
  uint32_t mCalculatedCrc32;

  // The last subpacket received for that header
  size_t mSubPacketIndex;

  const uint8_t* getCrcPos_() const {return &data()[CRC_OFFSET];}
  void updateCrc_(const uint8_t byte);

public:
  Header();

  bool isValid() const
    {
      return (mHeaderFormat != HEADER_FORMAT::UNKNOWN) && (size() == (CRC_OFFSET + crcSize(mHeaderFormat)))
          && isCrcOk();
    }
  void setHeaderFormat(HEADER_FORMAT headerFormat) {mHeaderFormat = headerFormat;}
  HEADER_FORMAT getHeaderFormat() const {return mHeaderFormat;}
  FRAME_TYPE getFrameType() const {return static_cast<FRAME_TYPE>(at(FTYPE));}
  void push(const uint8_t received);
  void clear(HEADER_FORMAT headerFormat = HEADER_FORMAT::UNKNOWN);
  bool isCrcOk() const;
  file_pos_t getFilePos() const;
  void incrementSubPacketIndex() {++mSubPacketIndex;}
  size_t subPacketIndex() const {return mSubPacketIndex;}
};

} // namespace ZModemNonBlocking

#endif /* HEADER_H_ */

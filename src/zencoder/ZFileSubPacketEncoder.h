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

#ifndef ZENCODER_ZFILESUBPACKETENCODER_H_
#define ZENCODER_ZFILESUBPACKETENCODER_H_

#include <stdint.h>
#include <stddef.h>
#include <array>

#include "zutilities/DynamicByteArray.h"
#include "zcommon/ZModemConstants.h"

namespace ZModemNonBlocking {

class ZFileSubPacketEncoder {
  DynamicByteArray mValue;

public:
  ZFileSubPacketEncoder(const char *const filename, uint64_t fileSize,
    uint64_t utcModification, uint32_t unixMode, uint32_t filesCount,
    uint64_t bytesCount);

  const uint8_t* get() const {return mValue.data();}
  size_t size() const {return mValue.size() + 1;}
};

} /* namespace ZModemNonBlocking */

#endif /* ZENCODER_ZFILESUBPACKETENCODER_H_ */

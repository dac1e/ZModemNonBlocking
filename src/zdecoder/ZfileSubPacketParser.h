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

#ifndef ZDECODER_ZFILESUBPACKETPARSER_H_
#define ZDECODER_ZFILESUBPACKETPARSER_H_

#include <stddef.h>

#include "zfilesys/file_pos_t.h"
#include "zcommon/SubPacket.h"

namespace ZModemNonBlocking {

class ZfileSubPacketParser {
  const SubPacket& mSubPacket;

  // Field 1: File Size (Base 10 Decimal)
  uint32_t mFileSize;

  // Field 2: Modification Time (Base 8 Octal)
  uint64_t mModificationTime;

  // Field 3: File Mode / Unix Permissions (Base 8 Octal)
  uint32_t mFileMode;

  // Field 4: Files Remaining in Batch (Base 10 Decimal)
  uint32_t mFilesRemaining;

  // Feld 5: Das von dir gewünschte Feld: Gesamt-Bytes aller verbleibenden Dateien (Decimal)
  uint64_t mBytesRemaining;

public:
  ZfileSubPacketParser(const SubPacket &subPacket);

  const char* getFilePath() const {return mSubPacket.toString();}
  file_pos_t getFileLen() const {return mFileSize;}
  uint64_t getModificationTime() const {return mModificationTime;}
  uint32_t getFileMode() const {return mFileMode;}
  uint32_t getFilesRemainig() const {return mFilesRemaining;}
  uint64_t getBytesRemainig() const {return mBytesRemaining;}
};

} /* namespace ZModemNonBlocking */

#endif /* ZDECODER_ZFILESUBPACKETPARSER_H_ */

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

#ifndef ZENCODER_TRANSMITSTATE_H_
#define ZENCODER_TRANSMITSTATE_H_

#include "IBatchOfFilesProvider.h"
#include "zcommon/ZFileTransferOptions.h"
#include "zfilesys/IFileHandling.h"

namespace ZModemNonBlocking {

class TransmitState {
  file_handle_t mFileHandle;
  file_pos_t mFilePos;

  // The file position that came along with last ZACK frame.
  size_t mLastZackFilePos;

  // The last file position plus chunk size that was sent along with the header
  // of a fresh ZDATA frame.
  size_t mLastFrameEndFilePos;

  bool mNewFrameRequired;


public:
  TransmitState();

  file_pos_t getLastZackFilePos() const {return mLastZackFilePos;}
  file_pos_t getFilePos() const {return mFilePos;}
  file_handle_t getFileHandle() const {return mFileHandle;}

  // Set file handle and return old file handle
  file_handle_t setFileHandle(const file_handle_t fileHandle);

  void onDataSent(const file_pos_t count) {mFilePos += count; mNewFrameRequired = false;}
  void onFilePosReceived(const file_pos_t filePos);
  bool onZackReceived(const file_pos_t filePos, size_t recentZDataChunkSize);
  bool onSendingZDATA(const file_pos_t endFilePos);
  void rewindToLastFrameEndFilePos();

  file_handle_t clear();
};

} /* namespace ZModemNonBlocking */

#endif /* ZENCODER_TRANSMITSTATE_H_ */

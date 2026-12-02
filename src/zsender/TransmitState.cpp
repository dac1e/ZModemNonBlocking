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

#include "TransmitState.h"

namespace ZModemNonBlocking {

TransmitState::TransmitState() :
    mFileHandle(0), mFilePos(0), mLastZackFilePos(0), mLastFrameEndFilePos(0), mNewFrameRequired(false)
  {
  }

file_handle_t TransmitState::setFileHandle(const file_handle_t fileHandle)
  {
    ZMODEM_ASSERT (fileHandle);
    file_handle_t result = mFileHandle;
    mFileHandle = fileHandle;
    return result;
  }

bool TransmitState::onSendingZDATA(const file_pos_t endFilePos)
  {
    if(mNewFrameRequired) {
      mLastFrameEndFilePos = endFilePos;
    }
    return mNewFrameRequired;
  }

file_handle_t TransmitState::clear() {
  file_handle_t result = mFileHandle;
  mLastFrameEndFilePos = 0;
  mFileHandle = 0;
  mFilePos = 0;
  return result;
}

void TransmitState::onFilePosReceived(const file_pos_t filePos)
  {
    mLastFrameEndFilePos = filePos;
    mLastZackFilePos = filePos;
    mFilePos = filePos;
    mNewFrameRequired = true;
  }

void TransmitState::rewindToLastFrameEndFilePos()
  {
    // Rewind to last file pos plus chunk size that was sent along with a new ZData frame.
    mLastZackFilePos = mLastFrameEndFilePos;
    mFilePos = mLastFrameEndFilePos;
  }

bool TransmitState::onZackReceived(const file_pos_t filePos, size_t recentZDataChunkSize)
  {
    const file_pos_t expectedFilePos = mFilePos + recentZDataChunkSize;
    if(filePos != expectedFilePos) {
      mNewFrameRequired = true;

      // Rewind to last file pos plus chunk size that was sent along with a new ZData frame.
      return false;
    }

    mLastZackFilePos = filePos;
    mFilePos = filePos;
    return true;
  }
} /* namespace ZModemNonBlocking */

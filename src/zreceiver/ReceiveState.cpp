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

#include "zreceiver/ReceiveState.h"
namespace ZModemNonBlocking {

ReceiveState::ReceiveState() :
    mExpectedFileLen(0), mFileHandle(0), mStartPos(0), mBytesReceived(0),
    mZdataEndedWithWinEolFirstChar(false), mBusy(false)
  {
  }

file_handle_t ReceiveState::clear(const bool busy)
  {
    mZFileTransferOptions.mZF0_ConversionOptions.clear();
    mZFileTransferOptions.mZF1_ManagementOptions.clear();
    mZFileTransferOptions.mZF2_TransportOptions.clear();

    mLastTransferredFilePath.clear();
    mZdataEndedWithWinEolFirstChar = false;
    mExpectedFileLen = 0;
    mStartPos = 0;
    mBusy = busy;

    file_handle_t result = mFileHandle;
    mFileHandle = 0;
    mBytesReceived = 0;

    mConfirmed.clear();

    return result;
  }

file_handle_t ReceiveState::setFileHandle(const file_handle_t fileHandle)
  {
    ZMODEM_ASSERT (fileHandle);
    file_handle_t result = mFileHandle;
    mFileHandle = fileHandle;
    return result;
  }

}

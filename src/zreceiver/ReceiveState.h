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

#ifndef ZDECODER_RECEIVESTATE_H_
#define ZDECODER_RECEIVESTATE_H_


#include <stdint.h>

#include "zutilities/DynamicByteArray.h"
#include "zcommon/ZFileTransferOptions.h"
#include "zfilesys/IFileHandling.h"

namespace ZModemNonBlocking {

class  ReceiveState {
  file_handle_t mFileHandle;

  DynamicByteArray mLastTransferredFilePath;
  ZFileTransferOptions mZFileTransferOptions;

public:

  file_pos_t mExpectedFileLen;
  file_pos_t mStartPos;
  file_pos_t mBytesReceived;
  bool mBusy;

  // mWinEolFirstChar is needed to handle conversion option CNL when \r\n sequence is is split across different ZDATA packtets.
  bool mZdataEndedWithWinEolFirstChar;

  struct Confirmed {
    file_pos_t mBytesReceived;
    file_pos_t mWriteFilePos;
    bool mZdataEndedWithWinEolFirstChar;
    Confirmed() :
        mBytesReceived(0), mWriteFilePos(), mZdataEndedWithWinEolFirstChar(false) {
    }

    void clear() {
      mBytesReceived = 0, mWriteFilePos = 0; mZdataEndedWithWinEolFirstChar = false;
    }
  } mConfirmed;

  ReceiveState();

  void setFilePath(const char* const filePath) {mLastTransferredFilePath.fromString(filePath);}

  const CONVERSION_OPTIONS& getConversionOptions() const {return mZFileTransferOptions.mZF0_ConversionOptions;}
  const MANAGEMENT_OPTIONS& getManagementOptions() const {return mZFileTransferOptions.mZF1_ManagementOptions;}
  const TRANPORT_OPTIONS&   getTransportOptions()  const {return mZFileTransferOptions.mZF2_TransportOptions;}

  CONVERSION_OPTIONS& getConversionOptions() {return mZFileTransferOptions.mZF0_ConversionOptions;}
  MANAGEMENT_OPTIONS& getManagementOptions() {return mZFileTransferOptions.mZF1_ManagementOptions;}
  TRANPORT_OPTIONS&   getTransportOptions()  {return mZFileTransferOptions.mZF2_TransportOptions;}

  const char* getLastTransferredFilePath() const {return mLastTransferredFilePath.toString();}

  // Return current file handle
  file_handle_t getFileHandle() const {return mFileHandle;}

  // Set file handle and return old file handle
  file_handle_t setFileHandle(const file_handle_t fileHandle);

  file_handle_t clear(const bool busy);

  bool isBusy() const {return mBusy;}

  void confirmBytesReceived(file_pos_t writeFilePos) {
    mConfirmed.mZdataEndedWithWinEolFirstChar = mZdataEndedWithWinEolFirstChar;
    mConfirmed.mBytesReceived = mBytesReceived;
    mConfirmed.mWriteFilePos = writeFilePos;
  }

  file_pos_t rewindToConfirmed() {
    mZdataEndedWithWinEolFirstChar = mConfirmed.mZdataEndedWithWinEolFirstChar;
    mBytesReceived = mConfirmed.mBytesReceived;
    return mConfirmed.mWriteFilePos;
  }
};

}

#endif /* ZDECODER_RECEIVESTATE_H_ */

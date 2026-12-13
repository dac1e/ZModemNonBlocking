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

#ifndef ZCOMMON_ZSESSION_H_
#define ZCOMMON_ZSESSION_H_

#include <Print.h>
#include "zutilities/DynamicByteArray.h"

#include "zlog/ZModemLogger.h"
#include "zcommon/Capabilities.h"
#include "zcommon/HeaderFormat.h"
#include "zcommon/ZModemAssert.h"
#include "zcommon/TelnetRxFilter.h"
#include "zcommon/IFilePosProvider.h"
#include "zfilesys/file_pos_t.h"
#include "zutilities/DeferredOutputStream.h"

namespace ZModemNonBlocking {

class ZSession {
public:
  ZSession(IFilePosProvider* filePosProvider, Stream* logStream = nullptr, const char* const loggerName = nullptr);
  ~ZSession();

  file_pos_t getFilePos() const;

  void setTxStream(Print* txStream) {mTxStream.setOstream(txStream);}
  DeferredOutputStream& getTxStream() const;

  void setRxStream(Stream* rxStream) {mRxStream = rxStream;}

  bool rxAvailable();
  int rxRead();
  int rxPeek() {return mRxStream ? mRxStream->peek() : -1;}

  bool hasTxStream() const {return mTxStream.hasOsteam();}
  bool hasRxStream() const {return mRxStream != nullptr;}

  // Return the number of bytes pending in the transmission fifo.
  size_t getTxFifoSize() const {return mTxStream.fifoSize();}
  void clearTxFifo() const {mTxStream.clear();}

  const Capabilities& getOwnCapabilities() const {return mOwnCapabilities;}
  Capabilities& getOwnCapabilities() {return mOwnCapabilities;}

  const Capabilities& getPeerCapabilities() const {return mPeerCapabilities;}
  Capabilities& getPeerCapabilities() {return mPeerCapabilities;}

  HEADER_FORMAT getAllowedHeaderFormat(const HEADER_FORMAT desiredFormat) const;
  ZModemLogger& getLogger() const {return mLogger;}

  bool getIacEscape() const {return mTxStream.getIacEscape();}

  void setIacEscape(const bool bEnable) {
      mTxStream.setIacEscape(bEnable);
      if(not bEnable) {
        // Clean up for next time use.
        mTelnetRxFilter.reset();
      }
  }

  size_t updateTxFifo() const
    {
      return mTxStream.update(mMaxTxBytesToProcess);
    }

  size_t flushTxFifo() const
    {
      return mTxStream.flush();
    }

  bool isTxFifoBusy() const
    {
      return mTxStream.fifoSize() > 0;
    }

  bool isEscapeAllControlCharacters() const
    {
      return mOwnCapabilities.isESCCTL() || mPeerCapabilities.isESCCTL();
    }

  // All possible tx bytes will be processed if maxTxBytesToProcess is 0
  void setMaxTxBytesToProcessOnUpdate(const size_t maxTxBytesToProcess)
    {
      mMaxTxBytesToProcess = maxTxBytesToProcess;
    }

  size_t getMaxTxBytesToProcess() const
    {
      return mMaxTxBytesToProcess;
    }

  // All possible rx bytes will be processed if maxRxBytesToProcess is 0
  void setMaxRxBytesToProcessOnUpdate(const size_t maxRxBytesToProcess)
    {
      mMaxRxBytesToProcess = maxRxBytesToProcess;
    }

  size_t getMaxRxBytesToProcess() const
    {
      return mMaxRxBytesToProcess;
    }

protected:
  ZSession(const char* const loggerName);
  void initFilePosProvider(IFilePosProvider *filePosProvide);

private:
  mutable ZModemLogger mLogger;
  mutable DeferredOutputStream mTxStream;
  Stream* mRxStream;
  IFilePosProvider* mFilePosProvider;

  Capabilities mPeerCapabilities;
  Capabilities mOwnCapabilities;

  size_t mMaxTxBytesToProcess;
  size_t mMaxRxBytesToProcess;

  TelnetRxFilter mTelnetRxFilter;
};

} /* namespace ZModemNonBlocking */

#endif /* ZCOMMON_ZSESSION_H_ */

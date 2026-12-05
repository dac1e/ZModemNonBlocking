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

#include "ZSession.h"

#include <limits>

#include "zlog/ZModemLogger.h"
#include "zcommon/ZModemAssert.h"

#undef max
#undef min

namespace ZModemNonBlocking {

ZSession::ZSession::ZSession(const char* const loggerName) :
    mLogger(nullptr, loggerName), mTxStream(nullptr), mRxStream(nullptr), mFilePosProvider(nullptr),
    mOwnCapabilities(Capabilities::FLAGS_DEFAULT), mMaxTxBytesToProcess(0), mMaxRxBytesToProcess(0)
  {
  }

ZSession::ZSession(IFilePosProvider *filePosProvider, Stream *logStream, const char* const loggerName) :
    mLogger(logStream, loggerName), mTxStream(nullptr), mRxStream(nullptr), mFilePosProvider(filePosProvider),
    mOwnCapabilities(Capabilities::FLAGS_DEFAULT), mMaxTxBytesToProcess(0), mMaxRxBytesToProcess(0)
  {
    ZMODEM_ASSERT(mFilePosProvider);
    mFilePosProvider->setSession(this);
  }

ZSession::~ZSession()
  {
    if (mFilePosProvider) {
      mFilePosProvider->setSession(nullptr);
    }
  }

void ZSession::initFilePosProvider(IFilePosProvider *filePosProvider)
  {
    ZMODEM_ASSERT(not mFilePosProvider);
    mFilePosProvider = filePosProvider;
    mFilePosProvider->setSession(this);
  }

file_pos_t ZSession::getFilePos() const
  {
    return mFilePosProvider->getFilePos();
  }

DeferredOutputStream& ZSession::getTxStream() const
  {
    return mTxStream;
  }

bool ZSession::rxAvailable()
  {
    if(not getIacEscape()) {
      return mRxStream ?  mRxStream->available() : false;
    }

    if(not mTelnetRxFilter.available()) {
      if(mRxStream->available()) {
        return mTelnetRxFilter.processByte(mRxStream->read());
      }
      return false;
    }

    return true;
  }

int ZSession::rxRead()
  {
    if(not getIacEscape()) {
      return mRxStream ? mRxStream->read() : -1;
    }
    return mTelnetRxFilter.read();
  }

ZModemNonBlocking::HEADER_FORMAT ZSession::getAllowedHeaderFormat(const HEADER_FORMAT desiredFormat) const
  {
    if (desiredFormat == HEADER_FORMAT::HEX16) {
      return HEADER_FORMAT::HEX16;
    }

    const Capabilities &peerCapabilities = getPeerCapabilities();
    if (peerCapabilities.isCANFC32()) {
      return HEADER_FORMAT::BIN32;
    }

    return HEADER_FORMAT::BIN16;
  }

} /* namespace ZModemNonBlocking */

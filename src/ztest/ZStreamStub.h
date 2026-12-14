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

#ifndef ZTEST_ZSTREAMSTUB_H_
#define ZTEST_ZSTREAMSTUB_H_

#include "StreamStub.h"
#include "zutilities/AnsiiEscape.h"
#include "zcommon/ZModemConstants.h"
#include "zutilities/StaticArray.h"

namespace ZModemNonBlocking {

class FrameProperties;
class ZSession;

class ZStreamStub : public StreamStub {
  typedef StreamStub base_class_t;

  ZSession& mSession;
  const char* mLastAnsiiEscape;
  uint32_t mDataAvailableTime;
  uint32_t mDumpTimeStamp;
  uint32_t mBreakPointTime;
  const char* const mPrefixColor;

  StreamStub::ESCAPED_BYTE getDecoded(size_t &i) const;

  ESCAPED_BYTE printFrameType_(size_t &i, size_t &charCount, Print &output);
  size_t print_(Print &output, const char* const s, const size_t i, size_t charCount);
  size_t print_(Print &output, const char c, const size_t i, size_t charCount);
  size_t println_(Print &output, const char* const s, const size_t i, size_t charCount);
  size_t println_(Print &output, const char c, const size_t i, size_t charCount);
  size_t println_(Print &output, size_t charCount);
  size_t printHex_(Print &output, uint8_t byte, const size_t i, size_t charCount);
  size_t printHex_(Print &output, StreamStub::ESCAPED_BYTE decodedByte, const size_t i, size_t charCount);
  size_t printChar_(Print &output, StreamStub::ESCAPED_BYTE decodedByte, const size_t i, size_t charCount);
  size_t printAnsiiEscape_(Print &output, const char *ansiiEscape, size_t charCount);
  size_t ansiiEscape_(Print &output, const size_t i, size_t charCount);

  bool printHeadline_(Print &output, const char *prefix, const char *preprefix, size_t &charCount,
    bool bPrintHeadline);
  size_t printPrefixAndName_(Print &output, const char *prefix, const char *preprefix, size_t charCount);
  size_t printTimeStamp_(Print &output, size_t charCount);

  size_t dumpAbortSequence_(Print &output, size_t &i, size_t charCount);
  size_t dumpOverAndOut_(Print &output, const char *prefix, const char *preprefix,
    size_t &i, size_t charCount, size_t& frameTabCount);

  size_t dumpSubPacket__(bool &bIsFrameContinued, const size_t crcSize, Print &output, const char *prefix,
    const char *preprefix, size_t &i, bool asString, size_t charCount, size_t tabCount);
  size_t dumpSubPacket_(bool &bIsFrameContinued, const size_t crcSize, Print &output, size_t &i,
    bool asString, size_t charCount);
  size_t dumpHeader_(FrameProperties &frameProperties, Print &output, const char *prefix,
    const char *preprefix, size_t &i, size_t charCount, size_t &frameTabCount);
public:

  static constexpr uint32_t TIME_STAMP_DIGITS = 9;

  #define PREFIX_COLOR_RECEIVER ANSI_BLUE
  #define PREFIX_COLOR_SENDER   ANSI_RED

  ZStreamStub(ZSession &session, const char *name = nullptr, const char* const prefixColor = AnsiiEscape::ANSI_RESET);
  void dropConsumedFrames();

  void setBreakPointTime(const uint32_t breakpointTime) {mBreakPointTime = breakpointTime;}

  // Returns the run time of the function in milliseconds
  uint32_t dumpBuffer(Print &output, const char *prefix = nullptr,
    const char *preprefix = nullptr, bool bDropConsumedFrames = false);
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_ZSTREAMSTUB_H_ */

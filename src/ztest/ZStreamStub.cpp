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

#include "zarduino_dependencies/arduinoSerial.h"
#include "zarduino_dependencies/arduinoMillis.h"

#include "ztest/Test.h"
#include "ZStreamStub.h"
#include "zcrc/zcrc.h"
#include "zutilities/ZModemTestDelay.h"
#include "zdecoder/ByteDecoder.h"
#include "zutilities/hexBin.h"
#include "zutilities/hexBin.h"
#include "zutilities/printTimeStamp.h"
#include "zcommon/ZSession.h"

#ifndef ZSTREAM_STUB_DIRECT_DELAY
#define ZSTREAM_STUB_DIRECT_DELAY true
#endif

#ifndef ZSTREAMSTUB_DUMP_WITH_COLOR
#define ZSTREAMSTUB_DUMP_WITH_COLOR true
#endif

#if not defined ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif

namespace ZModemNonBlocking {

static const char overAndOutSequence[] = {'O', 'O'};

#if ZSTREAM_STUB_DIRECT_DELAY
inline size_t directDelay(size_t charCount) {
    ZModemTest::zdelay(charCount + 8, USEC_DELAY_PER_CHAR);
    return 0;
}
#else
inline size_t directDelay(size_t charCount) {
    return charCount;
}
#endif

static uint8_t get1stTailChar(const uint8_t tailChar)
  {
    switch (tailChar) {
      case (CR | 0x80):
      case CR:
      case (LF | 0x80):
      case LF:
        return tailChar;
    }
    return 0;
  }

static uint8_t get2ndTailChar(const uint8_t tailChar)
  {
    switch (tailChar) {
      case (LF | 0x80):
      case LF:
        return tailChar;
    }
    return 0;
  }

struct FrameProperties {
  HEADER_FORMAT mHeaderFormat;
  FRAME_TYPE mFrameType;
  bool mHasAbortSequence;

  FrameProperties() :
      mHeaderFormat(HEADER_FORMAT::UNKNOWN), mFrameType(INVALID_FRAME_TYPE), mHasAbortSequence(false)
    {
    }
  FrameProperties(const HEADER_FORMAT &headerFormat) :
      mHeaderFormat(headerFormat), mFrameType(INVALID_FRAME_TYPE), mHasAbortSequence(false)
    {
    }

  const FrameProperties& operator=(const HEADER_FORMAT& headerFormat) {
      mHasAbortSequence = false;
      mFrameType = INVALID_FRAME_TYPE;
      mHeaderFormat = headerFormat;
      return *this;
  }
};

static size_t frameHeaderSize(FrameProperties &frameProperties, const uint8_t *intro, const size_t len,
  const bool bEscapeAllControlCharacters)
  {
    frameProperties = headerIntroToFormat(intro, len);
    if(frameProperties.mHeaderFormat == HEADER_FORMAT::HEX16) {
      // hex header
      static constexpr size_t BODY_START = 4;
      static constexpr size_t BODY_LEN = 10;
      static constexpr size_t CRC_START = BODY_START + BODY_LEN;
      static constexpr size_t CRC_LEN = 4;
      static constexpr size_t TAIL_START = CRC_START + CRC_LEN;

      size_t i = TAIL_START;
      if(i < len) {
        if(get1stTailChar(intro[i]) != 0) {
          // First was CR or LF
          if((get1stTailChar(intro[i++]) == LF) || ((i < len) && get2ndTailChar(intro[i++]) == LF)) {
            // First was LF or First was CR and second was LF
            frameProperties.mFrameType = static_cast<FRAME_TYPE>(hexToBin(&intro[BODY_START], 2));
            if(not ftypeNeedsXON(frameProperties.mFrameType) || ((i < len) && intro[i++] == XON)) {
              return i;
            }
          }
        }
      }
    } else if(frameProperties.mHeaderFormat == HEADER_FORMAT::BIN16
        || frameProperties.mHeaderFormat == HEADER_FORMAT::BIN32) {
      // bin header
      static constexpr size_t BODY_START = 3;
      static constexpr size_t BODY_LEN = 5;
      static constexpr size_t CRC_START = BODY_START + BODY_LEN;

      {  // get frame type
        uint8_t decoded = intro[BODY_START];
        if(decoded == ZDLE) {
          ByteDecoder::EVENT event;
          ByteDecoder::decodeEscapedByte(event, intro[BODY_START + 1], decoded,
            bEscapeAllControlCharacters);
        }
        frameProperties.mFrameType = static_cast<FRAME_TYPE>(decoded);
      }

      size_t i = CRC_START;
      size_t crcLen = crcSize(frameProperties.mHeaderFormat);
      while(i < len) {
        if(intro[i++] == ZDLE) {
          ++crcLen;
          i += 1;
        }
        if(--crcLen == 0) {
          return i;
        }
      }
    }
    return 0;
  }

static size_t frameSubPacketSize(bool &bIsFrameContinued, const uint8_t *data, const size_t len,
  const HEADER_FORMAT headerFormat)
  {
    size_t i = 0;
    while(i < (len - 1)) {
      if(data[i] == ZDLE) {
        if(isCrcNext(data[i + 1])) {
          bIsFrameContinued = isFrameContinued(data[i + 1]);
          i += 2;
          break;
        }
      }
      i++;
    }

    size_t crcLen = crcSize(headerFormat);
    while(i < len) {
      if(data[i++] == ZDLE) {
        i += 1;
      }
      if(--crcLen == 0) {
        return i;
      }
    }
    return 0;
  }

static size_t overAndOutSize(const uint8_t *const data, const size_t len)
  {
    if (len >= ARRAY_SIZE(overAndOutSequence)
        && (std::memcmp(data, overAndOutSequence, ARRAY_SIZE(overAndOutSequence)) == 0)) {
      return ARRAY_SIZE(overAndOutSequence);
    }
    return 0;
  }

size_t findOverAndOutSize(const uint8_t* data, const size_t len, const size_t startPos)
  {
    size_t result = 0;
    size_t ooSize = overAndOutSize(&data[startPos], len - startPos);
    while(ooSize) {
      result += ooSize;
      ooSize = overAndOutSize(&data[startPos + result], len - result);
    }
    return result;
  }

static size_t findAbortSequence(const uint8_t *data, const size_t len)
  {
    size_t i = 0;
    while(i + ARRAY_SIZE(abortSequence) <= len) {
      if(std::memcmp(&data[i], abortSequence, ARRAY_SIZE(abortSequence)) == 0) {
        return i;
      }
      i++;
    }
    return len;
  }

ZStreamStub::ZStreamStub(ZSession &session, const char *name, const char *const prefixColor) :
    base_class_t(name), mSession(session), mLastAnsiiEscape(AnsiiEscape::ANSI_RESET),
    mDataAvailableTime(0), mDumpTimeStamp(0), mBreakPointTime(0), mPrefixColor(prefixColor)
  {
  }

size_t ZStreamStub::println_(Print &output, size_t charCount)
  {
    return directDelay(charCount + output.println());
  }

size_t ZStreamStub::print_(Print &output, const char *const s, const size_t i, size_t charCount)
  {
    charCount = ansiiEscape_(output, i, charCount);
    charCount += output.print(s);
    return directDelay(charCount);
  }

size_t ZStreamStub::println_(Print &output, const char *const s, const size_t i, size_t charCount)
  {
    charCount = ansiiEscape_(output, i, charCount);
    charCount += output.println(s);
    return directDelay(charCount);
  }

size_t ZStreamStub::print_(Print &output, const char c, const size_t i, size_t charCount)
  {
    charCount = ansiiEscape_(output, i, charCount);
    charCount += output.print(c);
    return directDelay(charCount);
  }

size_t ZStreamStub::println_(Print &output, const char c, const size_t i, size_t charCount)
  {
    charCount = ansiiEscape_(output, i, charCount);
    charCount += output.println(c);
    return directDelay(charCount);
  }

size_t ZStreamStub::printChar_(Print &output, StreamStub::ESCAPED_BYTE decodedByte, const size_t i,
  size_t charCount)
  {
    if(isprint(decodedByte.value)) {
      charCount = print_(output, static_cast<char>(decodedByte.value), i, charCount);
    } else {
      char hexBuffer[3];
      charCount = print_(output, "[", i, charCount);
      binToHex(reinterpret_cast<uint8_t*>(hexBuffer), &decodedByte.value, 1);
      hexBuffer[2] = '\0';
      charCount = print_(output, hexBuffer, i, charCount);
      charCount = print_(output, "]", i, charCount);
    }
    return directDelay(charCount);
  }

size_t ZStreamStub::printHex_(Print &output, StreamStub::ESCAPED_BYTE decodedByte, const size_t i,
  size_t charCount)
  {
    if(decodedByte.isEscaped) {
      charCount = print_(output, "{", i, charCount);
    }

    char hexBuffer[3];
    binToHex(reinterpret_cast<uint8_t*>(hexBuffer), &decodedByte.value, 1);
    hexBuffer[2] = '\0';

    charCount = print_(output, hexBuffer, i, charCount);

    if(decodedByte.isEscaped) {
      charCount = print_(output, "}", i, charCount);
    }
    return directDelay(charCount);
  }

size_t ZStreamStub::printHex_(Print &output, uint8_t byte, const size_t i, size_t charCount)
  {
    char hexBuffer[3];
    binToHex(reinterpret_cast<uint8_t*>(hexBuffer), &byte, 1);
    hexBuffer[2] = '\0';
    charCount = print_(output, hexBuffer, i, charCount);
    return directDelay(charCount);
  }

#if ZSTREAMSTUB_DUMP_WITH_COLOR
size_t ZStreamStub::printAnsiiEscape_(Print &output, const char *ansiiEscape, size_t charCount)
  {
    mLastAnsiiEscape = ansiiEscape;
    charCount += output.print(ansiiEscape);
    return directDelay(charCount);
  }
#else
inline size_t ZStreamStub::printAnsiiEscape_(Print &output, const char *ansiiEscape, size_t charCount) {
    return 0;
}
#endif

size_t ZStreamStub::ansiiEscape_(Print &output, const size_t i, size_t charCount)
  {
    if(i >= mConsumed && (mLastAnsiiEscape != AnsiiEscape::ANSI_GREEN)) {
      charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_GREEN, charCount);
    } else if(i < mConsumed && (mLastAnsiiEscape != AnsiiEscape::ANSI_LIGHT_GREY)) {
      charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_LIGHT_GREY, charCount);
    }
    return directDelay(charCount);
  }

size_t ZStreamStub::printPrefixAndName_(Print &output, const char *prefix, const char *preprefix,
  size_t charCount)
  {
    charCount = printTimeStamp_(output, charCount);
    charCount = printAnsiiEscape_(output, mPrefixColor, charCount);
    if(preprefix) {
      charCount += output.print(preprefix);
      charCount = directDelay(charCount);
    }
    if(mName) {
      if(preprefix) {
        charCount += output.print(' ');
      }
      charCount += output.print(mName);
      charCount = directDelay(charCount);
    }
    if(prefix) {
      charCount += output.print(prefix);
      charCount = directDelay(charCount);
    }
    return charCount;
  }

size_t ZStreamStub::dumpAbortSequence_(Print &output, size_t &i, size_t charCount)
  {
    charCount += output.println();
    charCount = printTimeStamp_(output, charCount);
    charCount = ansiiEscape_(output, i, charCount);
    charCount = println_(output, "ABORT SEQUENCE", i, charCount);
    i += ARRAY_SIZE(abortSequence);
    return directDelay(charCount);
  }

size_t ZStreamStub::dumpOverAndOut_(Print &output, const char *prefix, const char *preprefix,
  size_t &i, size_t charCount, size_t& frameTabCount)
  {
    charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
    charCount += output.print("\tSequence:");
    frameTabCount++;
    charCount = directDelay(charCount);

    charCount = ansiiEscape_(output, i, charCount);
    charCount = println_(output, " OVER AND OUT", i, charCount);
    i += ARRAY_SIZE(overAndOutSequence);
    return directDelay(charCount);
  }

size_t ZStreamStub::dumpSubPacket_(bool &bIsFrameContinued, const size_t crcSize, Print &output, size_t &i,
  bool asString, size_t charCount)
  {
    if (i < size()) {
      const size_t remain = size() - i;
      const size_t abortSeqOffs = findAbortSequence(&data()[i], remain);
      const size_t end = abortSeqOffs < remain ? i + abortSeqOffs : size();

      // Subpacket is always binary formatted
      charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
      charCount += output.print("Subpacket: ");
      for(; i < end; i++) {
        const StreamStub::ESCAPED_BYTE decodedByte = getDecoded(i);
        if(decodedByte.isDecoded) {
          if(decodedByte.isEscaped && isCrcNext(at(i))) {
            charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
            charCount += output.print(", ");
            charCount += output.print(dleSeqToSemantics(at(i)));
            bIsFrameContinued = isFrameContinued(at(i));
            i++;
            break;
          }
          if(asString) {
            charCount = printChar_(output, decodedByte, i, charCount);
          } else {
            charCount = printHex_(output, decodedByte, i, charCount);
          }
          if((!asString) && ((i + 1) < end)) {
            charCount += output.print(' ');
          }
        }
      }
      charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
      charCount += output.print(", crc: ");

      size_t n = crcSize;
      for(; i < end && n; i++, n--) {
        const StreamStub::ESCAPED_BYTE decodedByte = getDecoded(i);
        if(decodedByte.isDecoded) {
          charCount = printHex_(output, decodedByte, i, charCount);
          if ((i + 1) < end) {
            charCount += output.print(' ');
          }
        }
      }

      const bool bHasAbortSequence = abortSeqOffs < remain;
      if(bHasAbortSequence && i >= end) {
        charCount = dumpAbortSequence_(output, i, charCount);
        bIsFrameContinued = false;
      }

    }
    return directDelay(charCount);
  }

size_t ZStreamStub::dumpSubPacket__(bool &bIsFrameContinued, const size_t crcSize, Print &output,
  const char *prefix, const char *preprefix, size_t &i, bool asString, size_t charCount, size_t tabCount)
  {
    charCount = printAnsiiEscape_(output, mPrefixColor, charCount);
    while(tabCount--) {
      charCount += output.print('\t');
    }

    if(preprefix) {
      charCount += output.print(preprefix);
      charCount = directDelay(charCount);
    }

    if(prefix) {
      charCount += output.print(prefix);
      charCount = directDelay(charCount);
    }

    // Note: zdelay delays only in case NO_ZMODEM_TEST macro is set to false
    ZModemTest::zdelay(charCount, USEC_DELAY_PER_CHAR);

    charCount = dumpSubPacket_(bIsFrameContinued, crcSize, output, i, asString, charCount);
    charCount = println_(output, charCount);
    return directDelay(charCount);
  }

size_t ZStreamStub::dumpHeader_(FrameProperties &frameProperties, Print &output, const char *prefix,
  const char *preprefix, size_t &i, size_t charCount, size_t &frameTabCount)
  {
    const size_t remain = size() - i;
    const size_t abortSeqOffs = findAbortSequence(&data()[i], remain);
    const size_t end = abortSeqOffs < remain ? i + abortSeqOffs : size();

    frameTabCount = 0;
    charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
    charCount += output.print("\tIntro ");
    const char* const szFormat = headerFormatToText(frameProperties.mHeaderFormat);
    charCount += output.print(szFormat);
    charCount += output.print(": ");
    frameTabCount++;
    charCount = directDelay(charCount);

    if (frameProperties.mHeaderFormat == HEADER_FORMAT::HEX16) {
      // Hex format
      const size_t CRC_LEN = 4;
      const size_t BODY_LEN = 10;
      const size_t BODY_START = i + 4;
      const size_t CRC_START = BODY_START + BODY_LEN;
      const size_t TAIL_START = CRC_START + CRC_LEN;

      // ---- print contents ----

      // print intro as hex
      for(; i < end && i < BODY_START; i++) {
        charCount = printHex_(output, at(i), i, charCount);
        if((i + 1) < end) {
          charCount += output.print(' ');
        }
      }

      // body is in hex format
      if(i < end && i < CRC_START) {
        charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
        charCount += output.print(", body: ");
        charCount = directDelay(charCount);
        const char high = static_cast<char>(at(i++));
        if(i < end && i < CRC_START) {
          const char low = static_cast<char>(at(i++));
          frameProperties.mFrameType = static_cast<FRAME_TYPE>(hexToBin(high, low));
          if(isValidFrameType(frameProperties.mFrameType)) {
            charCount = print_(output, ftypeToString(frameProperties.mFrameType), i, charCount);
          } else {
            charCount = printHex_(output, frameProperties.mFrameType, i, charCount);
          }
          charCount += output.print(' ');
        }
      }

      for(; i < end && i < CRC_START; i++) {
        charCount = print_(output, static_cast<char>(at(i)), i, charCount);
        i++;
        if(i < end) {
          charCount = print_(output, static_cast<char>(at(i)), i, charCount);
          if((i + 1) < end) {
            charCount += output.print(' ');
          }
        }
      }

      if(i < end) {
        // crc is already in hex format
        charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
        charCount += output.print(", crc: ");
        charCount = directDelay(charCount);

        for(; i < end && i < TAIL_START; i++) {
          charCount = print_(output, static_cast<char>(at(i)), i, charCount);
          i++;
          if(i < end) {
            charCount = print_(output, static_cast<char>(at(i)), i, charCount);
            if((i + 1) < end) {
              charCount += output.print(' ');
            }
          }
        }
      }

      // print tail as hex
      if(i < end) {
        charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
        charCount += output.print(", tail: ");
        charCount = directDelay(charCount);

        if(i < end && at(i) == CR) {
          charCount = printHex_(output, at(i), i, charCount);
          i++;
        }

        if(i < end && at(i) == LF) {
          charCount = printHex_(output, at(i), i, charCount);
          i++;
          if(i < end && at(i) == XON) {
            charCount = printHex_(output, at(i), i, charCount);
            i++;
          }
        }
      }
    } else {
      // Binary format
      const size_t CRC_LEN = crcSize(frameProperties.mHeaderFormat);
      const size_t BODY_LEN = 5;
      const size_t BODY_START = i + 3;
      const size_t CRC_START = BODY_START + BODY_LEN;
      const size_t SUBPACKET_START = CRC_START + CRC_LEN;

      // ---- print contents ----

      for(; i < end && i < BODY_START; i++) {
        charCount = printHex_(output, at(i), i, charCount);
        if((i + 1) < end) {
          charCount += output.print(' ');
        }
      }

      size_t escapeCounter = 0;

      if(i < end) {
        charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
        charCount += output.print(", body: ");
        charCount = directDelay(charCount);

        if((i - escapeCounter) < CRC_START) {
          const ESCAPED_BYTE ftype = printFrameType_(i, charCount, output);
          frameProperties.mFrameType = static_cast<FRAME_TYPE>(ftype.value);
          escapeCounter += ftype.isEscaped;
        }

        for(; i < end && (i - escapeCounter) < CRC_START; i++) {
          const ESCAPED_BYTE decoded = getDecoded(i);
          if(decoded.isDecoded) {
            escapeCounter += decoded.isEscaped;
            charCount = printHex_(output, decoded, i, charCount);
            if((i + 1) < end) {
              charCount += output.print(' ');
            }
          }
        }
      }

      if(i < end) {
        charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
        charCount += output.print(", crc: ");
        charCount = directDelay(charCount);
        for(; i < end && (i - escapeCounter) < SUBPACKET_START; i++) {
          const ESCAPED_BYTE decoded = getDecoded(i);
          if(decoded.isDecoded) {
            escapeCounter += decoded.isEscaped;
            charCount = printHex_(output, decoded, i, charCount);
            if((i + 1) < end) {
              charCount += output.print(' ');
            }
          }
        }
      }
    }

    const bool hasAbortSequence = abortSeqOffs < remain;
    if(hasAbortSequence  && i >= end) {
      frameProperties.mHasAbortSequence = true;
      charCount = dumpAbortSequence_(output, i, charCount);
    }

    charCount = println_(output, charCount);
    return directDelay(charCount);
  }

ZStreamStub::ESCAPED_BYTE ZStreamStub::printFrameType_(size_t &i, size_t &charCount, Print &output)
  {
    const ESCAPED_BYTE ftype = getDecoded(i);
    if(ftype.isDecoded) {
      i++;
      if(ftype.value < FRAME_TYPE_COUNT) {
        if(ftype.isEscaped) {
          output.print('[');
        }
        charCount += output.print(ftypeToString(static_cast<FRAME_TYPE>(ftype.value)));
        if(ftype.isEscaped) {
          output.print(']');
          charCount = directDelay(charCount);
        }
      } else {
        charCount = printHex_(output, ftype, i, charCount);
      }

      charCount += output.print(' ');
    }
    return ftype;
  }

bool ZStreamStub::printHeadline_(Print &output, const char *prefix, const char *preprefix, size_t &charCount,
  bool bPrintHeadline)
  {
    if(bPrintHeadline) {
      charCount = printPrefixAndName_(output, prefix, preprefix, charCount);
      charCount = println_(output, charCount);
      bPrintHeadline = false;
    }
    return bPrintHeadline;
  }

inline size_t ZStreamStub::printTimeStamp_(Print &output, size_t charCount)
  {
    charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
    charCount += printTimeStamp(output, mDumpTimeStamp, TIME_STAMP_DIGITS);
    return directDelay(charCount);
  }

inline void ZStreamStub::dropConsumedFrames()
  {
    FrameProperties nextFrame;
    size_t totalFrameSize = frameHeaderSize(nextFrame, data(), mConsumed,
      mSession.isEscapeAllControlCharacters());

    while(totalFrameSize) {
      const bool bHasSubPackets = ftypeHasSubPacket(nextFrame.mFrameType);
      bool bIsFrameContinued = true;
      if(bHasSubPackets) {
        // Header is consumed, Find last sub packet of this frame
        while((mConsumed > totalFrameSize)) {
          // Note that this will also cover embedded ZACK, ZNAK frames.
          const size_t subPacketSize = frameSubPacketSize(bIsFrameContinued, &data()[totalFrameSize],
            mConsumed - totalFrameSize, nextFrame.mHeaderFormat);

          if(not subPacketSize) {
            // Last sub packet is not consumed
            return;
          }

          totalFrameSize += subPacketSize;
          if(not bIsFrameContinued) {
            break;
          }
        }
      }

      // Cover all following OO sequences.
      totalFrameSize += findOverAndOutSize(data(), size(), totalFrameSize);
      if(totalFrameSize > mConsumed) {
        return; // do not drop frame, if OO sequences weren't consumed.
      }

      const size_t previousFrameSize = totalFrameSize;

      totalFrameSize = frameHeaderSize(nextFrame, &data()[previousFrameSize], mConsumed,
        mSession.isEscapeAllControlCharacters());

      // We can only drop the previous frame, when it is closed. That means it either
      // didn't have subpackets, or the last subpacket finishes the frame.
      if(not bHasSubPackets || not bIsFrameContinued) {
        if(totalFrameSize) { // last frame always stays.
          // There is a new frame, so we can drop the previous.
          dropFront(previousFrameSize);
        }
      } else {
        // We cannot drop this frame, so go to next.
        totalFrameSize += previousFrameSize;
      }
    }
  }

uint32_t ZStreamStub::dumpBuffer(Print &output, const char *prefix, const char *preprefix,
  bool bDropConsumedFrames)
  {
    mDumpTimeStamp = millis();

    // mBreakpointTime can be set in the debugger variable view.
    if(mBreakPointTime && mDumpTimeStamp >= mBreakPointTime) {
      __asm__("BKPT");
    }

    if(bDropConsumedFrames) {
      dropConsumedFrames();
    }

    size_t charCount = 0;

    if(size()) {
      bool bPrintHeadline = true;
      size_t i = 0;

      FrameProperties nextFrame(headerIntroToFormat(data(), size()));
      size_t frameTabCount = 0;

      StaticArray<FrameProperties, 1> mostRecentFrameWithSubpacket;

      while(i < size()) {
        if(overAndOutSize(&data()[i], size() - i) > 0) {
          // over and out sequence
          bPrintHeadline = printHeadline_(output, prefix, preprefix, charCount, bPrintHeadline);
          charCount = dumpOverAndOut_(output, prefix, preprefix, i, charCount, frameTabCount);
          mostRecentFrameWithSubpacket.clear();
        } else {
          if(nextFrame.mHeaderFormat != HEADER_FORMAT::UNKNOWN) {
            mDataAvailableTime = millis();
            // new frame detected, header type known, but may still be incomplete
            bPrintHeadline = printHeadline_(output, prefix, preprefix, charCount, bPrintHeadline);
            // dumpHeader will set mIsFrameContinued depending on frame type if frame type available
            charCount = dumpHeader_(nextFrame, output, prefix, preprefix, i, charCount, frameTabCount);
            if(not nextFrame.mHasAbortSequence && ftypeHasSubPacket(nextFrame.mFrameType)) {
              if(mostRecentFrameWithSubpacket.size()) {
                mostRecentFrameWithSubpacket.setLast(nextFrame);
              } else {
                mostRecentFrameWithSubpacket.push(nextFrame);
              }
            }
          } else {
            // no new frame detected.
            if(not isHeaderIntroCompliant(&mBuffer.data()[i], size() - i)) {
              // subpacket
              bPrintHeadline = printHeadline_(output, prefix, preprefix, charCount, bPrintHeadline);
              mDataAvailableTime = millis();
              ZMODEM_ASSERT(mostRecentFrameWithSubpacket.getLast().mHeaderFormat != HEADER_FORMAT::UNKNOWN);
              ZMODEM_ASSERT(ftypeHasSubPacket(mostRecentFrameWithSubpacket.getLast().mFrameType));

              bool bIsFrameContinued = true;
              charCount = dumpSubPacket__(bIsFrameContinued,
                crcSize(mostRecentFrameWithSubpacket.getLast().mHeaderFormat), output, "", "", i, true,
                charCount, frameTabCount + 1);

              if(not bIsFrameContinued) {
                mostRecentFrameWithSubpacket.pop();
              }
            } else {
              // insufficient data to determine whether it is a subpacket or a new frame.
              i = size();
            }
          }
        }
        nextFrame = headerIntroToFormat(&mBuffer.data()[i], size() - i);
        // Note: zdelay delays only in case NO_ZMODEM_TEST macro is set to false
        ZModemTest::zdelay(charCount, USEC_DELAY_PER_CHAR);
      }
    } else {
      charCount = printPrefixAndName_(output, prefix, preprefix, 0);
      charCount = println_(output, charCount);
    }

    charCount = printAnsiiEscape_(output, AnsiiEscape::ANSI_RESET, charCount);
    ZModemTest::zdelay(charCount, USEC_DELAY_PER_CHAR);


    return millis() - mDumpTimeStamp;
  }

ZModemNonBlocking::StreamStub::ESCAPED_BYTE ZStreamStub::getDecoded(size_t &i) const
  {
    if(mBuffer[i] != ZDLE) {
      return ESCAPED_BYTE {true, false, mBuffer[i] };
    }

    if((i + 1) < mBuffer.size()) {
      ByteDecoder::EVENT event;
      uint8_t decoded;
      ByteDecoder::decodeEscapedByte(event, mBuffer[++i], decoded, mSession.isEscapeAllControlCharacters());
      return ESCAPED_BYTE {
          true, true, decoded };
    }

    return ESCAPED_BYTE {
        false, true, 0 };
  }

} /* namespace ZModemNonBlocking */

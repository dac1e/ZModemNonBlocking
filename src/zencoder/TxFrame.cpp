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

#include "zencoder/TxFrame.h"
#include "zdecoder/RxFrame.h"

#include "zcommon/ZFileTransferOptions.h"
#include "zcommon/ZSession.h"
#include "zcrc/crc16.h"
#include "zcrc/crc32.h"
#include "zencoder/ByteEncoder.h"
#include "zencoder/TxHeader.h"
#include "zcommon/Capabilities.h"
#include "zcommon/Header.h"
#include "zcommon/ZModemAssert.h"
#include "zcommon/ZModemConstants.h"
#include "zlog/ZModemLogger.h"
#include "zlog/ZModemLogSources.h"
#include "ZFileSubPacketEncoder.h"

#if not defined ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif

namespace ZModemNonBlocking {

const TxFrame::CRC_OPTION frameContinuesOptions[2] = {TxFrame::FRAME_CONTINUES, TxFrame::FRAME_CONTINUES_ZACK_EXPECTED};
const TxFrame::CRC_OPTION frameEndsOptions[2]      = {TxFrame::FRAME_ENDS, TxFrame::FRAME_ENDS_ZACK_EXPECTED};

const uint8_t* crcDleSeq(TxFrame::CRC_OPTION crcOption)
  {
    switch(crcOption) {
      case TxFrame::FRAME_ENDS:
        return ZDLE_ZCRCE;
      case TxFrame::FRAME_CONTINUES:
        return ZDLE_ZCRCG;
      case TxFrame::FRAME_CONTINUES_ZACK_EXPECTED:
        return ZDLE_ZCRCQ;
      case TxFrame::FRAME_ENDS_ZACK_EXPECTED:
        return ZDLE_ZCRCW;
    }
    return nullptr;
  }

class DefaultSendFunctionProvider : public TxFrame::ISendFunctionProvider {
public:
  void execute(DeferredOutputStream &outputStream, bool escapeAllControlCharacters,
    const HEADER_FORMAT allowedHeaderFormat, const uint8_t *bytes, size_t len, bool withXON,
    const uint8_t *crcDleSequence) override
    {
      if(allowedHeaderFormat == HEADER_FORMAT::HEX16) {
        uint16_t crc16 = 0;
        ByteEncoder encoder;
        for(size_t i = 0; i < len; i++) {
          encoder.encode(bytes[i], escapeAllControlCharacters, true);
          crc16 = ucrc16(bytes[i], crc16);
          outputStream.write(encoder.begin(), encoder.length());
        }

        if(crcDleSequence) {
          // It is a subpacket
          crc16 = ucrc16(crcDleSequence[1], crc16);
          outputStream.write(crcDleSequence, 2);
        }

        // Send CRC
        encoder.encode(TxFrame::getCrc16Byte(crc16, true), escapeAllControlCharacters, true);
        outputStream.write(encoder.begin(), encoder.length());
        encoder.encode(TxFrame::getCrc16Byte(crc16, false), escapeAllControlCharacters, true);
        outputStream.write(encoder.begin(), encoder.length());

        // Send tail
        if(withXON) {
          static const uint8_t t[] = {
              '\r', '\n', XON };
          outputStream.write(t, ARRAY_SIZE(t));
        } else {
          static const uint8_t t[] = {
              '\r', '\n' };
          outputStream.write(t, ARRAY_SIZE(t));
        }
      } else {
        if(allowedHeaderFormat == HEADER_FORMAT::BIN16) {
          uint16_t crc16 = 0;
          ByteEncoder encoder;
          for(size_t i = 0; i < len; i++) {
            encoder.encode(bytes[i], escapeAllControlCharacters, false);
            crc16 = ucrc16(bytes[i], crc16);
            outputStream.write(encoder.begin(), encoder.length());
          }

          if(crcDleSequence) {
            // It is a subpacket
            crc16 = ucrc16(crcDleSequence[1], crc16);
            outputStream.write(crcDleSequence, 2);
          }

          // Send CRC
          encoder.encode(TxFrame::getCrc16Byte(crc16, true), escapeAllControlCharacters, false);
          outputStream.write(encoder.begin(), encoder.length());
          encoder.encode(TxFrame::getCrc16Byte(crc16, false), escapeAllControlCharacters, false);
          outputStream.write(encoder.begin(), encoder.length());
        } else {
          uint32_t crc32 = 0xffffffffL;
          ByteEncoder encoder;
          for(size_t i = 0; i < len; i++) {
            encoder.encode(bytes[i], escapeAllControlCharacters, false);
            crc32 = ucrc32(bytes[i], crc32);
            outputStream.write(encoder.begin(), encoder.length());
          }

          if(crcDleSequence) {
            crc32 = ucrc32(crcDleSequence[1], crc32);
            outputStream.write(crcDleSequence, 2);
          }

          // Send CRC
          encoder.encode(TxFrame::getCrc32Byte(crc32, true, true), escapeAllControlCharacters, false);
          outputStream.write(encoder.begin(), encoder.length());
          encoder.encode(TxFrame::getCrc32Byte(crc32, true, false), escapeAllControlCharacters, false);
          outputStream.write(encoder.begin(), encoder.length());
          encoder.encode(TxFrame::getCrc32Byte(crc32, false, true), escapeAllControlCharacters, false);
          outputStream.write(encoder.begin(), encoder.length());
          encoder.encode(TxFrame::getCrc32Byte(crc32, false, false), escapeAllControlCharacters, false);
          outputStream.write(encoder.begin(), encoder.length());
        }
      }
    }

public:
  static DefaultSendFunctionProvider instance;
};

DefaultSendFunctionProvider DefaultSendFunctionProvider::instance;

HEADER_FORMAT TxFrame::sendHeader__(const HEADER_FORMAT desiredHeaderFormat, const TxHeader &txHeader) const
  {

    const HEADER_FORMAT allowedHeaderFormat = mSession->getAllowedHeaderFormat(desiredHeaderFormat);
    size_t len;
    const uint8_t *intro = headerFormatToIntro(len, allowedHeaderFormat);
    mSession->getTxStream().write(intro, len);

    const bool escapeAllControlCharacters = mSession->isEscapeAllControlCharacters();

    mSendFunctionProvider->execute(mSession->getTxStream(), escapeAllControlCharacters, allowedHeaderFormat, txHeader.getBody(len), len,
      ftypeNeedsXON(txHeader.getFtype()), nullptr);
    return allowedHeaderFormat;
  }

inline void TxFrame::sendSubPacket_(const HEADER_FORMAT allowedHeaderFormat, const uint8_t *const bytes,
  const size_t len, const uint8_t *crcDleSequence) const
  {
    const HEADER_FORMAT subpackFormat = subPacketCrcFormat(allowedHeaderFormat);
    const bool escapeAllControlCharacters = mSession->isEscapeAllControlCharacters();

    mSendFunctionProvider->execute(mSession->getTxStream(), escapeAllControlCharacters, subpackFormat, bytes, len, false, crcDleSequence);
    mSession->updateTxFifo();
  }

TxFrame::TxFrame() :
    mSendFunctionProvider(&DefaultSendFunctionProvider::instance), mSession(nullptr)
  {
  }

void TxFrame::setSession(ZSession *session)
  {
    mSession = session;
  }

void TxFrame::send_OverAndOut(const bool bFlushTxFifo) const
  {
    mSession->getTxStream().write(reinterpret_cast<const uint8_t*>("OO"), 2);
    if(bFlushTxFifo) {mSession->flushTxFifo();}
  }

void TxFrame::send_SESSION_ABORT() const
  {
    mSession->clearTxFifo();
    mSession->getTxStream().write(abortSequence, ARRAY_SIZE(abortSequence));
    mSession->updateTxFifo();
  }

HEADER_FORMAT TxFrame::send_ZACK(const uint32_t zpx) const
  {
    TxHeader txHeader(ZACK);
    txHeader.setFilePos(zpx);
    return sendHeader_(HEADER_FORMAT::HEX16, txHeader);
  }

void TxFrame::abort()
  {
    mSession->clearTxFifo();
  }

void TxFrame::send_ATTN() const
  {
    size_t size;
    const uint8_t *const attn = mSession->getPeerCapabilities().getAttn(size);
    if(size > 1) {
      mSession->clearTxFifo();
      mSession->getTxStream().write(attn, size - 1); // -1: Do not send the terminating '\0'
      mSession->updateTxFifo();
    }
  }

HEADER_FORMAT TxFrame::respond_ZCHALLANGE(const Header &zchallangeHeader) const
  {
    ZMODEM_ASSERT(zchallangeHeader.getFrameType() == ZCHALLENGE);
    TxHeader txHeader(ZACK);
    // Mirror the receive random number.
    txHeader.setZP0(zchallangeHeader[ZP0]);
    txHeader.setZP1(zchallangeHeader[ZP1]);
    txHeader.setZP2(zchallangeHeader[ZP2]);
    txHeader.setZP3(zchallangeHeader[ZP3]);
    return sendHeader_(HEADER_FORMAT::HEX16, txHeader);
  }

HEADER_FORMAT TxFrame::respond_ZFREECNT(const file_pos_t fileSystemCurrentFreeBytes) const
  {
    TxHeader txHeader(ZACK);
    txHeader.setFilePos(fileSystemCurrentFreeBytes);
    return sendHeader_(HEADER_FORMAT::HEX16, txHeader);
  }

HEADER_FORMAT TxFrame::send_ZNAK() const
  {
    TxHeader txHeader(ZNAK);
    txHeader.setFilePos(mSession->getFilePos());
    return sendHeader_(HEADER_FORMAT::HEX16, txHeader);
  }

HEADER_FORMAT TxFrame::send_ZDATA(const uint8_t *const data, const size_t dataLen, const file_pos_t filePos,
  const bool bNewFrame, const CRC_OPTION crcOption) const
  {
    HEADER_FORMAT usedHeaderFormat = HEADER_FORMAT::UNKNOWN;
    if (bNewFrame) {
      TxHeader txHeader(ZDATA);
      txHeader.setFilePos(filePos);
      usedHeaderFormat = sendHeader__(HEADER_FORMAT::BIN32, txHeader);
      sendSubPacket_(usedHeaderFormat, data, dataLen, crcDleSeq(crcOption));
    } else {
      sendSubPacket_(mSession->getAllowedHeaderFormat(HEADER_FORMAT::BIN32), data, dataLen,
        crcDleSeq(crcOption));
    }
    return usedHeaderFormat;
  }

HEADER_FORMAT TxFrame::send_ZRINIT(const HEADER_FORMAT desiredHeaderFormat) const
  {
    const Capabilities &ownCapabilities = mSession->getOwnCapabilities();

    TxHeader txHeader(ZRINIT);
    txHeader.setZF0(ownCapabilities.getZF0());
    txHeader.setZF1(ownCapabilities.getZF1());
    txHeader.setZP0(ownCapabilities.getZP0());
    txHeader.setZP1(ownCapabilities.getZP1());
    char zf[15];
    char zp[15];
    return sendHeader_(desiredHeaderFormat, txHeader);
  }

HEADER_FORMAT TxFrame::send_ZRQINIT(const HEADER_FORMAT desiredHeaderFormat) const
  {
    TxHeader txHeader(ZRQINIT);
    return sendHeader_(desiredHeaderFormat, txHeader);
  }

HEADER_FORMAT TxFrame::send_ZSINIT(const HEADER_FORMAT desiredHeaderFormat) const
  {
    static constexpr bool DEFERRED = true;

    const Capabilities &ownCapabilities = mSession->getOwnCapabilities();
    TxHeader txHeader(ZSINIT);
    txHeader.setZF0(ownCapabilities.getZF0());
    txHeader.setZF1(ownCapabilities.getZF1());

    size_t size = 0;
    const uint8_t *attn = ownCapabilities.getAttn(size);
    const HEADER_FORMAT usedHeaderFormat = sendHeader__(desiredHeaderFormat, txHeader);
    sendSubPacket_(usedHeaderFormat, attn, size, ZDLE_ZCRCW);
    return usedHeaderFormat;
  }

HEADER_FORMAT TxFrame::send_ZFILE(const HEADER_FORMAT desiredHeaderFormat,
  const ZFileTransferOptions &options, const char *const filePath, uint64_t fileSize,
  uint64_t utcModification, uint32_t unixMode, uint32_t filesCount, uint64_t bytesCount) const
  {
    const ZFileSubPacketEncoder subPacket(filePath, fileSize, utcModification, unixMode, filesCount,
      bytesCount);
    TxHeader txHeader(ZFILE);
    txHeader.setZF0(options.mZF0_ConversionOptions.get());
    txHeader.setZF1(options.mZF1_ManagementOptions.get());
    txHeader.setZF2(options.mZF2_TransportOptions.get());

    const HEADER_FORMAT usedHeaderFormat = sendHeader__(desiredHeaderFormat, txHeader);
    sendSubPacket_(usedHeaderFormat, subPacket.get(), subPacket.size(), ZDLE_ZCRCW);
    return usedHeaderFormat;
  }

HEADER_FORMAT TxFrame::send_ZEOF(const HEADER_FORMAT desiredHeaderFormat, file_pos_t fileLength) const
  {
    TxHeader txHeader(ZEOF);
    txHeader.setFilePos(fileLength);
    return sendHeader_(desiredHeaderFormat, txHeader);
  }

HEADER_FORMAT TxFrame::send_ZFIN(const HEADER_FORMAT desiredHeaderFormat) const
  {
    TxHeader txHeader(ZFIN);
    return sendHeader_(desiredHeaderFormat, txHeader);
  }

HEADER_FORMAT TxFrame::send_ZSKIP(const HEADER_FORMAT desiredHeaderFormat) const
  {
    TxHeader txHeader(ZSKIP);
    return sendHeader_(desiredHeaderFormat, txHeader);
  }

HEADER_FORMAT TxFrame::send_ZFERR(const HEADER_FORMAT desiredHeaderFormat) const
  {
    TxHeader txHeader(ZFERR);
    return sendHeader_(desiredHeaderFormat, txHeader);
  }

HEADER_FORMAT TxFrame::send_ZRPOS(const HEADER_FORMAT desiredHeaderFormat, file_pos_t filePos) const
  {
    TxHeader txHeader(ZRPOS);
    txHeader.setFilePos(filePos);
    return sendHeader_(desiredHeaderFormat, txHeader);
  }

void TxFrame::setSendFunctionProvider(ISendFunctionProvider *sendFunctionProvider)
  {
    if(not sendFunctionProvider) {
      // Restore orignal send function provider.
      mSendFunctionProvider = &DefaultSendFunctionProvider::instance;
    } else {
      mSendFunctionProvider = sendFunctionProvider;
    }
  }

} /* namespace ZModemNonBlocking */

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

#ifndef ZENCODER_TXFRAME_H_
#define ZENCODER_TXFRAME_H_

#include <Stream.h>
#include "zcommon/ZSession.h"
#include "zcommon/HeaderFormat.h"
#include "zcommon/ZModemConstants.h"

namespace ZModemNonBlocking {

class TxHeader;
class Capabilities;
class Header;
class ZFileTransferOptions;

class TxFrame {
  inline HEADER_FORMAT sendHeader_(const HEADER_FORMAT desiredHeaderFormat, const TxHeader &txHeader) const
    {
      const HEADER_FORMAT result = sendHeader__(desiredHeaderFormat, txHeader);
      mSession->updateTxFifo();
      return result;
    }

  HEADER_FORMAT sendHeader__(const HEADER_FORMAT desiredHeaderFormat, const TxHeader &txHeader) const;

  void sendSubPacket_(const HEADER_FORMAT allowedHeaderFormat, const uint8_t *const bytes,
      const size_t len, const uint8_t* crcDleSequence) const;

public:
  TxFrame();

  void setSession(ZSession *session);
  void abort();

  HEADER_FORMAT respond_ZCHALLANGE(const Header& zchallangeHeader) const;
  HEADER_FORMAT respond_ZFREECNT(const file_pos_t fileSystemCurrentFreeBytes) const;

  enum CRC_OPTION {
    FRAME_ENDS,                     /* CRC next, frame ends, header packet follows */
    FRAME_ENDS_ZACK_EXPECTED,       /* CRC next, ZACK expected, end of frame */
    FRAME_CONTINUES,                /* CRC next, frame continues nonstop */
    FRAME_CONTINUES_ZACK_EXPECTED,  /* CRC next, frame continuous, ZACK expected */
  };

  static inline bool isZackExpected(const CRC_OPTION option) {
    return (option == FRAME_ENDS_ZACK_EXPECTED) || (option == FRAME_CONTINUES_ZACK_EXPECTED);
  }

  // -- Frames which do have a sub packet --
  HEADER_FORMAT send_ZSINIT(const HEADER_FORMAT desiredHeaderFormat) const;
  HEADER_FORMAT send_ZFILE(const HEADER_FORMAT desiredHeaderFormat, const ZFileTransferOptions &options,
    const char *const filePath, uint64_t fileSize, uint64_t utcModification, uint32_t unixMode,
    uint32_t filesCount, uint64_t bytesCount) const;
  HEADER_FORMAT send_ZDATA(const uint8_t *const data, const size_t dataLen, const file_pos_t filePos,
    const bool bNewFrame, const CRC_OPTION crcOption) const;
  // -- End of frames with a sub packet

  // -- Frames without a sub packet --
  HEADER_FORMAT send_ZRINIT(const HEADER_FORMAT desiredHeaderFormat) const;
  HEADER_FORMAT send_ZRQINIT(const HEADER_FORMAT desiredHeaderFormat) const;
  HEADER_FORMAT send_ZFIN(const HEADER_FORMAT desiredHeaderFormat) const;
  HEADER_FORMAT send_ZEOF(const HEADER_FORMAT desiredHeaderFormat, file_pos_t fileLength) const;
  HEADER_FORMAT send_ZSKIP(const HEADER_FORMAT desiredHeaderFormat) const;
  HEADER_FORMAT send_ZFERR(const HEADER_FORMAT desiredHeaderFormat) const;
  HEADER_FORMAT send_ZRPOS(const HEADER_FORMAT desiredHeaderFormat, file_pos_t filePos) const;
  HEADER_FORMAT send_ZACK(const uint32_t zpx) const;
  HEADER_FORMAT send_ZNAK() const;
  // -- End of frames without a sub packet

  // -- Sequences without frame  --
  void send_SESSION_ABORT() const;
  void send_ATTN() const;
  void send_OverAndOut(const bool bFlushTxFifo) const;
  // -- End of sequences without frame  --

  static inline uint8_t getCrc16Byte(uint16_t crc16, bool bHighByte)
    {
      const uint8_t result = bHighByte ?
          (crc16 >> 8) & 0xff : (crc16 & 0xff);
      return result;
    }

  static inline uint8_t getCrc32Byte(uint32_t crc32, bool bHighWord, bool bHighByte)
    {
      const uint8_t result = bHighWord ?
          getCrc16Byte((crc32 >> 16) & 0xffff, bHighByte) : getCrc16Byte(crc32 & 0xffff, bHighByte);
      return result;
    }

  // The send function is placed to this interface, just for testability reasons.
  class ISendFunctionProvider {
  public:
    virtual void execute(DeferredOutputStream &outputStream, bool escapeAllControlCharacters,
      const HEADER_FORMAT allowedHeaderFormat, const uint8_t *bytes, size_t len, bool withXON,
      const uint8_t *crcDleSequence) = 0;
  };

  // There is a default send function provider that will be established at
  // construction of TxFrame.
  // Passing a null pointer here, will restore the default send function
  // provider.
  void setSendFunctionProvider(ISendFunctionProvider *sendFunctionProvider);

private:
  ISendFunctionProvider* mSendFunctionProvider;
  const ZSession* mSession;
};

extern const TxFrame::CRC_OPTION frameContinuesOptions[2];
extern const TxFrame::CRC_OPTION frameEndsOptions[2];
extern const uint8_t* crcDleSeq(TxFrame::CRC_OPTION crcOption);

} /* namespace ZModemNonBlocking */

#endif /* ZENCODER_TXFRAME_H_ */

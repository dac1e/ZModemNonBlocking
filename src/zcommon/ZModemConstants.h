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

#ifndef ZMODEMCONSTANTS_H_
#define ZMODEMCONSTANTS_H_

#include <stdint.h>

#if not defined ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif

namespace ZModemNonBlocking {
  /*
   * ascii constants
   */

  static constexpr uint8_t  SOH = 0x01;
  static constexpr uint8_t  STX = 0x02;
  static constexpr uint8_t  EOT = 0x04;
  static constexpr uint8_t  ENQ = 0x05;
  static constexpr uint8_t  ACK = 0x06;
  static constexpr uint8_t  LF = 0x0a;
  static constexpr uint8_t  CR = 0x0d;
  static constexpr uint8_t  XON = 0x11;
  static constexpr uint8_t  XOFF = 0x13;
  static constexpr uint8_t  NAK = 0x15;
  static constexpr uint8_t  CAN = 0x18;


  /*
   * zmodem frame types
   */
  enum FRAME_TYPE:uint8_t {
    ZRQINIT    = 0,      /* request receive init (s->r) */
    ZRINIT     = 1,      /* receive init (r->s) */
    ZSINIT     = 2,      /* send init sequence (optional) (s->r) */
    ZACK       = 3,      /* ack to ZRQINIT ZRINIT or ZSINIT (s<->r) */
    ZFILE      = 4,      /* file name (s->r) */
    ZSKIP      = 5,      /* skip this file (r->s) */
    ZNAK       = 6,      /* last packet was corrupted (?) */
    ZABORT     = 7,      /* abort batch transfers (?) */
    ZFIN       = 8,      /* finish session (s<->r) */
    ZRPOS      = 9,      /* resume data transmission here (r->s) */
    ZDATA      = 10,     /* data packet(s) follow (s->r) */
    ZEOF       = 11,     /* end of file reached (s->r) */
    ZFERR      = 12,     /* fatal read or write error detected (?) */
    ZCRC       = 13,     /* request for file CRC and response (?) */
    ZCHALLENGE = 14,     /* security challenge (r->s) */
    ZCOMPL     = 15,     /* request is complete (?) */
    ZCAN       = 16,     /* pseudo frame,  other end cancelled session with 5* CAN */
    ZFREECNT   = 17,     /* request free bytes on file system (s->r) */
    ZCOMMAND   = 18,     /* issue command (s->r) */
    ZSTDERR    = 19,     /* output data to stderr (??) */

    FRAME_TYPE_COUNT,
    INVALID_FRAME_TYPE = FRAME_TYPE_COUNT
  };


  inline bool isValidFrameType(const uint8_t frameType) { return frameType < FRAME_TYPE_COUNT;}
  inline bool ftypeNeedsXON(FRAME_TYPE ftype) {return (ftype != ZACK) && (ftype != ZFIN);}
  extern bool ftypeHasSubPacket(const FRAME_TYPE ftype);
  extern const char* ftypeToString(const FRAME_TYPE& ftype);

  static constexpr uint8_t ZPAD    = '*';
  static constexpr uint8_t ZDLE    = 0x18;
  static constexpr uint8_t ZBIN16  = 'A';
  static constexpr uint8_t ZBIN32  = 'C';
  static constexpr uint8_t ZHEX16  = 'B';

  // ZDLE Sequences: CRC Types
  static constexpr uint8_t ZCRCE = 0x68; /* CRC next, frame ends, header packet follows */
  static constexpr uint8_t ZCRCG = 0x69; /* CRC next, frame continues nonstop */
  static constexpr uint8_t ZCRCQ = 0x6a; /* CRC next, frame continues, ZACK expected */
  static constexpr uint8_t ZCRCW = 0x6b; /* CRC next, frame ends,      ZACK expected */
  static constexpr size_t  CRC_DLE_SEQ_LEN = 2;

  inline bool isCrcNext(uint8_t crcDleSequence) {return (crcDleSequence >= ZCRCE) && (crcDleSequence <= ZCRCW);}
  inline bool isFrameContinued(uint8_t crcDleSequence) {return (crcDleSequence == ZCRCG) || (crcDleSequence == ZCRCQ);}
  inline bool isZackExpected(uint8_t crcDleSequence) {return (crcDleSequence == ZCRCQ)   || (crcDleSequence == ZCRCW);}
  uint8_t crcDleSequenceToCrcType(const uint8_t *crcDleSeq);

  // ZDLE Sequences: ZRUB Types
  static constexpr uint8_t ZRUB0 = 0x6c; /* translate to rubout 0x7f */
  static constexpr uint8_t ZRUB1 = 0x6d; /* translate to rubout 0xff */

  const char* dleSeqToText(const uint8_t dleSeq);
  const char* dleSeqToSemantics(const uint8_t dleSeq);

  /*
   * Byte positions within header array
   */

  static constexpr int FTYPE = 0; /* frame type */

  static constexpr int ZF0 = 4;  /* First flags byte */
  static constexpr int ZF1 = 3;
  static constexpr int ZF2 = 2;
  static constexpr int ZF3 = 1;

  static constexpr int ZP0 = 1;  /* Low order 8 bits of position */
  static constexpr int ZP1 = 2;
  static constexpr int ZP2 = 3;
  static constexpr int ZP3 = 4;  /* High order 8 bits of file position */

  extern const uint8_t abortSequence[18]; // terminated with '\0'

  extern const uint8_t ZDLE_ZCRCE[];
  extern const uint8_t ZDLE_ZCRCG[];
  extern const uint8_t ZDLE_ZCRCQ[];
  extern const uint8_t ZDLE_ZCRCW[];
}

#endif /* ZMODEMCONSTANTS_H_ */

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

#ifndef CAPABILITIES_H_
#define CAPABILITIES_H_

#include <stdint.h>

#include "zutilities/StaticArray.h"

namespace ZModemNonBlocking {

class Capabilities {

  uint16_t mFileBufferSize;
  uint16_t mFlags;
  StaticArray<uint8_t, 32> mAttn;

public:
  // Flags
  static constexpr uint16_t CANFDX  = 0x01; /* Rx can send and receive true full duplex */
  static constexpr uint16_t CANOVIO = 0x02; /* Rx can receive data during disk I/O */
  static constexpr uint16_t CANBRK  = 0x04; /* Rx can send a break signal */
  static constexpr uint16_t CANCRY  = 0x08; /* Receiver can decrypt */
  static constexpr uint16_t CANLZW  = 0x10; /* Receiver can uncompress */
  static constexpr uint16_t CANFC32 = 0x20; /* Receiver can use 32 bit Frame Check */
  static constexpr uint16_t ESCCTL  = 0x40; /* Receiver expects ctl chars to be escaped */
  static constexpr uint16_t ESC8    = 0x80; /* Receiver expects 8th bit to be escaped */

  static constexpr uint16_t FLAGS_DEFAULT = CANFDX | CANOVIO | CANFC32;

  // Special value for buffer size
  static constexpr uint16_t NONSTOP_IO = 0; /* Receiver expects 8th bit to be escaped */


  Capabilities(uint16_t flags);
  Capabilities();

  uint16_t getFlags() const {return mFlags;}
  void setFlags(uint8_t zf0, uint8_t zf1) {mFlags = zf0 | (zf1 << 8);}

  void resetFlag(uint16_t flag) {mFlags &= (~flag);}
  void setFlag(uint16_t flag) {mFlags |= flag;}

  bool isCANFDX() const {return (mFlags & CANFDX) != 0;}
  bool isCANOVIO()const {return (mFlags & CANOVIO) != 0;}
  bool isCANBRK() const {return (mFlags & CANBRK) != 0;}
  bool isCANCRY() const {return (mFlags & CANCRY) != 0;}
  bool isCANLZW() const {return (mFlags & CANLZW) != 0;}
  bool isCANFC32()const {return (mFlags & CANFC32) != 0;}
  bool isESCCTL() const {return (mFlags & ESCCTL) != 0;}
  bool isESC8()   const {return (mFlags & ESC8) != 0;}

  void setCANFDX()  {setFlag(CANFDX);}
  void setCANOVIO() {setFlag(CANOVIO);}
  void setCANBRK()  {setFlag(CANBRK);}
  void setCANCRY()  {setFlag(CANCRY);}
  void setCANLZW()  {setFlag(CANLZW);}
  void setCANFC32() {setFlag(CANFC32);}
  void setESCCTL()  {setFlag(ESCCTL);}
  void setESC8()    {setFlag(ESC8);}

  void resetCANFDX()  {resetFlag(CANFDX);}
  void resetCANOVIO() {resetFlag(CANOVIO);}
  void resetCANBRK()  {resetFlag(CANBRK);}
  void resetCANCRY()  {resetFlag(CANCRY);}
  void resetCANLZW()  {resetFlag(CANLZW);}
  void resetCANFC32() {resetFlag(CANFC32);}
  void resetESCCTL()  {resetFlag(ESCCTL);}
  void resetESC8()    {resetFlag(ESC8);}


  uint8_t getZF1(uint16_t flagMask) const {return ((mFlags & flagMask) >> 8) & 0xff;}
  uint8_t getZF0(uint16_t flagMask) const {return ((mFlags & flagMask) & 0xff);}

  uint8_t getZF1() const {return (mFlags >> 8) & 0xff;}
  uint8_t getZF0() const {return (mFlags & 0xff);}

  uint8_t getZP1() const {return (mFileBufferSize >> 8) & 0xff;}
  uint8_t getZP0() const {return (mFileBufferSize & 0xff);}

  void setFileBufferSize(uint16_t bufferSize = NONSTOP_IO) {mFileBufferSize = bufferSize;}
  void setFileBufferSize(uint8_t zp0, uint8_t zp1) {mFileBufferSize = zp0 | (zp1 << 8);}

  uint16_t getFileBufferSize() const {return mFileBufferSize;}

  bool setAttn(const uint8_t *const bytes, const size_t count);
  const uint8_t* getAttn(size_t& size) const {size = mAttn.size(); return mAttn.data();}

  const char* zfToString(char *buffer) const; // buffer must be at least 15 characters long
  const char* zpToString(char *buffer) const ; // buffer must be at least 15 characters long
};

} /* namespace ZModemNonBlocking */

#endif /* CAPABILITIES_H_ */

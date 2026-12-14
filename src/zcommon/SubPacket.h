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

#ifndef SUBPACKET_H_
#define SUBPACKET_H_

#include "zutilities/DynamicByteArray.h"
#include "zcommon/HeaderFormat.h"
#include "zcommon/ZModemConstants.h"
#include "zcommon/Header.h"

namespace ZModemNonBlocking {

class SubPacket: private DynamicByteArray {
  typedef DynamicByteArray base_class_t;

  const SubPacket& operator=(const SubPacket& other) = delete;

  Header mHeader;

  uint8_t mCrcDleSequence;
  size_t  mCrcPos;

  uint16_t mCalculatedCrc16;
  uint32_t mCalculatedCrc32;

  void updateCrc_(const uint8_t byte);
  inline void clearCrc_();

public:
  SubPacket();

  using base_class_t::operator[];
  using base_class_t::size;
  using base_class_t::data;
  using base_class_t::toString;

  bool push(const uint8_t byte) override;
  // Important: clear() does not clear the mHeader member.
  void clear() override;
  void clearHeader() {mHeader.clear();}
  void move(SubPacket &other);

  FRAME_TYPE getFrameType() const {return mHeader.getFrameType();}

  void saveHeader(const Header& header) {mHeader = header;}
  const Header& getHeader() const {return mHeader;}
  Header& getHeader() {return mHeader;}

  bool isCrcOk() const;

  DynamicByteArray payload() const {return DynamicByteArray(*this, payloadSize());}
  size_t payloadSize() const {return mCrcPos;}


  void establishCrcPos(const uint8_t crcDleSequence);
  uint8_t getCrcDleSequence() {return mCrcDleSequence;}
  void setCrcDleSequence(const uint8_t crcDleSequence) {mCrcDleSequence = crcDleSequence;}

  size_t receivedCrcLength() {return size() - mCrcPos;}
  bool isCrcReceived();
  size_t crcPos() const {return mCrcPos;}

};

}  // namespace ZModemNonBlocking



#endif /* SUBPACKET_H_ */

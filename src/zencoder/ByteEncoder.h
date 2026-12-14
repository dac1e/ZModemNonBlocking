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

#ifndef ZMODEMESCAPEENCODER_H_
#define ZMODEMESCAPEENCODER_H_

#include <stdint.h>
#include <stddef.h>
#include "Stream.h"

namespace ZModemNonBlocking {

class ByteEncoder {
public:
  ByteEncoder();
  ByteEncoder(const uint8_t byte, bool escapeAllControlCharacters, bool bAsHex);
  void encode(const uint8_t byte, bool escapeAllControlCharacters, bool bAsHex);

  typedef const uint8_t *const_iterator;
  inline const_iterator begin() const {return &mEncoded[0];}
  inline const_iterator end() const {return &mEncoded[mLength];}
  inline size_t length() const {return mLength;}
  inline void clear() {mLength = 0;}

private:
  size_t encode_(uint8_t *encoded, const uint8_t byte, bool escapeAllControlCharacters) const;
  static size_t encodeZRUB_(uint8_t *encoded, const uint8_t byte);
  static size_t escape_(uint8_t *encoded, const uint8_t byte);

  uint8_t mEncoded[2];
  size_t mLength;

  bool mForceEscapeLF; // TeraTerm escapes LF
  bool mForceEscapeGS; // TeraTerm escapes GS
};

} /* namespace ZModemNonBlocking */

#endif /* ZMODEMESCAPEENCODER_H_ */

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

#ifndef ZTEST_STREAMSTUB_H_
#define ZTEST_STREAMSTUB_H_

#include "zarduino_dependencies/arduinoStream.h"

#include "zutilities/DynamicByteArray.h"
#include "zcommon/HeaderFormat.h"

namespace ZModemNonBlocking {


class StreamStub : public Stream {
protected:
  DynamicByteArray mBuffer;
  size_t mConsumed;
  const char* const mName;

public:
  struct ESCAPED_BYTE {bool isDecoded; bool isEscaped; uint8_t value;};

  StreamStub(const char* name = nullptr);

  int available() override {return mConsumed < mBuffer.size();}
  int read() override;
  int peek() override;
  size_t write(uint8_t) override;
  void flush() override;
  void clear();

  void dropConsumed() {dropFront(mConsumed);}
  void dropFront(size_t count);

  size_t consumed() const {return mConsumed;}
  size_t size() const {return mBuffer.size();}

  const uint8_t* data() const {return mBuffer.data();}
  uint8_t operator[](size_t i) const {return mBuffer[i];}
  uint8_t at(size_t i) const {return mBuffer[i];}

  bool equals(const uint8_t *expected, size_t expectedLen) const;
  bool equals(const char *szExpected) const;
  bool beginsWith(const uint8_t *expected, size_t expectedLen) const;
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_STREAMSTUB_H_ */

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

#ifndef ZCOMMON_STATEMACHINEEVENT_H_
#define ZCOMMON_STATEMACHINEEVENT_H_

#include <stdint.h>
#include "zutilities/DynamicByteArray.h"

namespace ZModemNonBlocking {

template<typename ENUM>
class StringableEnum {
protected:
  typedef ENUM enum_t;
  static const char* (*const mToString)(const enum_t&);
  enum_t mValue;
  const char *const mPrefix;
  mutable DynamicByteArray mBuffer;

public:
  StringableEnum(const enum_t &value, const char *const prefix) :
      mValue(value), mPrefix(prefix)
    {
    }

  const char* toString() const
    {
      if(mPrefix) {
        mBuffer.push(mPrefix);
        mBuffer.push(':');
        mBuffer.push(mToString(mValue));
        return mBuffer.toString();
      }
      return mToString(mValue);
    }
};

template<typename ENUM>
inline StringableEnum<ENUM> make_StringableEnum(const ENUM &value)
  {
    return StringableEnum<ENUM>(value, nullptr);
  }

template<typename ENUM>
inline StringableEnum<ENUM> make_StringableEnum(const char *const prefix, const ENUM &value)
  {
    return StringableEnum<ENUM>(value, prefix);
  }

} /* namespace ZModemNonBlocking */

#endif /* ZCOMMON_STATEMACHINEEVENT_H_ */

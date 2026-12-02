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

#ifndef ZCOMMON_IFILEPOSPROVIDER_H_
#define ZCOMMON_IFILEPOSPROVIDER_H_

#include "zfilesys/file_pos_t.h"

namespace ZModemNonBlocking {

class ZSession;

class IFilePosProvider {
public:
  virtual file_pos_t getFilePos() const = 0;
  virtual void setSession(ZSession *session) = 0;

};

} // namespace ZModemNonBlocking {

#endif /* ZCOMMON_IFILEPOSPROVIDER_H_ */

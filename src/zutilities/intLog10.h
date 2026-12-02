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

#ifndef ZUTILITIES_INTLOG10_H_
#define ZUTILITIES_INTLOG10_H_

namespace ZModemNonBlocking {

inline int intLog10(unsigned int n) {
    // logarithm is not defined for 0
    if (n == 0) return -1;

    int result = 0;
    while (n >= 10) {
        n /= 10;
        result++;
    }
    return result;
}

}

#endif /* ZUTILITIES_INTLOG10_H_ */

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

#ifndef ZTEST_TESTRXHEADERINTRO_H_
#define ZTEST_TESTRXHEADERINTRO_H_

namespace ZModemNonBlocking {

class TestRxHeaderIntro {
public:
  static void run();

private:
  static void testArbitrary();
  static void testInvalidBinIntro();
  static void testInvalidBinIntro2();
  static void testValidBin16Intro();
  static void testValidBin32Intro();
  static void testValidHex16Intro();
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_TESTRXHEADERINTRO_H_ */

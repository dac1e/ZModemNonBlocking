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

#include <ctime>
#include "ztest/Test.h"
#include "zlog/ZModemLogger.h"
#include "zfilesys/RamFileHandling.h"

namespace ZModemNonBlocking {

static const char* testUtcToString(std::time_t utc)
  {
    switch(utc) {
      case TEST_UTC_FIRST_OF_JANUARY_2000:
        return "1st of Jan. 2000";
      case TEST_UTC_2ND_OF_JANUARY_2000:
        return "2nd of Jan. 2000";
      case TEST_UTC_3RD_OF_JANUARY_2000:
        return "3rd of Jan. 2000";
    }
    return "?";
  }

void logFileContents(ZModemLogger &logger, const char *const filePath)
  {
    logger.println();
    logger.print(filePath);
    logger.print(", modification time: ");
    logger.print(testUtcToString( RamFileSystem::getLastModified(filePath)));
    logger.println(", contents: ");
    logger.println("------->");
    RamFileSystem::dumpFile(logger, filePath, false);
    logger.println("-------<");
  }

} // namespace ZModemNonBlocking

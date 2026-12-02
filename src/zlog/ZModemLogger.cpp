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

#include "ZModemLogger.h"

#if ZMODEM_LOG

#include "zarduino_dependencies/arduinoMillis.h"
#include "zutilities/DynamicByteArray.h"
#include "ZModemLogSources.h"

namespace ZModemNonBlocking {

const char* const szUnhandledEvent = "unhandled event: ";
const char* const szUnhandledState = "unhandled state: ";

uint32_t ZModemLogger::getTimeStamp() {
  return millis();
}

const char* logLevelToString(LOGLEVEL lt) {
  static const char *const logStrings[] = {
      "FATAL",
      "ERROR",
      "WARN ",
#if ZMODEM_DEBUG
      "DEBUG",
#endif
  };
  return logStrings[static_cast<size_t>(lt)];
}

#if ZMODEM_LOG_WITH_COLOR
const char* ZModemLogger::logLevelColor(LOGLEVEL lt) {
  static const char *const logStrings[] = {
      AnsiiEscape::ANSI_RED,
      AnsiiEscape::ANSI_DARK_ORANGE,
      AnsiiEscape::ANSI_RED,
#if ZMODEM_DEBUG
      AnsiiEscape::ANSI_MAGENTA,
#endif
  };
  return logStrings[static_cast<size_t>(lt)];
  return nullptr;
}
#endif

size_t ZModemLogger::printSource(const uint32_t source)
  {
    DynamicByteArray buffer;
    return base_class_t::print(logSourcesToString(buffer, source));
  }

size_t ZModemLogger::printSourceAndLevelAndFilePos(const uint32_t source, const LOGLEVEL level,
  const file_pos_t &fp)
  {
    size_t charCount = 0;
    if(mLoggerName) {
      charCount += base_class_t::print(mLoggerName);
      charCount += base_class_t::print(": ");
    }

    charCount += printSource(source);
    charCount += base_class_t::print(", ");
    charCount += printLogLevel(level);
    charCount += base_class_t::print("pos=");
    charCount += base_class_t::print(fp);
    charCount += base_class_t::print("[=0x");
    charCount += base_class_t::printHex(fp);
    charCount += base_class_t::print("], ");
    return charCount;
  }

size_t ZModemLogger::printLogLevelFilter()
  {
    size_t charCount = base_class_t::print("---- Current level filter");
    if(mLoggerName) {
      charCount += base_class_t::print(" of ");
      charCount += base_class_t::print(mLoggerName);
    }
    charCount += base_class_t::print(" is ");
    charCount += base_class_t::print(logLevelToString(mLogLevelFilter));
    charCount += base_class_t::println(" ----");
    return charCount;
  }

}

#endif // #if ZMODEM_LOG

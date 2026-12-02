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

#ifndef SRC_UTILITIES_NULLOSTREAMHELPER_H_
#define SRC_UTILITIES_NULLOSTREAMHELPER_H_

#include "zutilities/StringableEnum.h"
#include "zarduino_dependencies/arduinoSerial.h"

#include "zutilities/NullSaveOstream.h"
#include "zutilities/ZModemTestDelay.h"
#include "zutilities/AnsiiEscape.h"
#include "zutilities/printTimeStamp.h"
#include "zfilesys/file_pos_t.h"
#include "StateTransitionString.h"
#include "zfilesys/IFileHandling.h"
#include "ZModemLogSources.h"

#ifndef ZMODEM_LOG
#define ZMODEM_LOG true
#endif ZMODEM_LOG

#ifndef ZMODEM_LOG_WITH_COLOR
#define ZMODEM_LOG_WITH_COLOR true
#endif

namespace ZModemNonBlocking {

enum class LOGLEVEL {
  FATAL_ERROR,
  ERROR,
  WARNING,
#if ZMODEM_DEBUG
  DEBUG,
#else
  DEBUG = WARNING, // ZMODEM_DEBUG not available: map to warning
#endif
};

#if ZMODEM_LOG

template<typename STATE> class StateMachineState;
const char* logLevelToString(LOGLEVEL lt);

class ZModemLogger : public NullSaveOstream<Stream> {
  static constexpr LOGLEVEL DEFAULT_LOG_LEVEL = LOGLEVEL::WARNING;

  typedef NullSaveOstream<Stream> base_class_t;
  static uint32_t getTimeStamp();

  uint32_t  mSourceFilter;
  LOGLEVEL  mLogLevelFilter;
  const char* const mLoggerName;

#if ZMODEM_LOG_WITH_COLOR
  inline size_t setColor(const char* const ansiiEscape) {return base_class_t::print(ansiiEscape);}
  inline size_t resetColor() {return base_class_t::print(AnsiiEscape::ANSI_RESET);}
  static const char* logLevelColor(LOGLEVEL lt);

  size_t printLogLevel(const LOGLEVEL level)
    {
      const char* const ansiiEscape = logLevelColor(level);
      if(ansiiEscape) {
        size_t charCount = setColor(ansiiEscape);
        charCount += base_class_t::print(logLevelToString(level)) + base_class_t::print(':');
        charCount += resetColor();
        return charCount;
      }
      return base_class_t::print(logLevelToString(level)) + base_class_t::print(':');
    }

#else
  inline size_t setColor(const char* const ansiiEscape) {return 0;}
  inline size_t resetColor() {return 0;}
  static inline const char* logLevelColor(LOGLEVEL lt) {return nullptr;}

  size_t printLogLevel(const LOGLEVEL level)
    {
      return base_class_t::print(logLevelToString(level)) + base_class_t::print(':');
    }

#endif

  size_t printSourceAndLevelAndFilePos(const uint32_t source, const LOGLEVEL level, const file_pos_t &fp);
  size_t printSource(const uint32_t source);

  template <typename T>
  inline size_t printValue(const T &value, const char* const ansiiColor)
    {
      if(ansiiColor) {
        size_t charCount = setColor(ansiiColor);
        charCount += base_class_t::print(value);
        charCount += resetColor();
        return charCount;
      }
      return base_class_t::print(value);
    }

  static constexpr uint32_t TIME_STAMP_DIGITS = 9;

  template<bool WITH_CRLF>
  size_t printTimeStamp_(const uint32_t timeStamp)
    {
      if(WITH_CRLF) {
        return printTimeStamp(*this, timeStamp, TIME_STAMP_DIGITS) + base_class_t::println();
      }
      return printTimeStamp(*this, timeStamp, TIME_STAMP_DIGITS);
    }

  template<typename S>
  size_t printStateAndFunction(const StateMachineState<S> &state, const char *function)
    {
      size_t charCount = base_class_t::print(state.toString());
      charCount += base_class_t::print(", ");
      charCount += base_class_t::print(function);
      return charCount;
    }

public:
  ZModemLogger(Stream *outputStream /* may be nullptr */, const char *const loggerName) :
      base_class_t(outputStream), mSourceFilter(LOGSRC_DEFAULT), mLogLevelFilter(DEFAULT_LOG_LEVEL),
      mLoggerName(loggerName)
    {
    }

  void setOutputStream(Stream* outputStream /* may be nullptr */) {base_class_t::setOstream(outputStream);}

  inline void setLogLevelFilter(const LOGLEVEL logLevel) {mLogLevelFilter = logLevel;}
  inline LOGLEVEL getLogLevelFilter() const {return mLogLevelFilter;}
  size_t printLogLevelFilter();

  inline void enableSources(const uint32_t sourceFlags) {mSourceFilter |= sourceFlags;}
  inline void disableSources(const uint32_t sourceFlags) {mSourceFilter &= ~sourceFlags;}
  inline void setSources(const uint32_t sourceFlags) {mSourceFilter = sourceFlags;}

  template<typename S, typename T>
  size_t log(const char* const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t& fp,
    const StateMachineState<S>& state, const char* function, const IFileHandling& fileHandling,
    file_handle_t fileHandle, const char* text1, const T& value) {
    if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
      const uint32_t timeStamp = getTimeStamp();
      size_t charCount = printTimeStamp_<false>(timeStamp);
      charCount += printSourceAndLevelAndFilePos(source, lt, fp);
      charCount += printStateAndFunction(state, function);
      charCount += base_class_t::print(", ");

      {
        const char* const  filePath = fileHandling.fileHandleToFilePath(fileHandle);
        if(filePath) {
          charCount += base_class_t::print(filePath);
        } else {
          charCount += base_class_t::print("invalid file handle");
        }
        charCount += base_class_t::print(", ");
      }

      charCount += base_class_t::print(text1);
      charCount += base_class_t::print(": ");
      charCount += printValue(value, ansiiColor);
      charCount += base_class_t::println();
      return charCount;
    }
    return 0;
  }

  size_t logStateTransition(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt,
    const file_pos_t &fp, const StateTransitionString &value)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printValue(value.toString(), ansiiColor);
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename S, typename T, typename U, typename V>
  size_t log(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t &fp,
    const StateMachineState<S> &state, const char *function, const StringableEnum<T> &e0,
    const StringableEnum<U> &e1, const V &value)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printStateAndFunction(state, function);
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(e0.toString());
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(e1.toString());
        charCount += base_class_t::print(": ");
        charCount += printValue(value, ansiiColor);
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename S, typename T, typename U>
  size_t log(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t &fp,
    const StateMachineState<S> &state, const char *function, const StringableEnum<T> &e0,
    const StringableEnum<U> &e1)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printStateAndFunction(state, function);
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(e0.toString());
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(e1.toString());
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename S, typename T, typename V>
  size_t log(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t &fp,
    const StateMachineState<S> &state, const char *function, const StringableEnum<T> &e0, const char *text,
    const V &value)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printStateAndFunction(state, function);
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(e0.toString());
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(text);
        charCount += base_class_t::print(": ");
        charCount += printValue(value, ansiiColor);
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename S, typename T, typename V>
  size_t log(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t &fp,
    const StateMachineState<S> &state, const char *function, const StringableEnum<T> &e0, const V &value)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printStateAndFunction(state, function);
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(e0.toString());
        charCount += base_class_t::print(": ");
        charCount += printValue(value, ansiiColor);
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename S, typename T>
  size_t log(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t &fp,
    const StateMachineState<S> &state, const char *function, const StringableEnum<T> &e0)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printStateAndFunction(state, function);
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(e0.toString());
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename S>
  size_t log(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t &fp,
    const StateMachineState<S> &state, const char *function)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printStateAndFunction(state, function);
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename S, typename T>
  size_t log(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t &fp,
    const StateMachineState<S> &state, const char *function, const char *text, const T &value)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printStateAndFunction(state, function);
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(text);
        charCount += base_class_t::print(": ");
        charCount += printValue(value, ansiiColor);
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename S>
  size_t log(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t &fp,
    const StateMachineState<S> &state, const char *function, const char *text)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printStateAndFunction(state, function);
        charCount += base_class_t::print(": ");
        charCount += printValue(text, ansiiColor);
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename S, typename T>
  size_t log(const char *const ansiiColor, const uint32_t source, LOGLEVEL lt, const file_pos_t &fp,
    const StateMachineState<S> &state, const char *function, const char *text, const char *text2,
    const T &value)
    {
      if((lt <= mLogLevelFilter) && (mSourceFilter & source)) {
        const uint32_t timeStamp = getTimeStamp();
        size_t charCount = printTimeStamp_<false>(timeStamp);
        charCount += printSourceAndLevelAndFilePos(source, lt, fp);
        charCount += printStateAndFunction(state, function);
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(text);
        charCount += base_class_t::print(", ");
        charCount += base_class_t::print(text2);
        charCount += base_class_t::print(": ");
        charCount += printValue(value, ansiiColor);
        charCount += base_class_t::println();
        return charCount;
      }
      return 0;
    }

  template<typename T>
  size_t logFatalErr(const char *function, const StringableEnum<T> &e0)
    {
      const uint32_t timeStamp = getTimeStamp();
      size_t charCount = printTimeStamp_<false>(timeStamp);
      charCount += printLogLevel(LOGLEVEL::FATAL_ERROR);
      charCount += base_class_t::print("in ");
      charCount += base_class_t::print(function);
      charCount += base_class_t::print(", ");
      charCount += printValue(e0.toString(), nullptr);
      resetColor();
      return charCount;
    }

};

extern const char* const szUnhandledEvent;
extern const char* const szUnhandledState;

#else

// Logging disabled -> ZModemLogger dummy implementation
class ZModemLogger {
public:
  ZModemLogger(Stream *outputStream /* may be nullptr */, const char *const loggerName)
    {
    }

  inline void setOutputStream(Stream* outputStream) {}
  inline void setLogLevelFilter(const LOGLEVEL logLevel) {}
  inline LOGLEVEL getLogLevelFilter() const {return LOGLEVEL::FATAL_ERROR;}
  inline void enableSources(const uint32_t sourceFlags) {}
  inline void disableSources(const uint32_t sourceFlags) {}
  inline void setSources(const uint32_t sourceFlags) {}
  inline size_t printLogLevelFilter() {return 0;}

};
#endif // #if ZMODEM_LOG

} // namespace ZModemNonBlocking


#if ZMODEM_LOG && ZMODEM_DEBUG
#define ZMODEM_LOG_DEBUG(source, ...)                 ZModemTest::zdelay(getSession().getLogger().log(nullptr, source, LOGLEVEL::DEBUG, getSession().getFilePos(), mState, __FUNCTION__, ##__VA_ARGS__), USEC_DELAY_PER_CHAR)
#define ZMODEM_LOG_STATE_TRANSITION(source, ...)      ZModemTest::zdelay(getSession().getLogger().logStateTransition(nullptr, source, LOGLEVEL::DEBUG, getSession().getFilePos(), ##__VA_ARGS__), USEC_DELAY_PER_CHAR)
#else
#define ZMODEM_LOG_DEBUG(source, ...)
#define ZMODEM_LOG_STATE_TRANSITION(source, ...)
#endif

#if ZMODEM_LOG
#define ZMODEM_LOG_WARNING(source, ...)   ZModemTest::zdelay(getSession().getLogger().log(nullptr, source, LOGLEVEL::WARNING, getSession().getFilePos(), mState, __FUNCTION__, ##__VA_ARGS__), USEC_DELAY_PER_CHAR)
#define ZMODEM_LOG_ERROR(source, ...)     ZModemTest::zdelay(getSession().getLogger().log(nullptr, source, LOGLEVEL::ERROR, getSession().getFilePos(), mState, __FUNCTION__, ##__VA_ARGS__), USEC_DELAY_PER_CHAR)
#define ZMODEM_LOG_FATAL_ERROR(...)       ZModemTest::zdelay(getSession().getLogger().logFatalErr(__FUNCTION__, ##__VA_ARGS__), USEC_DELAY_PER_CHAR)
#else
#define ZMODEM_LOG_WARNING(source, ...)
#define ZMODEM_LOG_ERROR(source, ...)
#define ZMODEM_LOG_FATAL_ERROR(...)
#endif

#if ZMODEM_LOG && ZMODEM_LOG_WITH_COLOR
#define ZMODEM_LOGC_DEBUG(ansiiColor, source, ...)   ZModemTest::zdelay(getSession().getLogger().log(ansiiColor, source, LOGLEVEL::DEBUG, getSession().getFilePos(), mState, __FUNCTION__, ##__VA_ARGS__), USEC_DELAY_PER_CHAR)
#define ZMODEM_LOGC_WARNING(ansiiColor, source, ...) ZModemTest::zdelay(getSession().getLogger().log(ansiiColor, source, LOGLEVEL::WARNING, getSession().getFilePos(), mState, __FUNCTION__, ##__VA_ARGS__), USEC_DELAY_PER_CHAR)
#define ZMODEM_LOGC_ERROR(ansiiColor, source, ...)   ZModemTest::zdelay(getSession().getLogger().log(ansiiColor, source, LOGLEVEL::ERROR, getSession().getFilePos(), mState, __FUNCTION__, ##__VA_ARGS__), USEC_DELAY_PER_CHAR)
#else
#define ZMODEM_LOGC_DEBUG(ansiiColor, ...)   ZMODEM_LOG_DEBUG(__VA_ARGS__)
#define ZMODEM_LOGC_WARNING(ansiiColor, ...) ZMODEM_LOG_WARNING(__VA_ARGS__)
#define ZMODEM_LOGC_ERROR(ansiiColor, ...)   ZMODEM_LOG_ERROR(__VA_ARGS__)
#endif


#endif /* SRC_UTILITIES_NULLOSTREAMHELPER_H_ */

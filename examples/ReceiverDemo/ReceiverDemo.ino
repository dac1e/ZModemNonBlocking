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

#if not NO_ZMODEM_RECEIVER_DEMO // For easier library development by author. Can be removed together with the #endif at the bottom.

#include <algorithm>

#include "ZModemNonBlocking.h"
#include "zfilesys/RamFileSystem.h"
#include "zarduino_dependencies/arduinoSerial.h"

#include <Arduino.h>
// Delete Arduino macros that are in conflict with std::min and std::max
#undef min
#undef max

static constexpr uint32_t ZMODEM_SERIAL_BAUDRATE = 9600;

// Map ZMODEM serial
#ifndef ZMODEM_SERIAL
#define ZMODEM_SERIAL                     RX0_TX0   // defined in "zarduino_dependencies/arduinoSerial.h"
#endif

// Map debug serial
// The contents of the received files will be dumped on this serial port.
// Logging will appear on this port as well, if ENABLE_LOGGING is set to
// true.
#ifndef ZMODEM_DEBUG_SERIAL
  #ifdef ARDUINO_SAM_DUE
    #define ZMODEM_DEBUG_SERIAL           SerialUSB // only available on Arduino Due
  #else
    #define ZMODEM_DEBUG_SERIAL           RX1_TX1   // defined in "zarduino_dependencies/arduinoSerial.h"
  #endif
#endif

// Tell the sender not to overrun the ZMODEM_SERIAL receive buffer.
// If the processor is fast enough to handle ZModem full
// streaming, that flag can be set to false. If so, note that a
// faster ZMODEM_SERIAL_BAUDRATE requires also a faster processor.
#define WITH_RX_BUFFER_LIMIT true

// Define an RX_BUFFER_LIMIT to be respected by the ZMODEM sender.
// Otherwise a ZMODEM_SERIAL receive buffer overflow could happen.
#if WITH_RX_BUFFER_LIMIT
  #if defined SERIAL_BUFFER_SIZE
    // On some Arduinos, a SERIAL_BUFFER_SIZE macro is defined.
    #define RX_BUFFER_LIMIT SERIAL_BUFFER_SIZE
  #else
    // Define an own limit. Must be small enough to avoid
    // ZMODEM_SERIAL receive buffer overflow.
    #define RX_BUFFER_LIMIT 128
  #endif
#endif

static const bool endsWith(const char* const string, const char* const pattern) {
  const size_t stringSize = strlen(string);
  const size_t patternLen = strlen(pattern);
  if (patternLen > stringSize) {
    return false;
  }
  return std::memcmp(&string[stringSize - patternLen], pattern, patternLen) == 0;
}

static bool isTextFile(const char* const filePath) {
  static const char* const textFileExtensions[] = {".bat", ".txt",".cpp",".h",".c"};

  for(size_t i=0; i < ARRAY_SIZE(textFileExtensions); i++) {
    if(endsWith(filePath, textFileExtensions[i])) {
      return true;
    }
  }
  return false;
}

// Derive an own file handling class, just to dump the received files.
class MyFileHandling : public WriteFileHandling {
  typedef WriteFileHandling base_class_t;
public:
  // Override onTransferAborted for notification.
  bool onTransferAborted(const file_handle_t fileHandle) const override
    {
      const char *const filePath = RamFileSystem::fileHandleToFilePath(fileHandle);
      ZMODEM_DEBUG_SERIAL.print(filePath);
      ZMODEM_DEBUG_SERIAL.print(" transfer aborted. ");

      // Never forget to call the base class implementation.
      return base_class_t::onTransferAborted(fileHandle);
    }

  // Override onTransferComplete for notification.
  virtual bool onTransferComplete(const file_handle_t fileHandle) const
    {
      const char *const filePath = RamFileSystem::fileHandleToFilePath(fileHandle);
      ZMODEM_DEBUG_SERIAL.print(filePath);
      ZMODEM_DEBUG_SERIAL.print(" transfer successfully completed. ");
      // Never forget to call the base class implementation.
      return base_class_t::onTransferComplete(fileHandle);
    }

  // Dump the file on ZMODEM_DEBUG_SERIAL and then delete it.
  bool closeFile(const file_handle_t fileHandle) const override
    {
      if(fileHandle) {
        const char *const filePath = RamFileSystem::fileHandleToFilePath(fileHandle);
        ZMODEM_DEBUG_SERIAL.print("Dumping file ");
        ZMODEM_DEBUG_SERIAL.print(filePath);
        const bool bBinary = not isTextFile(filePath);
        if (bBinary) {
          ZMODEM_DEBUG_SERIAL.println(" as binary: ");
        } else {
          ZMODEM_DEBUG_SERIAL.println(" as text: ");
        }
        RamFileSystem::dumpFile(ZMODEM_DEBUG_SERIAL, filePath, bBinary);
        ZMODEM_DEBUG_SERIAL.println();

        const bool result = base_class_t::closeFile(fileHandle);
        base_class_t::deleteFile(filePath);
        return result;
      }
      ZMODEM_DEBUG_SERIAL.println("Warning, closeFile called with NULL file handle.");
      return false;
    }
};

static MyFileHandling writeFileHandling;
static ZReceiveSession receiveSession(writeFileHandling);

// The setup function is called once at startup of the sketch
void setup()
{
  ZMODEM_SERIAL.begin(ZMODEM_SERIAL_BAUDRATE);
  ZMODEM_DEBUG_SERIAL.begin(ZMODEM_DEBUG_SERIAL_BAUDRATE);

#if ENABLE_LOGGING // Logging will appear on ZMODEM_DEBUG_SERIAL
  // Important: if logging is enabled and WITH_RX_BUFFER_LIMIT is set to false,
  // the ZMODEM_SERIAL_BAUDRATE should be very slow in contrast to
  // ZMODEM_DEBUG_SERIAL_BAUDRATE should be fast. Otherwise the communication might
  // not work, because of ZMODEM_SERIAL receive buffer overrun.

  // Log sources default is LOGSRC_RX_FRAME | LOGSRC_RECEIVER | LOGSRC_SENDER.
  // Refer to LOGSRC_DEFAULT
  receiveSession.getLogger().setOutputStream(&ZMODEM_DEBUG_SERIAL);
  // LOGLEVEL::DEBUG is the most verbose level. Default is LOGLEVEL::WARNING.
  // Refer to ZModemLogger::DEFAULT_LOG_LEVEL
  // However LOGLEVEL::DEBUG is only available if macro ZMODEM_DEBUG is set
  // as compile option: -DZMODEM_DEBUG=true. Otherwise LOGLEVEL::DEBUG
  // will fall back to LOGLEVEL::WARNING. This is to minimize flash memory
  // usage when debugging support is not needed.
  receiveSession.getLogger().setLogLevelFilter(LOGLEVEL::DEBUG);
#endif

#if RX_BUFFER_LIMIT
  {
    Capabilities &ownCapabilities = receiveSession.getOwnCapabilities();
    const size_t fileBufferSize = RX_BUFFER_LIMIT > ZMODEM_MAX_HEADER_LEN ?
        RX_BUFFER_LIMIT - ZMODEM_MAX_HEADER_LEN : 1;
    ownCapabilities.setFileBufferSize(fileBufferSize);

    // ZModem protocol requires CANOVIO to be 0, to respect buffer limits.
    ownCapabilities.resetCANOVIO();

    // TeraTerm requires CANFDX to be 0, to respect buffer limits.
    // So we better reset it as well.
    ownCapabilities.resetCANFDX();
  }
#endif

  // If the sender transmits a file with ZCNL the receiver must know the
  // target format for EndOfLine.
  writeFileHandling.setEolType(EOL_TYPE::WIN);

  // Process 16 transmit bytes and 16 receive bytes at max whithin an update() call.
  receiveSession.setMaxRxBytesToProcessOnUpdate(16);
  receiveSession.setMaxTxBytesToProcessOnUpdate(16);

  receiveSession.begin(ZMODEM_SERIAL);
}

// The loop function is called in an endless loop
void loop()
{
  receiveSession.update();
}

#endif // #if not NO_ZMODEM_RECEIVER_DEMO

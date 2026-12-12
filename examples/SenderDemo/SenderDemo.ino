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

#if not NO_ZMODEM_SENDER_DEMO // For easier library development by author. Can be removed together with the #endif at the bottom.

#include <Arduino.h>

#include "zarduino_dependencies/arduinoSerial.h"
#include "zsender/ZBatchOfFilesProvider.h"
#include "zfilesys/RamFileSystem.h"
#include "zutilities/RingBuffer.h"
#include "ZModemNonBlocking.h"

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

// This will allow to send up to 5 files in one batch.
// However, we send only 3 files in this demo.
static constexpr size_t MAX_BATCH_SIZE = 5;
typedef ZBatchOfFilesProvider<MAX_BATCH_SIZE> my_batch_of_files_type;

namespace DemoFiles { // Some arbitrary files to transmit

// Contents of files:
static const char* const weihnachtsmannContents =
    "Das ist das Haus vom Nikolaus und nebenan vom Weihnachtsmann.";

static const char* const omaFileContents =
    "Meine Oma faehrt im Huehnerstall Motorrad.";

static const char* const longFileContents =
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    "Dies ist eine Datei, die viel mehr als 1024 Character enthält.\r\n"
    ;

// When receiving these files by Teraterm under Windows, they will
// stored in the Windows Downloads folder.
// Note: If the current time is much newer than the modification
// file time below, the files may appear further down in the
// Downloads folder.
static constexpr time_t UTC_3rd_OF_NOVEMBER_2026_19h12m00s = 1788556320;

static const time_t utcModifications[3] = {
    UTC_3rd_OF_NOVEMBER_2026_19h12m00s,
    UTC_3rd_OF_NOVEMBER_2026_19h12m00s,
    UTC_3rd_OF_NOVEMBER_2026_19h12m00s
};

static const char *const filePaths[3] = {
    "Weihnachtsmann.txt", "Oma.txt", "LongFile.txt" };

static const char *const filesContents[3] = {
    weihnachtsmannContents,
    omaFileContents,
    longFileContents,
};

static const ZFileTransferOptions fileOptions[3];
}


// The sendSession will pick the file contents from our RAM file system.
// If you don't want to use this RamFile system here, you can implement
// the IReadFileHandling by your own class and rather pass this to sendSession.
static ReadFileHandling readFileHandling;
static ZSendSession sendSession(readFileHandling);
static my_batch_of_files_type filesToSend;

static void printTransferResult(Stream& stream, const my_batch_of_files_type& filesToSend);
static size_t storeDemoFilesOnRamFileSystem();

static const char* const szUsage = "Type 'download <enter>' to start ZModem sender.";

// The command for starting the zmodem communication.
static const char DOWNLOAD_COMMAND[] = {'d', 'o', 'w', 'n', 'l', 'o', 'a', 'd'};
static constexpr size_t CMD_BUFFER_SIZE = (ARRAY_SIZE(DOWNLOAD_COMMAND));

class CmdBuffer: public ZModemNonBlocking::RingBuffer<char, CMD_BUFFER_SIZE> {
  typedef ZModemNonBlocking::RingBuffer<char, CMD_BUFFER_SIZE> baseClass_t;
  size_t mCharCount;
  bool mIsCR;

public:
  CmdBuffer() : mCharCount(0), mIsCR(false) {}

  void reset() {baseClass_t::reset(); mCharCount = 0;}
  size_t charCount() const {return mCharCount;}

  static bool isCR(const element_type &c) {
    if(c == '\n' || c == '\r') {
      return true;
    }
    return false;
  }

  bool isCR() const {return mIsCR;}

  void push(const element_type &c)
    {
      if(isCR(c)) {
        mIsCR = not mIsCR;
      } else {
        baseClass_t::push(c);
        ++mCharCount;
        mIsCR = false;
      }
    }
};

static bool checkForDownloadCommand(CmdBuffer &cmdBuf, Stream &ioStream)
  {
    bool detected = false;
    while(ioStream.available()) {
      const uint8_t c = ioStream.read();
      cmdBuf.push(c);
      if(cmdBuf.isCR()) {
        if(cmdBuf.size()) {
          // See if we got the upload command.
          detected = (cmdBuf.charCount() == CMD_BUFFER_SIZE) &&
              cmdBuf.endsWith(DOWNLOAD_COMMAND, CMD_BUFFER_SIZE);
          cmdBuf.reset();
          if(detected) {
            // start zmodem transfer on this client.
            ioStream.println("ZModem Send Session started, waiting for files.");
          } else {
            ioStream.println(szUsage);
          }
          break;
        } else {
          ioStream.println(szUsage);
        }
      }
    }
    return detected;
  }

static uint32_t uploadStartTime = 0;
static CmdBuffer commandBuffer;

//The setup function is called once at startup of the sketch
void setup()
  {
    ZMODEM_SERIAL.begin(ZMODEM_SERIAL_BAUDRATE);
    ZMODEM_DEBUG_SERIAL.begin(ZMODEM_DEBUG_SERIAL_BAUDRATE);

    // Clear the ram file system
    RamFileSystem::formatFileSystem();

#if ENABLE_LOGGING // Logging will appear on ZMODEM_DEBUG_SERIAL
  // Important: if logging is enabled and WITH_RX_BUFFER_LIMIT is set to false,
  // the ZMODEM_SERIAL_BAUDRATE should be very slow in contrast to
  // ZMODEM_DEBUG_SERIAL_BAUDRATE should be fast. Otherwise the communication might
  // not work, because of ZMODEM_SERIAL receive buffer overrun.

  // Note log sources default is LOGSRC_RX_FRAME | LOGSRC_RECEIVER | LOGSRC_SENDER.
  // Refer to LOGSRC_DEFAULT
  sendSession.getLogger().setOutputStream(&ZMODEM_DEBUG_SERIAL);
  // LOGLEVEL::DEBUG is the most verbose level. Default is LOGLEVEL::WARNING.
  // Refer to ZModemLogger::DEFAULT_LOG_LEVEL
  // However LOGLEVEL::DEBUG is only available if macro ZMODEM_DEBUG is set
  // as compile option: -DZMODEM_DEBUG=true. Otherwise LOGLEVEL::DEBUG
  // will fall back to LOGLEVEL::WARNING. This is to minimize flash memory
  // usage when debugging support is not needed.
  sendSession.getLogger().setLogLevelFilter(LOGLEVEL::DEBUG);
#endif

    // ---- Use several options within this demo.

    // We use the option to receive 128 bytes at most and transmit 64 bytes at
    // most within an update() call.
    sendSession.setMaxRxBytesToProcessOnUpdate(128);
    sendSession.setMaxTxBytesToProcessOnUpdate(64);
    // We use the option to send the file contents in small chunks of 32 bytes.
    sendSession.setZDataChunkSize(32);
    // We use the option to wait for a receiver acknowledge after 256 bytes
    // have been sent.
    sendSession.setZDataWindowSize(1024);
    // ---- End of options.

    ZMODEM_SERIAL.println();
    ZMODEM_SERIAL.println("--- ZModem Receive Session demo. Set ZmodemAuto=on when using Tera Term. ---");
    ZMODEM_SERIAL.println(szUsage);

    // Push the demo files to the batch of files provider.
    const size_t nFiles = storeDemoFilesOnRamFileSystem();
    for(size_t i = 0; i < nFiles; i++) {
      filesToSend.push(DemoFiles::filePaths[i], DemoFiles::fileOptions[i]);
    }
  }

// The loop function is called in an endless loop
void loop()
  {
    if(not sendSession.isActive()) {
      if(checkForDownloadCommand(commandBuffer, ZMODEM_SERIAL)) {
        sendSession.begin(ZMODEM_SERIAL);
        uploadStartTime = millis();

        // The file batch provider will be detached from the send session
        // automatically, when file transfer is finished or no receiver
        // did respond within 60 seconds.
        sendSession.send(filesToSend);
      }
    } else {
      if(not sendSession.isBusy()) {
        if(millis() - uploadStartTime > 60000) {
          // Timeout after 60 seconds
          sendSession.end();
          ZMODEM_SERIAL.println("No file transfer started, Send Session stopped by timeout.");
        }
      }
    }

    const ZSESSION_EVENT sessionEvent = sendSession.update();
    if(sessionEvent != ZSESSION_EVENT::NONE) {
      sendSession.end();
      printTransferResult(ZMODEM_SERIAL, filesToSend);
    }
  }

static size_t storeDemoFilesOnRamFileSystem()
  {
    WriteFileHandling writeFileHandling(EOL_TYPE::WIN);

    // Create demo files in the ram file system
    for(size_t i = 0; i < ARRAY_SIZE(DemoFiles::filePaths); i++) {
      bool bFileCreated = writeFileHandling.createFile(DemoFiles::filePaths[i], 0);
      if(!bFileCreated) {
        ZMODEM_DEBUG_SERIAL.print("Error, file ");
        ZMODEM_DEBUG_SERIAL.print(DemoFiles::filePaths[i]);
        ZMODEM_DEBUG_SERIAL.println("could not be created.");
        while(true)
          ;

      }
      const file_handle_t handle = writeFileHandling.openFile(DemoFiles::filePaths[i], 0, true);
      writeFileHandling.write(handle, reinterpret_cast<const uint8_t*>(DemoFiles::filesContents[i]),
        std::strlen(DemoFiles::filesContents[i]));
      writeFileHandling.closeFile(handle);
      writeFileHandling.setModificationTime(DemoFiles::filePaths[i], DemoFiles::utcModifications[i]);
    }

    return ARRAY_SIZE(DemoFiles::filePaths);
  }

static void printTransferResult(Stream &stream, const my_batch_of_files_type &filesToSend)
  {
    stream.println();
    stream.println("Transfer result: ");
    my_batch_of_files_type::const_iterator iterator = filesToSend.begin();
    while(iterator != filesToSend.end()) {
      stream.print('\t');
      stream.print(iterator->filePath());
      stream.print(": ");
      stream.println(iterator->getTransferResultAsString());
      ++iterator;
    }
    stream.println("If using TeraTerm, find files in the Downloads folder.");
  }

#endif // #if not NO_ZMODEM_SENDER_DEMO

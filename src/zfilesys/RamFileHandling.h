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

#ifndef TEST_WRITEFILEHANDLINGSTUB_HPP_
#define TEST_WRITEFILEHANDLINGSTUB_HPP_

#include <cstring>

#include "IFileHandling.h"
#include "zutilities/DynamicByteArray.h"
#include "zutilities/NullSaveOstream.h"
#include "zfilesys/RamFileHandling.h"
#include "zfilesys/endOfLine.h"
#include "zarduino_dependencies/arduinoStream.h"

#ifndef ZMODEM_RAM_FILESYS_MAX_SIZE
#define ZMODEM_RAM_FILESYS_MAX_SIZE (0x10000);
#endif

#ifndef ZMODEM_RAM_FILESYS_MAX_FILES
#define ZMODEM_RAM_FILESYS_MAX_FILES (8)
#endif


#if not defined ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif


namespace ZModemNonBlocking {

namespace RamFileSystem { // File system for demo purpose only.
  extern file_pos_t getFreeSpace();
  extern const char* getPath(file_handle_t handle);
  extern std::time_t getLastModified(const char *const filePath);

  extern const uint8_t* fileContents(const char *const filePath);
  extern const char* fileContentsAsString(const char *const filePath);
  extern void setTotalSpace(file_pos_t maxSize);
  extern void formatFileSystem();

  // Note that this file system has only a root directory.
  void listDir(Stream &output);

  // textFileExtensions are comma separated. E.g. ".txt,.cpp,.h"
  extern void dumpAllFileSystemFiles(Stream &output,  const char *const textFileExtensions);
  extern void dumpFile(Stream &output, const char *const filePath, bool binary);
  extern void dumpFile(NullSaveOstream<Stream> &output, const char *const filePath, bool binary);
} // namespace RamFileSystem

class WriteFileHandling : public IWriteFileHandling {
public:
  WriteFileHandling(const EOL_TYPE eol);

  file_pos_t getFreeSpace() const override;
  file_pos_t getSize(const char *const filePath) const override;
  const char* getPath(file_handle_t handle) const override;
  std::time_t getLastModified(const char *const filePath) const override;

  file_handle_t open(const char *const filePath, const file_pos_t writePosition, bool bTruncate) const
      override;
  bool close(const file_handle_t fileHandle) const override;
  bool seek(const file_handle_t fileHandle, const file_pos_t offset) const override;
  file_pos_t position(const file_handle_t fileHandle) const override;
  bool writeBytes(const file_handle_t fileHandle, const uint8_t *bytes, file_pos_t len) const override;
  bool createFile(const char *const filePath, const uint32_t fileMode) const override;
  void removeFile(const char *const filePath) const override;
  bool exists(const char *const filePath) const override;
  void fixLastModified(const char *const filePath, const std::time_t modificationTime) const override;
  EOL_TYPE eolType() const override;
private:
  EOL_TYPE mEolType;
};

class ReadFileHandling : public IReadFileHandling {
public:
  file_pos_t getFreeSpace() const override;
  file_pos_t getSize(const char *const filePath) const override;
  const char* getPath(file_handle_t handle) const override;
  std::time_t getLastModified(const char *const filePath) const override; // as UTC

  file_handle_t open(const char *const filePath) const override;
  bool close(const file_handle_t fileHandle) const override;
  file_pos_t readBytes(const file_handle_t fileHandle, const file_pos_t filePos, uint8_t *bytes,
    file_pos_t len) const override;
};

} // namespace ZModemNonBlocking

#endif /* TEST_WRITEFILEHANDLINGSTUB_HPP_ */

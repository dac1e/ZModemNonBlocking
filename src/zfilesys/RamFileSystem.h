/*
 * WriteFileHandlingStub.hpp
 *
 *  Created on: 16.09.2026
 *      Author: Wolfgang
 */

#pragma once

#ifndef TEST_WRITEFILEHANDLINGSTUB_HPP_
#define TEST_WRITEFILEHANDLINGSTUB_HPP_

#include <cstring>

#include "IFileHandling.h"
#include "zutilities/DynamicByteArray.h"
#include "zutilities/NullSaveOstream.h"
#include "zfilesys/RamFileSystem.h"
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

namespace RamFileSystem { // File system for demo purpose.
  extern file_pos_t fileSystemCurrentFreeBytes();
  extern void setFileSysMaxSize(file_pos_t maxSize);
  extern void formatFileSystem();
  extern const char* fileHandleToFilePath(file_handle_t handle);
  extern const uint8_t* fileContents(const char *const filePath);
  extern std::time_t modificationTime(const char *const filePath);
  extern const char* fileContentsAsString(const char *const filePath);
  extern void dumpFile(Stream &output, const char *const filePath, bool binary);
  extern void dumpFile(NullSaveOstream<Stream> &output, const char *const filePath, bool binary);
  extern void dumpAllFileSystemFiles(Stream &output,
    const char *const textFileExtensions /* Comma separated. E.g. ".txt,.cpp,.h" */);
} // namespace RamFileSystem

class WriteFileHandling : public IWriteFileHandling {
public:
  WriteFileHandling();

  file_pos_t fileSystemCurrentFreeBytes() const override;
  const char* fileHandleToFilePath(file_handle_t handle) const override;

  EOL_TYPE eolType() const override;
  bool canReceiveFile(const char *const filePath) const override;
  bool doesFileExist(const char *const filePath) const override;

  bool createFile(const char *const filePath, const uint32_t fileMode) const override;
  void deleteFile(const char *const filePath) const override;
  file_pos_t fileLength(const char *const filePath) const override;

  std::time_t modificationTime(const char *const filePath) const override;
  void setModificationTime(const char *const filePath, const std::time_t modificationTime) const override;

  /* Set write position */
  bool setPos(const file_handle_t fileHandle, const file_pos_t writePosition) const override;

  file_pos_t getPos(const file_handle_t fileHandle) const override;

  bool write(const file_handle_t fileHandle, const uint8_t *bytes, file_pos_t len) const override;

  /* Open file for writing */
  file_handle_t openFile(const char *const filePath, const file_pos_t writePosition, bool bTruncate) const
      override;

  /* Close file will not be called directly from the receiver.
   * It wiill only be called from onTransferAborted and
   * onTransferDone */
  bool closeFile(const file_handle_t fileHandle) const override;

  void setEolType(const EOL_TYPE eol) {mEolType = eol;}

private:
  bool mCanReceiveFile;
  EOL_TYPE mEolType;
};

class ReadFileHandling : public IReadFileHandling {
public:
  const char* fileHandleToFilePath(file_handle_t handle) const override;
  file_pos_t fileSystemCurrentFreeBytes() const override;
  std::time_t modificationTime(const char *const filePath) const override; // as UTC
  file_pos_t fileLength(const char *const filePath) const override;

  file_handle_t openFile(const char *const filePath) const override;
  file_pos_t read(const file_handle_t fileHandle, const file_pos_t filePos, uint8_t *bytes,
    file_pos_t len) const override;
  bool closeFile(const file_handle_t fileHandle) const override;
};

} // namespace ZModemNonBlocking

#endif /* TEST_WRITEFILEHANDLINGSTUB_HPP_ */

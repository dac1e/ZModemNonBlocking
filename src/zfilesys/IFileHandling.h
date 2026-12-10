/*
 * IReceiveFile.h
 *
 *  Created on: 14.09.2026
 *      Author: Wolfgang
 */

#pragma once

#ifndef ZFILESYS_IFILEHANDLING_H_
#define ZFILESYS_IFILEHANDLING_H_

#include <stdint.h>
#include <stddef.h>
#include <ctime>

#include "zfilesys/endOfLine.h"
#include "zfilesys/file_pos_t.h"

namespace ZModemNonBlocking {

class IFileHandling {
public:
  // Return 0 indefinite amount of free space.
  virtual file_pos_t fileSystemCurrentFreeBytes() const = 0;
  virtual file_pos_t fileLength(const char* const filePath) const = 0;
  // The following function is only required for protocol logging. It may return
  // a dummy string, if the underlying file system does not support to convert
  // a file path from a handle.
  virtual const char* fileHandleToFilePath(file_handle_t handle) const = 0;
  // Return modification time as UTC
  virtual std::time_t modificationTime(const char* const filePath) const = 0;
};

class IReadFileHandling : public IFileHandling {
public:
  IReadFileHandling() {}
  virtual ~IReadFileHandling() {}

  // Open file for reading
  virtual file_handle_t openFile(const char *const filePath) const = 0;
  virtual bool closeFile(const file_handle_t fileHandle) const = 0;
  // Return the number of read bytes
  virtual file_pos_t read(const file_handle_t fileHandle, const file_pos_t filePos, uint8_t *bytes,
    file_pos_t len) const = 0;
};

class IWriteFileHandling: public IFileHandling {
public:
  IWriteFileHandling() {}
  virtual ~IWriteFileHandling() {}

  // Open file for writing. bTruncate will truncate from filePos to the end.
  virtual file_handle_t openFile(const char *const filePath, const file_pos_t filePos,
    bool bTruncate) const = 0;
  virtual bool closeFile(const file_handle_t fileHandle) const = 0;
  // Set write position
  virtual bool setPos(const file_handle_t fileHandle, const file_pos_t filePos) const = 0;
  virtual file_pos_t getPos(const file_handle_t fileHandle) const = 0;
  virtual bool write(const file_handle_t fileHandle, const uint8_t *bytes, file_pos_t len) const = 0;
  virtual bool createFile(const char *const filePath,
    const uint32_t fileMode /* Unix Permissions */) const = 0;
  virtual void deleteFile(const char *const filePath) const = 0;
  virtual bool doesFileExist(const char *const filePath) const = 0;
  virtual void setModificationTime(const char *const filePath,
    const std::time_t modificationTime) const = 0;
  // Get end of line sequence. Either "\r\n\" (win) or "\n" (unix) or \r (mac os until version 9) */
  virtual EOL_TYPE eolType() const = 0;
  // Called from the receiver when transfer is aborted by any reason.
  // This default implementation just calls closeFile.
  // Returns the result of the closeFile call.
  virtual bool onTransferAborted(const file_handle_t fileHandle) const;
  // Called from the receiver when transfer was successfully completed.
  // This default implementation just calls closeFile.
  // Returns the result of the closeFile call. */
  virtual bool onTransferComplete(const file_handle_t fileHandle) const;
};

} /* namespace ZModemNonBlocking */

#endif /* ZFILESYS_IFILEHANDLING_H_ */

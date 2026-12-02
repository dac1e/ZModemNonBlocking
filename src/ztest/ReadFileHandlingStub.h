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

#ifndef ZTEST_READFILEHANDLINGSTUB_H_
#define ZTEST_READFILEHANDLINGSTUB_H_

#include "zfilesys\IFileHandling.h"
#include "zcommon\ZModemAssert.h"

namespace ZModemNonBlocking {

class ReadFileHandlingStub : public IReadFileHandling {
public:
  typedef const char*  file_contents_t;
  typedef const char*  file_path_t;
  typedef const time_t modification_t;

  const size_t           mFileCount;
  const file_path_t*     mFilePaths;
  const modification_t*  mModificationTimes;
  const file_contents_t* mFileContents;

  size_t findIndex(file_path_t filePath) const;

  template<size_t N>
  ReadFileHandlingStub(const file_path_t (&filePaths)[N], const modification_t (&utcModifications)[N],
    const file_contents_t (&fileContents)[N]) :
      mFileCount(N), mFilePaths(filePaths), mModificationTimes(utcModifications), mFileContents(fileContents)
    {
    }

  template<size_t N>
  void setModifications(const modification_t (&utcModifications)[N])
    {
      ZMODEM_ASSERT(0 == mFileCount || N == mFileCount);
      mModificationTimes = utcModifications;
    }

  template<size_t N>
  void setFileContents(const file_contents_t (&fileContents)[N])
    {
      ZMODEM_ASSERT(0 == mFileCount || N == mFileCount);
      mFileContents = fileContents;
    }

  const char* fileHandleToFilePath(file_handle_t handle) const override;
  file_pos_t fileSystemCurrentFreeBytes() const override;
  std::time_t modificationTime(const char *const filePath) const override;
  file_pos_t fileLength(const char *const filePath) const override;
  file_handle_t openFile(const char *const filePath) const override;
  file_pos_t read(const file_handle_t fileHandle, const file_pos_t filePos, uint8_t *bytes,
    file_pos_t len) const override;
  bool closeFile(const file_handle_t fileHandle) const override;
};

} /* namespace ZModemNonBlocking */

#endif /* ZTEST_READFILEHANDLINGSTUB_H_ */

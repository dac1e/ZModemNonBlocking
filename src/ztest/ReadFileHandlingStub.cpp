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

#include <cstring>
#include "ReadFileHandlingStub.h"
#include "zcommon/ZModemAssert.h"

namespace ZModemNonBlocking {

size_t ReadFileHandlingStub::findIndex(file_path_t filePath) const
  {
    size_t i = 0;
    while(i < mFileCount) {
      if(std::strcmp(mFilePaths[i], filePath) == 0) {
        return i;
      }
      i++;
    }
    ZMODEM_ASSERT(false);
    return i;
  }

ZModemNonBlocking::file_pos_t ReadFileHandlingStub::fileSystemCurrentFreeBytes() const
  {
    return 0; /* no limitiation */
  }

time_t ReadFileHandlingStub::modificationTime(const char *const filePath) const
  {
    const size_t i = findIndex(filePath);
    return mModificationTimes[i];
  }

ZModemNonBlocking::file_pos_t ReadFileHandlingStub::fileLength(const char *const filePath) const
  {
    const size_t i = findIndex(filePath);
    return std::strlen(mFileContents[i]);
  }

ZModemNonBlocking::file_handle_t ReadFileHandlingStub::openFile(const char *const filePath) const
  {
    return findIndex(filePath) + 1;
  }

const char* ReadFileHandlingStub::fileHandleToFilePath(file_handle_t handle) const
  {
    return mFilePaths[handle - 1];
  }

ZModemNonBlocking::file_pos_t ReadFileHandlingStub::read(const file_handle_t fileHandle,
  const file_pos_t filePos, uint8_t *bytes, file_pos_t len) const
  {
    const file_contents_t contents = mFileContents[fileHandle - 1];
    const size_t size = std::strlen(contents);
    if(filePos < size) {
      const file_pos_t remain = size - filePos;
      const file_pos_t n = remain < len ?
          remain : len;
      memcpy(bytes, &contents[filePos], n);
      return n;
    }
    return 0;
  }

bool ReadFileHandlingStub::closeFile(const file_handle_t fileHandle) const
  {
    return true;
  }

}

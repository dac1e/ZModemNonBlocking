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

#include "zutilities/ZModemTestDelay.h"
#include "zfilesys/RamFileHandling.h"
#include "zutilities/hexBin.h"

#include "zarduino_dependencies/arduinoSerial.h"

#if not defined ARRAY_SIZE
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(a[0]))
#endif

namespace ZModemNonBlocking {

namespace RamFileSystem {

  struct FileStub {
    DynamicByteArray mFileContents;
    time_t mModificationTime;
    file_pos_t mWritePosition; // Only one write file handle per file supported
    uint32_t mFileMode;

  void write(const uint8_t *bytes, file_pos_t len)
    {
      mFileContents.set(mWritePosition, bytes, len, '\0');
      mWritePosition += len;
    }

    file_pos_t fileLength() const {return mFileContents.size();}
    void clear() {mFileContents.clear(); mWritePosition = 0;}
  };

  // This 'file system cannot store more bytes
  static size_t gFileSysMaxSize = ZMODEM_RAM_FILESYS_MAX_SIZE;

  // This 'file system' can handle up to MAX_FILES files.
  static FileStub gFiles[ZMODEM_RAM_FILESYS_MAX_FILES];

  // The index within this array is the file handle.
  static char* gFilePaths[ZMODEM_RAM_FILESYS_MAX_FILES+1];

  inline FileStub& getFile(const file_handle_t fileHandle)
  {
    ZMODEM_ASSERT(fileHandle);
    return gFiles[fileHandle - 1];
  }

file_handle_t filePathToHandle_(const char *const filePath)
  {
    for(size_t i = 1; i < ARRAY_SIZE(gFilePaths); i++) {
      if(not strcmp(gFilePaths[i], filePath)) {
        return i;
      }
    }
    return 0;
  }

const char* getPath(file_handle_t fileHandle)
  {
    return gFilePaths[fileHandle];
  }

ZModemNonBlocking::file_handle_t createFile_(const char *const filePath, const uint32_t fileMode)
  {
    for(file_handle_t fileHandle = 1; fileHandle < ARRAY_SIZE(gFilePaths); fileHandle++) {
      if(not (gFilePaths[fileHandle])) {
        gFilePaths[fileHandle] = new char[std::strlen(filePath) + 1];
        std::strcpy(gFilePaths[fileHandle], filePath);
        FileStub &file = getFile(fileHandle);
        file.mFileMode = fileMode;
        return fileHandle;
      }
    }
    return 0;
  }

void deleteFile_(file_handle_t fileHandle)
  {
    if(fileHandle) {
      FileStub &file = getFile(fileHandle);
      file.clear();
    }
    if(gFilePaths[fileHandle]) {
      delete[] gFilePaths[fileHandle];
      gFilePaths[fileHandle] = nullptr;
    }
  }

template<typename T>
void dumpFile_(T &output, const file_handle_t handle, bool binary)
  {
    const FileStub &file = getFile(handle);
    size_t charCount = 0;
    if(binary) {
      uint8_t buffer[4];
      buffer[2] = ' ';
      buffer[3] = '\0';

      file_pos_t filePos = 0;
      while(filePos < file.fileLength()) {
        const uint8_t byte = file.mFileContents[filePos];
        binToHex(buffer, &byte, 1);
        charCount += output.print(reinterpret_cast<const char*>(buffer));

        if(not ((++filePos) % 16)) {
          charCount += output.println();
        }
      }
    } else {
      charCount += output.print(file.mFileContents.toString());
    }
    charCount += output.println();

    // Note: zdelay delays only in case ZMODEM_TEST macro is set to true
    ZModemTest::zdelay(charCount, USEC_DELAY_PER_CHAR);
  }

void dumpFile(NullSaveOstream<Stream> &output, const char *const filePath, bool binary)
  {
    const file_handle_t handle = filePathToHandle_(filePath);
    dumpFile_(output, handle, binary);
  }

void dumpFile(Stream &output, const char *const filePath, bool binary)
  {
    const file_handle_t handle = filePathToHandle_(filePath);
    dumpFile_(output, handle, binary);
  }

static bool fileMatchesExtension(const char *const filePath, const char *const commaSeparatedExtensions)
  {
    const char *const filePathExtension = std::strrchr(filePath, '.');
    if(filePathExtension) {
      const char *pNextExtension = commaSeparatedExtensions;
      while(pNextExtension) {
        const char *pNextExtensionEnd = std::strchr(pNextExtension, ',');
        const size_t n = pNextExtensionEnd - pNextExtension;
        if(pNextExtensionEnd) {
          if(std::strncmp(filePathExtension, pNextExtension, n) == 0) {
            return true;
          }
        } else {
          if(std::strcmp(filePathExtension, pNextExtension) == 0) {
            return true;
          }
        }
        pNextExtension = pNextExtensionEnd ? pNextExtensionEnd + 1 : nullptr;
      }
    }
    return false;
  }

void dumpAllFileSystemFiles(Stream &output, const char *const textFileExtensions)
  {
    for(size_t i = 0; i < ZMODEM_RAM_FILESYS_MAX_FILES; i++) {
      const file_handle_t fileHandle = i + 1;
      if(gFilePaths[fileHandle]) {
        output.print(gFilePaths[fileHandle]);
        output.println(" contents: >>>>");
        dumpFile(output, gFilePaths[fileHandle], not fileMatchesExtension(gFilePaths[fileHandle],
          textFileExtensions));
        output.println("<<<<");
      }
    }
  }

void listDir(Stream &output)
  {
    output.println("Directory listing of /:");
    for(size_t i = 0; i < ZMODEM_RAM_FILESYS_MAX_FILES; i++) {
      const file_handle_t fileHandle = i + 1;
      if(gFilePaths[fileHandle]) {
        output.print("  [FILE] ");
        output.print(gFilePaths[fileHandle]);

        output.print(" (");
        const FileStub& file = getFile(fileHandle);
        output.print(file.fileLength());
        output.println(" bytes)");
      }
    }
  }

std::time_t getLastModified(const char *const filePath)
  {
    const file_handle_t handle = filePathToHandle_(filePath);
    if(handle) {
      const FileStub &file = getFile(handle);
      return file.mModificationTime;
    }
    return 0;
  }

const uint8_t* fileContents(const char *const filePath)
  {
    const file_handle_t handle = filePathToHandle_(filePath);
    if(handle) {
      const FileStub &file = getFile(handle);
      return file.mFileContents.data();
    }
    return nullptr;
  }

const char* fileContentsAsString(const char *const filePath)
  {
    const file_handle_t handle = filePathToHandle_(filePath);
    if(handle) {
      const FileStub &file = getFile(handle);
      return file.mFileContents.toString();
    }
    return nullptr;
  }

void formatFileSystem()
  {
    for(file_handle_t fileHandle = 1; fileHandle < ARRAY_SIZE(gFilePaths); fileHandle++) {
      if(gFilePaths[fileHandle]) {
        deleteFile_(fileHandle);
      }
    }
  }

void setTotalSpace(file_pos_t maxSize)
  {
    gFileSysMaxSize = maxSize;
  }

file_pos_t getFreeSpace()
  {
    file_pos_t consumed = 0;
    for(size_t i = 0; i < ZMODEM_RAM_FILESYS_MAX_FILES; i++) {
      const file_handle_t fileHandle = i + 1;
      if(gFilePaths[fileHandle]) {
        const FileStub &file = getFile(fileHandle);
        consumed += std::strlen(gFilePaths[fileHandle]) + file.mFileContents.size() + sizeof(FileStub);
      }
    }
    const file_pos_t freeBytes = consumed < gFileSysMaxSize ?
        gFileSysMaxSize - consumed : 0;

    return freeBytes;
  }

} // namespace RamFileSystem

using namespace RamFileSystem;


/* --- WriteFileHandling --- */

WriteFileHandling::WriteFileHandling(const EOL_TYPE eol) : mEolType(eol)
  {
    for(size_t i = 0; i < ARRAY_SIZE(gFilePaths); i++) {
      gFilePaths[i] = nullptr;
    }
  }

const char* WriteFileHandling::getPath(file_handle_t handle) const
  {
    return RamFileSystem::getPath(handle);
  }

bool WriteFileHandling::exists(const char *const filePath) const
  {
    return filePathToHandle_(filePath) != 0;
  }

file_pos_t WriteFileHandling::getSize(const char *const filePath) const
  {
    const file_handle_t handle = filePathToHandle_(filePath);
    if(handle) {
      const FileStub &file = getFile(handle);
      return file.fileLength();
    }
    return 0;
  }

std::time_t WriteFileHandling::getLastModified(const char *const filePath) const
  {
    return RamFileSystem::getLastModified(filePath);
  }

void WriteFileHandling::fixLastModified(const char *const filePath,
  const std::time_t modificationTime) const
  {
    const file_handle_t handle = filePathToHandle_(filePath);
    FileStub &file = getFile(handle);
    file.mModificationTime = modificationTime;
  }

bool WriteFileHandling::createFile(const char *const filePath, const uint32_t fileMode) const
  {
    return createFile_(filePath, fileMode) != 0;
  }

file_handle_t WriteFileHandling::open(const char *const filePath, const file_pos_t writePosition,
  bool bTruncate) const
  {
    const file_handle_t handle = filePathToHandle_(filePath);
    FileStub &file = getFile(handle);

    if(bTruncate) {
      file.mFileContents.truncate(writePosition);
    }

    if(writePosition > file.mFileContents.size()) {
      const file_pos_t fillLength = writePosition - file.mFileContents.size();
      file.mFileContents.fill('\0', writePosition);
    }

    file.mWritePosition = writePosition;
    return handle;
  }

bool WriteFileHandling::seek(const file_handle_t fileHandle, const file_pos_t offset) const
  {
    FileStub &file = getFile(fileHandle);
    if(offset > file.mFileContents.size()) {
      const file_pos_t fillLength = offset - file.mFileContents.size();
      file.mFileContents.fill('\0', offset);
    }
    file.mWritePosition = offset;
    return true;
  }

ZModemNonBlocking::file_pos_t WriteFileHandling::position(const file_handle_t fileHandle) const
  {
    const FileStub &file = getFile(fileHandle);
    return file.mWritePosition;
  }

bool WriteFileHandling::writeBytes(const file_handle_t fileHandle, const uint8_t *bytes, file_pos_t len) const
  {
    FileStub &file = getFile(fileHandle);
    file.write(bytes, len);
    return true;
  }

bool WriteFileHandling::close(const file_handle_t fileHandle) const
  {
    return true;
  }

void WriteFileHandling::removeFile(const char *const filePath) const
  {
    file_handle_t fileHandle = filePathToHandle_(filePath);
    deleteFile_(fileHandle);
  }

file_pos_t WriteFileHandling::getFreeSpace() const
  {
    return RamFileSystem::getFreeSpace();
  }

EOL_TYPE WriteFileHandling::eolType() const
  {
    return mEolType;
  }

/* --- ReadFile handling --- */
file_handle_t ReadFileHandling::open(const char *const filePath) const
  {
    return filePathToHandle_(filePath);
  }

file_pos_t ReadFileHandling::readBytes(const file_handle_t fileHandle, const file_pos_t filePos, uint8_t *bytes,
  file_pos_t len) const
  {
    FileStub &file = getFile(fileHandle & 0xffff);
    if(filePos < file.mFileContents.size()) {
      const file_pos_t remain = file.mFileContents.size() - filePos;
      const file_pos_t n = remain < len ?
          remain : len;
      memcpy(bytes, &file.mFileContents[filePos], n);
      return n;
    }
    return 0;
  }

bool ReadFileHandling::close(const file_handle_t fileHandle) const
  {
    return true;
  }

std::time_t ReadFileHandling::getLastModified(const char *const filePath) const
  {
    return RamFileSystem::getLastModified(filePath);
  }

file_pos_t ReadFileHandling::getSize(const char *const filePath) const
  {
    const file_handle_t handle = filePathToHandle_(filePath);
    const FileStub &file = getFile(handle);
    return file.fileLength();
  }

file_pos_t ReadFileHandling::getFreeSpace() const
  {
    return 0;
  }

const char* ReadFileHandling::getPath(file_handle_t handle) const
  {
    return RamFileSystem::getPath(handle);
  }

} // namespace ZModemNonBlocking

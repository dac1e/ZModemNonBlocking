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

#ifndef ZSENDER_ZFILEBATCHPROVIDER_H_
#define ZSENDER_ZFILEBATCHPROVIDER_H_

#include "IBatchOfFilesProvider.h"

namespace ZModemNonBlocking {

template<size_t N>
class ZBatchOfFilesProvider : public IBatchOfFilesProvider {
  static constexpr size_t MAX_FILES = N; // Maximum number of files that can be sent in one shot.
  TransmissionInfo mFiles[MAX_FILES];
  size_t mFileCount;

  bool push_(TransmissionInfo &fileToSend) {
    const bool result = mFileCount < capacity();
    if (result) {
      mFiles[mFileCount++].move(fileToSend);
    }
    return result;
  }

public:
  ZBatchOfFilesProvider() : mFileCount(0) {}

  const_iterator end() const override {return make_const_iterator(&mFiles[mFileCount]);}
  const_iterator begin() const override {return make_const_iterator(mFiles);}

  iterator end() override {return make_iterator(&mFiles[mFileCount]);}
  iterator begin() override {return make_iterator(mFiles);}

  size_t capacity() const {return MAX_FILES;}
  size_t size() const {return end() - begin();}

  bool push(const char *const filePath, const ZFileTransferOptions &options)
    {
      TransmissionInfo fileToSend(filePath, options);
      return push_(fileToSend);
    }

  void clear()
    {
      for(size_t i = 0; i < mFileCount; i++) {
        mFiles[i].clear();
      }
      mFileCount = 0;
    }
};

} // namespace ZModemNonBlocking {

#endif /* ZSENDER_ZFILEBATCHPROVIDER_H_ */

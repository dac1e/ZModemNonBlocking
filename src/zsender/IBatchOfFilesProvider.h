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

#ifndef ZCOMMON_IBATCHOFFILESPROVIDER_H_
#define ZCOMMON_IBATCHOFFILESPROVIDER_H_

#include "zutilities/DynamicByteArray.h"
#include "zcommon/ZFileTransferOptions.h"

namespace ZModemNonBlocking {

class IReadFileHandling;

class TransmissionInfo {
public:
  enum TRANSFER_RESULT {
    PENDING = 0, TRANSFERRED, SKIPPED
  };

  TransmissionInfo() : mTransferResult(PENDING) {}

  explicit TransmissionInfo(const char *const filePath) :
      mFilePath(filePath), mTransferResult(PENDING)
    {
    }

  explicit TransmissionInfo(const char *const filePath, const ZFileTransferOptions &options) :
      mFilePath(filePath), mFileTransferOptions(options), mTransferResult(PENDING)
    {
    }

  const ZFileTransferOptions& fileTransferOptions() const {return mFileTransferOptions;}
  const char* filePath() const {return mFilePath.toString();}

  void move(TransmissionInfo &other) {
    mFileTransferOptions = other.mFileTransferOptions;
    mFilePath.move(other.mFilePath);
  }

  void clear() {mFileTransferOptions.clear(); mFilePath.clear();}

  TRANSFER_RESULT getTransferResult() const
    {
      return mTransferResult;
    }

  void setTransferResult(const TRANSFER_RESULT transferResult)
    {
      mTransferResult = transferResult;
    }

  static const char* transferResultToString(const TRANSFER_RESULT transferResult);

  const char* getTransferResultAsString() const {
    return transferResultToString(mTransferResult);
  }

private:
  DynamicByteArray mFilePath;
  ZFileTransferOptions mFileTransferOptions;
  TRANSFER_RESULT mTransferResult;
};

class IBatchOfFilesProvider {
public:
  class iterator {
    friend class IBatchOfFilesProvider;
    TransmissionInfo* mElement;
    explicit iterator(TransmissionInfo* element) : mElement(element) {}

  public:
    iterator() : mElement(nullptr) {}
    void clear() {mElement = nullptr;}
    bool isNull() const {return mElement == nullptr;}

    bool operator==(const iterator& other) const {return mElement == other.mElement;}
    bool operator!=(const iterator& other) const {return mElement != other.mElement;}
    const size_t operator-(const iterator& other) const {return mElement - other.mElement;}
    TransmissionInfo* operator->() const {return mElement;}
    TransmissionInfo& operator*() const {return *mElement;}
    TransmissionInfo* operator++() {return ++mElement;}
    TransmissionInfo* operator++(int) {TransmissionInfo* result = mElement++; return result;}
  };

  virtual iterator begin() = 0;
  virtual iterator end() = 0;

  class const_iterator {
    friend class IBatchOfFilesProvider;
    const TransmissionInfo* mElement;
    explicit const_iterator(const TransmissionInfo* element) : mElement(element) {}

  public:
    const_iterator() : mElement(nullptr) {}
    const_iterator(const iterator& iterator) : mElement(iterator.mElement) {}
    void clear() {mElement = nullptr;}
    bool isNull() const {return mElement == nullptr;}

    bool operator==(const const_iterator& other) const {return mElement == other.mElement;}
    bool operator!=(const const_iterator& other) const {return mElement != other.mElement;}
    const size_t operator-(const const_iterator& other) const {return mElement - other.mElement;}
    const TransmissionInfo* operator->() const {return mElement;}
    const TransmissionInfo& operator*() const {return *mElement;}
    const TransmissionInfo* operator++() {return ++mElement;}
    const TransmissionInfo* operator++(int) {const TransmissionInfo* result = mElement++; return result;}
  };

  virtual const_iterator begin() const = 0;
  virtual const_iterator end() const = 0;

  size_t getRemainingBytesCount(const IReadFileHandling &readFileHandling, const_iterator iterator) const;
  size_t getRemainingFilesCount(const_iterator iterator) const;

  void resetTransferResults();

protected:
  const_iterator make_const_iterator(const TransmissionInfo *element) const
    {
      return const_iterator(element);
    }

  iterator make_iterator(TransmissionInfo *element)
    {
      return iterator(element);
    }
};

} // namespace ZModemNonBlocking



#endif /* ZCOMMON_IBATCHOFFILESPROVIDER_H_ */

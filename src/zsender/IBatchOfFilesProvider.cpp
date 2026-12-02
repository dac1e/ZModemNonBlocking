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

#include "IBatchOfFilesProvider.h"
#include "zfilesys/IFileHandling.h"

namespace ZModemNonBlocking {

static const char *const szTransferResult[] = {
    "PENDING", "TRANSFERRED", "SKIPPED" };

size_t IBatchOfFilesProvider::getRemainingBytesCount(const IReadFileHandling &readFileHandling,
  const_iterator iterator) const
  {
    size_t result = 0;
    while(iterator != end()) {
      result += readFileHandling.fileLength(iterator->filePath());
      ++iterator;
    }
    return result;
  }

size_t IBatchOfFilesProvider::getRemainingFilesCount(const_iterator iterator) const
  {
    return iterator.isNull() ?
        end() - begin() : end() - iterator;
  }

void IBatchOfFilesProvider::resetTransferResults()
  {
    iterator it = begin();
    while(it != end()) {
      it->setTransferResult(TransmissionInfo::PENDING);
      ++it;
    }
  }

const char* TransmissionInfo::transferResultToString(const TRANSFER_RESULT transferResult)
  {
    return szTransferResult[transferResult];
  }

}

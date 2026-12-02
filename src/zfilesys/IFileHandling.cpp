/*
 * IFileHandling.cpp
 *
 *  Created on: 06.11.2026
 *      Author: Wolfgang
 */

#include "IFileHandling.h"

namespace ZModemNonBlocking {

bool IWriteFileHandling::onTransferAborted(const file_handle_t fileHandle) const
  {
    return closeFile(fileHandle);
  }

bool IWriteFileHandling::onTransferComplete(const file_handle_t fileHandle) const
  {
    return closeFile(fileHandle);
  }

}

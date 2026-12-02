/*
 * endOfLine.h
 *
 *  Created on: 05.10.2026
 *      Author: Wolfgang
 */

#pragma once

#ifndef ZFILESYS_ENDOFLINE_H_
#define ZFILESYS_ENDOFLINE_H_

#include <stdint.h>
#include <stddef.h>

namespace ZModemNonBlocking {

enum class EOL_TYPE {
  // Either "\r\n\" (win) or "\n" (unix) or \r (mac os until version 9)
  WIN = 0, UNIX, OLD_MAC, COUNT
};

extern const uint8_t* findEolEnd(const uint8_t *const data, const size_t len, const uint8_t* const prefix, size_t& skippedEolCharsCnt);
extern bool endsWithWinEolFirstChar(const uint8_t *const data, size_t& len);
extern const uint8_t* eolTypeToString(EOL_TYPE eolType, size_t& len);
extern const char* eolTypeToString(EOL_TYPE eolType);
inline const uint8_t* boolToEolFirstChar(bool isEolFirstChar) {
  return isEolFirstChar ? reinterpret_cast<const uint8_t*>(eolTypeToString(EOL_TYPE::WIN)) : nullptr;
}

}

#endif /* ZFILESYS_ENDOFLINE_H_ */

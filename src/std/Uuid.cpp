/*
 * Copyright (c) 2026 Daniel Meszaros
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "std/Uuid.hpp"

ErrorType ERROR_UUID_STRING_TOO_SHORT = {"UUID string is too short"};
ErrorType ERROR_UUID_STRING_TOO_LONG = {"UUID string is too long"};
ErrorType ERROR_UUID_STRING_CHAR_OUT_OF_RANGE = {
    "UUID string contains out-of-range characters"};
ErrorType ERROR_UUID_STRING_INVALID_LAYOUT = {
    "UUID string has an invalid layout (check dashes)"};

Result<Uuid, Error> Uuid::fromString(Slice<char> s) noexcept {
  if (s.length < 36) {
    return Error(&ERROR_UUID_STRING_TOO_SHORT);
  }
  if (s.length > 36) {
    return Error(&ERROR_UUID_STRING_TOO_LONG);
  }

  /**
   * \brief Converts a hex digit to an integer. Returns 16 for invalid
   * characters.
   */
  constexpr auto N = [](char ch) -> u64 {
    if ('0' <= ch && ch <= '9') {
      return ch - '0';
    }

    if ('a' <= ch && ch <= 'f') {
      return (ch - 'a') + 10;
    }

    if ('A' <= ch && ch <= 'F') {
      return (ch - 'A') + 10;
    }

    return 16;
  };

  // Check the dashes
  if (s[8] != '-' || s[13] != '-' || s[18] != '-' || s[23] != '-') {
    return Error(&ERROR_UUID_STRING_INVALID_LAYOUT);
  }

  // Convert digits
  u64 h[32] = {
      N(s[0]),  N(s[1]),  N(s[2]),  N(s[3]),  N(s[4]),  N(s[5]),  N(s[6]),
      N(s[7]),  N(s[9]),  N(s[10]), N(s[11]), N(s[12]), N(s[14]), N(s[15]),
      N(s[16]), N(s[17]), N(s[19]), N(s[20]), N(s[21]), N(s[22]), N(s[24]),
      N(s[25]), N(s[26]), N(s[27]), N(s[28]), N(s[29]), N(s[30]), N(s[31]),
      N(s[32]), N(s[33]), N(s[34]), N(s[35]),
  };

  for (u64 e : h) {
    if (e == 16) {
      return Error(&ERROR_UUID_STRING_CHAR_OUT_OF_RANGE);
    }
  }

  return Uuid::fromHexDigits(h);
}

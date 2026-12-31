/*
 * Copyright (c) 2026 Daniel Meszaros
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include "./Check.h"
#include "./Error.h"
#include "./Result.hpp"
#include "./Slice.hpp"
#include "./Types.h"

extern ErrorType ERROR_UUID_STRING_TOO_SHORT;
extern ErrorType ERROR_UUID_STRING_TOO_LONG;
extern ErrorType ERROR_UUID_STRING_CHAR_OUT_OF_RANGE;
extern ErrorType ERROR_UUID_STRING_INVALID_LAYOUT;

struct Uuid {
  enum Variant : u8 {
    VARIANT_UNKNOWN,
    VARIANT_NCS,
    VARIANT_DCE,
    VARIANT_MS,
  };

  struct Version4 {};
  struct Version7 {};
  struct Version8 {};

  /**
   * \brief Octets stored in little-endian order
   */
  u8 value[16];

  constexpr Uuid() : Uuid(0, 0, 0, 0, 0) {}

  /**
   * \brief Construct a UUID from its 5 parts:
   * \param w32 time_low
   * \param w1 time_mid
   * \param w2 time_hi_and_version
   * \param w3 clock_seq_hi_and_reserved and clock_seq_low
   * \param w48 node (the top 16 bits are ignored)
   */
  constexpr Uuid(u32 w32, u16 w1, u16 w2, u16 w3, u64 w48)
      : value{
            static_cast<u8>((w48 >> 0) & 0xFFU),   //
            static_cast<u8>((w48 >> 8) & 0xFFU),   //
            static_cast<u8>((w48 >> 16) & 0xFFU),  //
            static_cast<u8>((w48 >> 24) & 0xFFU),  //
            static_cast<u8>((w48 >> 32) & 0xFFU),  //
            static_cast<u8>((w48 >> 40) & 0xFFU),  //
                                                   //
            static_cast<u8>((w3 >> 0) & 0xFFU),    //
            static_cast<u8>((w3 >> 8) & 0xFFU),    //
            //
            static_cast<u8>((w2 >> 0) & 0xFFU),  //
            static_cast<u8>((w2 >> 8) & 0xFFU),  //
            //
            static_cast<u8>((w1 >> 0) & 0xFFU),  //
            static_cast<u8>((w1 >> 8) & 0xFFU),  //
            //
            static_cast<u8>((w32 >> 0) & 0xFFU),   //
            static_cast<u8>((w32 >> 8) & 0xFFU),   //
            static_cast<u8>((w32 >> 16) & 0xFFU),  //
            static_cast<u8>((w32 >> 24) & 0xFFU),  //
        } {}

  constexpr Uuid(Version4, u64 randomA, u16 randomB, u64 randomC)
      : Uuid(
            /* w32: */ (randomA >> 16) & 0xFFFFFFFFU,
            /* w1: */ (randomA >> 0) & 0xFFFFU,
            /* w2: */ (0x4000) | ((randomB >> 0) & 0x0FFF),
            /* w3: */ (0x8000) | ((randomC >> 48) & 0x3FFF),
            /* w48: */ (randomC >> 0) & 0xFFFFFFFFFFFFULL) {}

  constexpr Uuid(Version7, u64 unixTimestampMs, u16 randomA, u64 randomB)
      : Uuid(
            /* w32: */ (unixTimestampMs >> 16) & 0xFFFFFFFFU,
            /* w1: */ (unixTimestampMs >> 0) & 0xFFFFU,
            /* w2: */ (0x7000) | ((randomA >> 0) & 0x0FFF),
            /* w3: */ (0x8000) | ((randomB >> 48) & 0x3FFF),
            /* w48: */ (randomB >> 0) & 0xFFFFFFFFFFFFULL) {}

  constexpr Uuid(Version8, u64 customA, u16 customB, u64 customC)
      : Uuid(
            /* w32: */ (customA >> 16) & 0xFFFFFFFFU,
            /* w1: */ (customA >> 0) & 0xFFFFU,
            /* w2: */ (0x8000) | ((customB >> 0) & 0x0FFF),
            /* w3: */ (0x8000) | ((customC >> 48) & 0x3FFF),
            /* w48: */ (customC >> 0) & 0xFFFFFFFFFFFFULL) {}

  operator MutSlice<u8>() noexcept { return sliceFrom(value); }
  operator Slice<u8>() const noexcept { return sliceFrom(value); }

  bool operator==(const Uuid &rhs) const noexcept {
    return sliceFrom(value) == sliceFrom(rhs.value);
  }

  /**
   * \brief Accesses the raw bytes of the UUID in the same order as they would
   * be shown in the hex-and-dash format.
   */
  u8 operator[](u32 i) const noexcept {
    DCHECK(i < 16);
    return value[15 - i];
  }

  constexpr u8 rawVariant() const noexcept { return (value[7] >> 4) & 0xFU; }
  constexpr Variant variant() const noexcept {
    u8 rv = rawVariant();
    if ((rv & 0b1000) == 0b0000) {
      return VARIANT_NCS;
    }

    if ((rv & 0b1100) == 0b1000) {
      return VARIANT_DCE;
    }

    if ((rv & 0b1110) == 0b1100) {
      return VARIANT_MS;
    }

    return VARIANT_UNKNOWN;
  }

  constexpr u8 version() const noexcept {
    DCHECK(variant() == VARIANT_DCE);
    return (value[9] >> 4) & 0xFU;
  }

  static constexpr Uuid fromHexDigits(const u64 h[32]) noexcept {
    u32 w32 = u32((h[0] << 28) | (h[1] << 24) | (h[2] << 20) | (h[3] << 16) |
                  (h[4] << 12) | (h[5] << 8) | (h[6] << 4) | (h[7] << 0));
    u16 w1 = u16((h[8] << 12) | (h[9] << 8) | (h[10] << 4) | (h[11] << 0));
    u16 w2 = u16((h[12] << 12) | (h[13] << 8) | (h[14] << 4) | (h[15] << 0));
    u16 w3 = u16((h[16] << 12) | (h[17] << 8) | (h[18] << 4) | (h[19] << 0));
    u64 w48 = (h[20] << 44) | (h[21] << 40) | (h[22] << 36) | (h[23] << 32) |
              (h[24] << 28) | (h[25] << 24) | (h[26] << 20) | (h[27] << 16) |
              (h[28] << 12) | (h[29] << 8) | (h[30] << 4) | (h[31] << 0);

    return Uuid(w32, w1, w2, w3, w48);
  }

  static Result<Uuid, Error> fromString(Slice<char> s) noexcept;
};

extern void uuid_string_too_short();
extern void uuid_string_too_long();
extern void uuid_character_out_of_range();
extern void uuid_invalid_layout_bad_dashes();

constexpr inline Uuid operator""_uuid(const char *s, size_t n) {
  if (n < 36) {
    uuid_string_too_short();
  }
  if (n > 36) {
    uuid_string_too_long();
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

    uuid_character_out_of_range();
    return 16;
  };

  // Check the dashes
  if (s[8] != '-' || s[13] != '-' || s[18] != '-' || s[23] != '-') {
    uuid_invalid_layout_bad_dashes();
  }

  // Convert digits
  u64 h[32] = {
      N(s[0]),  N(s[1]),  N(s[2]),  N(s[3]),  N(s[4]),  N(s[5]),  N(s[6]),
      N(s[7]),  N(s[9]),  N(s[10]), N(s[11]), N(s[12]), N(s[14]), N(s[15]),
      N(s[16]), N(s[17]), N(s[19]), N(s[20]), N(s[21]), N(s[22]), N(s[24]),
      N(s[25]), N(s[26]), N(s[27]), N(s[28]), N(s[29]), N(s[30]), N(s[31]),
      N(s[32]), N(s[33]), N(s[34]), N(s[35]),
  };

  return Uuid::fromHexDigits(h);
}

/*
 * Copyright (c) 2026 Daniel Meszaros
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include "std/Types.h"

/**
 * \brief Iterates over groups of set bits in a bitmask.
 */
struct SetBitGroupIterable {
  u32 mask;

  SetBitGroupIterable() : mask(0) {}
  SetBitGroupIterable(u32 mask) : mask(mask) {}

  struct Iterator {
    u32 mask;
    u32 offset;

    Range<u32> operator*() {
      if (mask == 0) {
        return {0, 0};
      }

      i32 numClear = countTrailingZeros(mask);
      mask = mask >> numClear;

      i32 numSet = countTrailingZeros(~mask);
      mask = mask >> numSet;

      Range<u32> ret = {offset + numClear, offset + numClear + numSet};
      offset += numClear + numSet;
      return ret;
    }

    Iterator &operator++() { return *this; }

    bool operator!=(const Iterator &other) const noexcept {
      return mask != other.mask || offset != other.offset;
    }
  };

  Iterator begin() {
    if (mask == 0) {
      return end();
    }

    return {mask, 0};
  }
  Iterator end() { return {0, u32(32 - countLeadingZeros(mask))}; }
};

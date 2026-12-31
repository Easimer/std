/*
 * Copyright (c) 2025 Daniel Meszaros
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#pragma once

#include <new>
#include <type_traits>
#include <utility>

#include "std/Check.h"

namespace impl {
using namespace std;

template <typename T>
constexpr bool isOptional = false;

template <typename T, typename E = void>
struct OptionalStorage {
  union {
    char dummy;
    T value;
  };

  bool present;

  ~OptionalStorage() {
    if (!present) {
      return;
    }

    value.~T();
  }

  OptionalStorage() : dummy(0), present(false) {}
  OptionalStorage(const T &other) : value(other), present(true) {}
  OptionalStorage(const OptionalStorage<T> &other)
      : value(), present(other.present) {
    if (other.present) {
      value = other.value;
    }
  }
  OptionalStorage(T &&other) : value(std::move(other)), present(true) {}

  constexpr OptionalStorage &operator=(const OptionalStorage<T> &other) {
    if (present) {
      value.~T();
      present = false;
    }

    if (other.present) {
      new (&value) T(other.value);
      present = true;
    }
    return *this;
  }

  constexpr OptionalStorage &operator=(OptionalStorage<T> &&other) noexcept {
    if (present) {
      value.~T();
      present = false;
    }

    if (other.present) {
      new (&value) T(std::move(other.value));
      present = true;
    }
    return *this;
  }
};

// Specialization for trivially destructible T's, so that Optional<T> is also
// trivially destructible
template <typename T>
struct OptionalStorage<T, enable_if_t<is_trivially_destructible_v<T>>> {
  union {
    char dummy;
    T value;
  };

  bool present;

  ~OptionalStorage() = default;

  constexpr OptionalStorage() : dummy(0), present(false) {}
  constexpr OptionalStorage(const T &other) : value(other), present(true) {}
  constexpr OptionalStorage(const OptionalStorage<T> &other)
      : value(other.value), present(other.present) {}
  constexpr OptionalStorage(T &&other)
      : value(std::move(other)), present(true) {}

  constexpr OptionalStorage &operator=(const OptionalStorage<T> &other) {
    if (other.present) {
      new (&value) T(other.value);
    }

    present = other.present;
    return *this;
  }

  constexpr OptionalStorage &operator=(OptionalStorage<T> &&other) noexcept {
    present = false;

    if (other.present) {
      new (&value) T(std::move(other.value));
      present = true;
    }
    return *this;
  }
};

}  // namespace impl

template <typename T>
struct Optional {
  impl::OptionalStorage<T> storage;

  ~Optional() = default;

  constexpr Optional() : storage() {}
  constexpr Optional(const T &other) : storage(other) {}
  constexpr Optional(const Optional<T> &other) : storage(other.storage) {}
  constexpr Optional(T &&other) : storage(std::move(other)) {}

  constexpr Optional<T> &operator=(const Optional<T> &other) {
    storage = other.storage;

    return *this;
  }

  constexpr Optional<T> &operator=(Optional<T> &&other) noexcept {
    storage = std::move(other.storage);
    other.reset();

    return *this;
  }

  constexpr bool hasValue() const noexcept { return storage.present; }
  constexpr explicit operator bool() const noexcept { return storage.present; }

  void reset() { storage = impl::OptionalStorage<T>(); }

  [[nodiscard]] constexpr T &value() & noexcept {
    CHECK(storage.present);
    return storage.value;
  }

  [[nodiscard]] constexpr T &&value() && noexcept {
    CHECK(storage.present);
    return std::move(storage.value);
  }

  [[nodiscard]] constexpr const T &value() const & noexcept {
    CHECK(storage.present);
    return storage.value;
  }

  [[nodiscard]] constexpr const T &&value() const && noexcept {
    CHECK(storage.present);
    return std::move(storage.value);
  }

  [[nodiscard]] constexpr T valueOr(T fallback) const noexcept {
    if (!storage.present) {
      return fallback;
    }

    return storage.value;
  }

  template <typename F>
  [[nodiscard]] constexpr T valueOrElse(F &&func) const {
    if (!storage.present) {
      return func();
    }

    return storage.value;
  }

  template <typename F>
  [[nodiscard]] constexpr auto map(F &&func) const
      -> Optional<std::invoke_result_t<F, const T &>> {
    using R = std::invoke_result_t<F, const T &>;
    if (storage.present) {
      return Optional<R>(func(storage.value));
    }

    return {};
  }

  /**
   * \brief Replaces the current value with `desired` if either the Optional is
   * empty or if the provided function returns true. 
   * \param desired Next value
   * \param condition A function, `(const T& current, const T& next) -> bool`
   * \returns Whether the desired value was stored into the Optional
   */
  template <typename C>
  bool compareReplace(const T &desired, C &&condition) {
    if (!hasValue() || condition(value(), desired)) {
      *this = desired;
      return true;
    }

    return false;
  }

  [[nodiscard]] constexpr auto flatten() const {
    if constexpr (impl::isOptional<T>) {
      if (!storage.present) {
        return T{};
      }
      return storage.value;
    } else {
      return *this;
    }
  }

  constexpr T *operator->() noexcept { return &value(); }
  constexpr T &operator*() & noexcept { return value(); }
  constexpr T &&operator*() && noexcept { return std::move(value()); }
  constexpr const T *operator->() const noexcept { return &value(); }
  constexpr const T &operator*() const & noexcept { return value(); }
  constexpr const T &&operator*() const && noexcept {
    return std::move(value());
  }
};

namespace impl {
template <typename T>
constexpr bool isOptional<Optional<T>> = true;
}  // namespace impl

// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include "sculk/reflection/fixed_number.hpp"
#include <limits>

namespace sculk::reflection {

// Wrapper conversions intentionally preserve the underlying value's implicit conversions.
// NOLINTBEGIN(google-explicit-constructor)
template <typename T, fixed_number<T> Min = std::numeric_limits<T>::lowest(), fixed_number<T> Max = std::numeric_limits<T>::max()>
    requires std::is_arithmetic_v<T>
class ranged {
    static_assert(*Min <= *Max, "Min must be less than Max");

    T storage_;

public:
    [[nodiscard]] constexpr ranged() noexcept = default;

    [[nodiscard]] constexpr ranged(T val) noexcept : storage_(val) { fix_range(); }

    constexpr ranged& operator=(T value) noexcept {
        storage_ = value;
        fix_range();
        return *this;
    }

    [[nodiscard]] constexpr T&       storage() noexcept { return storage_; }
    [[nodiscard]] constexpr const T& storage() const noexcept { return storage_; }

    [[nodiscard]] constexpr T&       operator*() noexcept { return storage_; }
    [[nodiscard]] constexpr const T& operator*() const noexcept { return storage_; }

    [[nodiscard]] constexpr T*       operator->() noexcept { return &storage_; }
    [[nodiscard]] constexpr T const* operator->() const noexcept { return &storage_; }

    [[nodiscard]] constexpr operator const T&() const noexcept { return storage_; }
    [[nodiscard]] constexpr operator T&() noexcept { return storage_; }

    constexpr void fix_range() noexcept { storage_ = std::clamp(storage_, *Min, *Max); }

    friend std::ostream& operator<<(std::ostream& os, const ranged& num) { return os << num.storage(); }
};
// NOLINTEND(google-explicit-constructor)

} // namespace sculk::reflection

template <typename T, sculk::reflection::fixed_number<T> Min, sculk::reflection::fixed_number<T> Max>
struct std::formatter<sculk::reflection::ranged<T, Min, Max>> : std::formatter<T> {
    template <typename FormatContext>
    auto format(const sculk::reflection::ranged<T, Min, Max>& num, FormatContext& ctx) const {
        return formatter<T>::format(num.storage(), ctx);
    }
};

#if __has_include(<fmt/format.h>)
#include <fmt/format.h>
template <typename T, sculk::reflection::fixed_number<T> Min, sculk::reflection::fixed_number<T> Max>
struct fmt::formatter<sculk::reflection::ranged<T, Min, Max>> : fmt::formatter<T> {
    template <typename FormatContext>
    auto format(const sculk::reflection::ranged<T, Min, Max>& num, FormatContext& ctx) const {
        return formatter<T>::format(num.storage(), ctx);
    }
};
#endif
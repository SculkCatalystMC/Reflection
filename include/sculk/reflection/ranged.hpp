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
/**
 * @brief Wrap an arithmetic value with inclusive bounds.
 * @tparam T Arithmetic value type.
 * @tparam Min Inclusive lower bound.
 * @tparam Max Inclusive upper bound.
 * @note Construction from a value and assignment clamp it. Mutations through
 * references or pointers bypass clamping; call fix_range() afterward.
 */
template <typename T, fixed_number<T> Min = std::numeric_limits<T>::lowest(), fixed_number<T> Max = std::numeric_limits<T>::max()>
    requires std::is_arithmetic_v<T>
class ranged {
    static_assert(*Min <= *Max, "Min must be less than Max");

    T storage_;

public:
    /// @brief Default-construct the stored value without explicitly clamping it.
    [[nodiscard]] constexpr ranged() noexcept = default;

    /// @brief Construct and clamp the value to the inclusive bounds.
    /// @param val Initial value.
    [[nodiscard]] constexpr ranged(T val) noexcept : storage_(val) { fix_range(); }

    /// @brief Assign and clamp a value to the inclusive bounds.
    /// @param value New value.
    /// @return This wrapper.
    constexpr ranged& operator=(T value) noexcept {
        storage_ = value;
        fix_range();
        return *this;
    }

    /// @return Mutable reference; direct changes are not clamped.
    [[nodiscard]] constexpr T& storage() noexcept { return storage_; }
    /// @return Const reference to the stored value.
    [[nodiscard]] constexpr const T& storage() const noexcept { return storage_; }

    /// @return Mutable reference; direct changes are not clamped.
    [[nodiscard]] constexpr T& operator*() noexcept { return storage_; }
    /// @return Const reference to the stored value.
    [[nodiscard]] constexpr const T& operator*() const noexcept { return storage_; }

    /// @return Pointer to the value; direct changes are not clamped.
    [[nodiscard]] constexpr T* operator->() noexcept { return &storage_; }
    /// @return Pointer to the const stored value.
    [[nodiscard]] constexpr T const* operator->() const noexcept { return &storage_; }

    /// @return Const reference to the stored value.
    [[nodiscard]] constexpr operator const T&() const noexcept { return storage_; }
    /// @return Mutable reference; direct changes are not clamped.
    [[nodiscard]] constexpr operator T&() noexcept { return storage_; }

    /// @brief Clamp the current value to the inclusive bounds.
    constexpr void fix_range() noexcept { storage_ = std::clamp(storage_, *Min, *Max); }

    /// @brief Write the stored value to a stream.
    /// @param os Destination stream.
    /// @param num Wrapper to print.
    /// @return The destination stream.
    friend std::ostream& operator<<(std::ostream& os, const ranged& num) { return os << num.storage(); }
};
// NOLINTEND(google-explicit-constructor)

} // namespace sculk::reflection

template <typename T, sculk::reflection::fixed_number<T> Min, sculk::reflection::fixed_number<T> Max>
// NOLINTNEXTLINE(cert-dcl58-cpp) -- formatter specialization for a program-defined type.
struct std::formatter<sculk::reflection::ranged<T, Min, Max>> : std::formatter<T> {
    /// @brief Format the stored value using the underlying type's formatter.
    /// @param num Wrapper to format.
    /// @param ctx Output format context.
    /// @return The resulting output iterator.
    template <typename FormatContext>
    auto format(const sculk::reflection::ranged<T, Min, Max>& num, FormatContext& ctx) const {
        return formatter<T>::format(num.storage(), ctx);
    }
};

#if __has_include(<fmt/format.h>)
#include <fmt/format.h>
template <typename T, sculk::reflection::fixed_number<T> Min, sculk::reflection::fixed_number<T> Max>
struct fmt::formatter<sculk::reflection::ranged<T, Min, Max>> : fmt::formatter<T> {
    /// @brief Format the stored value using the underlying fmt formatter.
    /// @param num Wrapper to format.
    /// @param ctx Output format context.
    /// @return The resulting output iterator.
    template <typename FormatContext>
    auto format(const sculk::reflection::ranged<T, Min, Max>& num, FormatContext& ctx) const {
        return formatter<T>::format(num.storage(), ctx);
    }
};
#endif
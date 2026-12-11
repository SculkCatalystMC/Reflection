// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include <algorithm>
#include <cstdint>
#include <format>
#include <type_traits>

namespace sculk::reflection {

// Implicit conversions allow numeric non-type template arguments.
// NOLINTBEGIN(google-explicit-constructor)
/// @brief Arithmetic wrapper usable as a compile-time template argument.
/// @tparam T Stored arithmetic type.
template <typename T>
    requires std::is_arithmetic_v<T>
struct fixed_number {
    /// @brief Default-construct the stored number.
    [[nodiscard]] consteval fixed_number() noexcept = default;
    /// @brief Construct from a number at compile time.
    /// @param num Initial number.
    [[nodiscard]] consteval fixed_number(T num) noexcept : storage_(num) {}

    /// @brief Convert an arithmetic value to T at compile time.
    /// @tparam U Source arithmetic type.
    /// @param num Source number.
    template <typename U>
        requires std::is_arithmetic_v<U>
    [[nodiscard]] consteval fixed_number(U num) noexcept : storage_(static_cast<T>(num)) {}

    /// @return A copy of the stored number.
    [[nodiscard]] constexpr operator T() const noexcept { return storage_; }
    /// @return Const reference to the stored number.
    [[nodiscard]] constexpr operator const T&() const noexcept { return storage_; }
    /// @return Mutable reference to the stored number.
    [[nodiscard]] constexpr operator T&() noexcept { return storage_; }

    /// @return Mutable reference to the stored number.
    [[nodiscard]] constexpr T& operator*() noexcept { return storage_; }
    /// @return Const reference to the stored number.
    [[nodiscard]] constexpr const T& operator*() const noexcept { return storage_; }

    /// @return Pointer to the stored number.
    [[nodiscard]] constexpr T* operator->() noexcept { return &storage_; }
    /// @return Pointer to the const stored number.
    [[nodiscard]] constexpr T const* operator->() const noexcept { return &storage_; }

    /// @brief Write the stored number to a stream.
    /// @param os Destination stream.
    /// @param num Number to print.
    /// @return The destination stream.
    friend std::ostream& operator<<(std::ostream& os, const fixed_number& num) { return os << num.storage_; }

    T storage_;
};
// NOLINTEND(google-explicit-constructor)

} // namespace sculk::reflection

template <typename T>
// NOLINTNEXTLINE(cert-dcl58-cpp) -- formatter specialization for a program-defined type.
struct std::formatter<sculk::reflection::fixed_number<T>> : std::formatter<T> {
    /// @brief Format the stored number using its standard formatter.
    /// @param num Number to format.
    /// @param ctx Output format context.
    /// @return The resulting output iterator.
    template <typename FormatContext>
    auto format(const sculk::reflection::fixed_number<T>& num, FormatContext& ctx) const {
        return formatter<T>::format(num.storage_, ctx);
    }
};

#if __has_include(<fmt/format.h>)
#include <fmt/format.h>
template <typename T>
struct fmt::formatter<sculk::reflection::fixed_number<T>> : fmt::formatter<T> {
    /// @brief Format the stored number using its fmt formatter.
    /// @param num Number to format.
    /// @param ctx Output format context.
    /// @return The resulting output iterator.
    template <typename FormatContext>
    auto format(const sculk::reflection::fixed_number<T>& num, FormatContext& ctx) const {
        return formatter<T>::format(num.storage_, ctx);
    }
};
#endif
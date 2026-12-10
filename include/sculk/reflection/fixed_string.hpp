// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <string>
#include <string_view>

namespace sculk::reflection {

// Implicit construction allows string literals as non-type template arguments.
// NOLINTBEGIN(google-explicit-constructor)
template <size_t N>
struct fixed_string {
    [[nodiscard]] consteval fixed_string() = default;
    [[nodiscard]] consteval fixed_string(std::string_view str) {
        if (str.size() != N) { std::abort(); }
        std::copy_n(str.data(), N, buffer_.data());
    }
    [[nodiscard]] consteval fixed_string(char const* str) { std::copy_n(str, N, buffer_.data()); }

    [[nodiscard]] constexpr operator const char*() const noexcept { return buffer_.data(); }
    [[nodiscard]] constexpr operator std::string_view() const noexcept { return view(); }
    [[nodiscard]] constexpr operator std::string() const { return str(); }

    [[nodiscard]] constexpr const char*      c_str() const noexcept { return buffer_.data(); }
    [[nodiscard]] constexpr std::string_view view() const noexcept { return {buffer_.data(), N}; }
    [[nodiscard]] constexpr std::string      str() const { return std::string(view()); }
    [[nodiscard]] constexpr size_t           size() const noexcept { return N; }
    [[nodiscard]] constexpr bool             empty() const noexcept { return N == 0; }

    [[nodiscard]] constexpr const char& operator[](size_t index) const noexcept { return buffer_[index]; }
    [[nodiscard]] constexpr char&       operator[](size_t index) noexcept { return buffer_[index]; }

    template <size_t Y>
    consteval auto operator+(const fixed_string<Y>& other) {
        fixed_string<N + Y> result{};
        std::copy_n(buffer_.data(), N, result.buffer_.data());
        std::copy_n(other.buffer_.data(), Y, N + result.buffer_.data());
        return result;
    }

    friend std::ostream& operator<<(std::ostream& os, const fixed_string& str) { return os << str.view(); }

    std::array<char, N + 1> buffer_{};
};
// NOLINTEND(google-explicit-constructor)

template <size_t N>
fixed_string(char const (&)[N]) -> fixed_string<N - 1>;

} // namespace sculk::reflection

template <size_t N>
struct std::formatter<sculk::reflection::fixed_string<N>> : std::formatter<std::string_view> {
    template <typename FormatContext>
    auto format(const sculk::reflection::fixed_string<N>& str, FormatContext& ctx) const {
        return formatter<std::string_view>::format(str.view(), ctx);
    }
};

#if __has_include(<fmt/format.h>)
#include <fmt/format.h>
template <size_t N>
struct fmt::formatter<sculk::reflection::fixed_string<N>> : fmt::formatter<std::string_view> {
    template <typename FormatContext>
    auto format(const sculk::reflection::fixed_string<N>& str, FormatContext& ctx) const {
        return formatter<std::string_view>::format(str.view(), ctx);
    }
};
#endif
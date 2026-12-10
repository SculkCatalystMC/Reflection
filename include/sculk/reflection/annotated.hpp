// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include "sculk/reflection/fixed_string.hpp"
#include <format>
#include <vector>

namespace sculk::reflection {

// Wrapper conversions intentionally preserve the underlying value's implicit conversions.
// NOLINTBEGIN(google-explicit-constructor)
template <typename T, fixed_string... Comments>
class annotated {
public:
    using value_type = T;

    [[nodiscard]] constexpr annotated() = default;

    template <typename U>
        requires(std::convertible_to<U, T>)
    [[nodiscard]] constexpr annotated(U&& value) : storage_(static_cast<T>(std::forward<U>(value))) {}

    template <typename U>
        requires(!std::convertible_to<U, T> && std::is_constructible_v<T, U>)
    [[nodiscard]] constexpr annotated(U&& value) : storage_(std::forward<U>(value)) {}

    template <size_t N>
        requires(std::is_same_v<T, std::string>)
    [[nodiscard]] constexpr annotated(const char (&str)[N]) : storage_(std::string(str)) {}

    template <typename U>
        requires std::is_constructible_v<T, std::initializer_list<U>>
    [[nodiscard]] constexpr annotated(std::initializer_list<U> init) : storage_(init) {}

    constexpr annotated(T&& value) : storage_(std::move(value)) {}

    constexpr annotated(const T& value) : storage_(value) {}

    constexpr annotated& operator=(const T& value) {
        storage_ = value;
        return *this;
    }

    constexpr annotated& operator=(T&& value) {
        storage_ = std::move(value);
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

    template <typename U>
        requires(std::convertible_to<T, U> && !std::is_same_v<T, U>)
    [[nodiscard]] constexpr operator U() const noexcept(noexcept(static_cast<U>(storage_))) {
        return static_cast<U>(storage_);
    }

    template <typename U>
        requires(std::is_same_v<T, U>)
    [[nodiscard]] constexpr operator const U&() const noexcept {
        return storage_;
    }

    template <typename U>
        requires(std::is_same_v<T, U>)
    [[nodiscard]] constexpr operator U&() noexcept {
        return storage_;
    }

    [[nodiscard]] constexpr bool has_comments() const noexcept { return !comments_.empty(); }

    [[nodiscard]] constexpr std::vector<std::string>&       get_comments() noexcept { return comments_; }
    [[nodiscard]] constexpr const std::vector<std::string>& get_comments() const noexcept { return comments_; }

    constexpr void add_comment(std::string_view comment) { comments_.emplace_back(comment); }

    constexpr void set_comments(const std::vector<std::string>& comments) { comments_ = comments; }

    constexpr void set_comment(size_t index, std::string_view newComment) {
        if (index < comments_.size()) { comments_[index] = newComment; }
    }

    constexpr void remove_comment(size_t index) {
        if (index < comments_.size()) { comments_.erase(comments_.begin() + static_cast<std::vector<std::string>::difference_type>(index)); }
    }

    constexpr void clear_comments() { comments_.clear(); }

    friend std::ostream& operator<<(std::ostream& os, const annotated& annotated) { return os << annotated.storage(); }

private:
    T                        storage_;
    std::vector<std::string> comments_{Comments.str()...};
};
// NOLINTEND(google-explicit-constructor)

} // namespace sculk::reflection

template <typename T, sculk::reflection::fixed_string... Comments>
struct std::formatter<sculk::reflection::annotated<T, Comments...>> : std::formatter<T> {
    template <typename FormatContext>
    auto format(const sculk::reflection::annotated<T, Comments...>& annotated, FormatContext& ctx) const {
        return formatter<T>::format(annotated.storage(), ctx);
    }
};

#if __has_include(<fmt/format.h>)
#include <fmt/format.h>
template <typename T, sculk::reflection::fixed_string... Comments>
struct fmt::formatter<sculk::reflection::annotated<T, Comments...>> : fmt::formatter<T> {
    template <typename FormatContext>
    auto format(const sculk::reflection::annotated<T, Comments...>& annotated, FormatContext& ctx) const {
        return formatter<T>::format(annotated.storage(), ctx);
    }
};
#endif
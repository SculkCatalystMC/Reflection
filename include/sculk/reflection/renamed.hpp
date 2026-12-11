// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include "sculk/reflection/fixed_string.hpp"

namespace sculk::reflection {

// Wrapper conversions intentionally preserve the underlying value's implicit conversions.
// NOLINTBEGIN(google-explicit-constructor)
/**
 * @brief Wrap a value with a compile-time serialized field name.
 * @tparam T Stored value type.
 * @tparam AliasName Name used instead of the aggregate field name.
 */
template <typename T, fixed_string AliasName>
class renamed {
public:
    using value_type = T;

    /// @brief Default-construct the stored value.
    [[nodiscard]] constexpr renamed() = default;

    /// @brief Construct from a value implicitly convertible to T.
    /// @param value Source value.
    template <typename U>
        requires(std::convertible_to<U, T>)
    [[nodiscard]] constexpr renamed(U&& value) : storage_(static_cast<T>(std::forward<U>(value))) {}

    /// @brief Construct T from a compatible non-convertible source.
    /// @param value Source value.
    template <typename U>
        requires(!std::convertible_to<U, T> && std::is_constructible_v<T, U>)
    [[nodiscard]] constexpr renamed(U&& value) : storage_(std::forward<U>(value)) {}

    /// @brief Construct a stored string from a null-terminated character array.
    /// @param str Source string.
    template <size_t N>
        requires(std::is_same_v<T, std::string>)
    [[nodiscard]] constexpr renamed(const char (&str)[N]) : storage_(std::string(str)) {}

    /// @brief Construct the stored value from an initializer list.
    /// @param init Initializer elements.
    template <typename U>
        requires std::is_constructible_v<T, std::initializer_list<U>>
    [[nodiscard]] constexpr renamed(std::initializer_list<U> init) : storage_(init) {}

    /// @brief Move a value into the wrapper.
    /// @param value Source value.
    constexpr renamed(T&& value) : storage_(std::move(value)) {}

    /// @brief Copy a value into the wrapper.
    /// @param value Source value.
    constexpr renamed(const T& value) : storage_(value) {}

    /// @brief Copy-assign the stored value.
    /// @param value New value.
    /// @return This wrapper.
    constexpr renamed& operator=(const T& value) {
        storage_ = value;
        return *this;
    }

    /// @brief Move-assign the stored value.
    /// @param value New value.
    /// @return This wrapper.
    constexpr renamed& operator=(T&& value) {
        storage_ = std::move(value);
        return *this;
    }

    /// @return Mutable reference to the stored value.
    [[nodiscard]] constexpr T& storage() noexcept { return storage_; }
    /// @return Const reference to the stored value.
    [[nodiscard]] constexpr const T& storage() const noexcept { return storage_; }

    /// @return Mutable reference to the stored value.
    [[nodiscard]] constexpr T& operator*() noexcept { return storage_; }
    /// @return Const reference to the stored value.
    [[nodiscard]] constexpr const T& operator*() const noexcept { return storage_; }

    /// @return Pointer to the stored value.
    [[nodiscard]] constexpr T* operator->() noexcept { return &storage_; }
    /// @return Pointer to the const stored value.
    [[nodiscard]] constexpr T const* operator->() const noexcept { return &storage_; }

    /// @return Const reference to the stored value.
    [[nodiscard]] constexpr operator const T&() const noexcept { return storage_; }
    /// @return Mutable reference to the stored value.
    [[nodiscard]] constexpr operator T&() noexcept { return storage_; }

    /// @brief Convert the stored value to a distinct compatible type.
    /// @tparam U Destination type.
    /// @return Converted value; exceptions from the conversion propagate.
    template <typename U>
        requires(std::convertible_to<T, U> && !std::is_same_v<T, U>)
    [[nodiscard]] constexpr operator U() const noexcept(noexcept(static_cast<U>(storage_))) {
        return static_cast<U>(storage_);
    }

    /// @brief Convert to a const reference to the stored type.
    /// @tparam U Stored type.
    /// @return Const reference to the stored value.
    template <typename U>
        requires(std::is_same_v<T, U> && std::is_nothrow_convertible_v<T, U>)
    [[nodiscard]] constexpr operator const U&() const {
        return storage_;
    }

    /// @brief Convert to a mutable reference to the stored type.
    /// @tparam U Stored type.
    /// @return Mutable reference to the stored value.
    template <typename U>
        requires(std::is_same_v<T, U> && std::is_nothrow_convertible_v<T, U>)
    [[nodiscard]] constexpr operator U&() {
        return storage_;
    }

    /// @brief Write the stored value to a stream.
    /// @param os Destination stream.
    /// @param rename Wrapper to print.
    /// @return The destination stream.
    friend std::ostream& operator<<(std::ostream& os, const renamed& rename) { return os << rename.storage(); }

public:
    /// @return An owning copy of the serialized field name.
    static constexpr std::string name() { return AliasName.str(); }
    /// @return A view of the compile-time serialized field name.
    static constexpr std::string_view view() { return AliasName.view(); }

private:
    T storage_;
};
// NOLINTEND(google-explicit-constructor)

} // namespace sculk::reflection

template <typename T, size_t N, sculk::reflection::fixed_string<N> AliasName>
// NOLINTNEXTLINE(cert-dcl58-cpp) -- formatter specialization for a program-defined type.
struct std::formatter<sculk::reflection::renamed<T, AliasName>> : std::formatter<T> {
    /// @brief Format the stored value using the underlying type's formatter.
    /// @param str Wrapper to format.
    /// @param ctx Output format context.
    /// @return The resulting output iterator.
    template <typename FormatContext>
    auto format(const sculk::reflection::renamed<T, AliasName>& str, FormatContext& ctx) const {
        return formatter<T>::format(str.storage(), ctx);
    }
};

#if __has_include(<fmt/format.h>)
#include <fmt/format.h>
template <typename T, sculk::reflection::fixed_string AliasName>
struct fmt::formatter<sculk::reflection::renamed<T, AliasName>> : fmt::formatter<T> {
    /// @brief Format the stored value using the underlying fmt formatter.
    /// @param str Wrapper to format.
    /// @param ctx Output format context.
    /// @return The resulting output iterator.
    template <typename FormatContext>
    auto format(const sculk::reflection::renamed<T, AliasName>& str, FormatContext& ctx) const {
        return formatter<T>::format(str.storage(), ctx);
    }
};
#endif
// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include "sculk/reflection/jsonc/detail/jsonc_header.hpp"
#include "sculk/reflection/utils/string_utils.hpp"
#include <charconv>
#include <format>
#include <optional>
#include <string>

namespace sculk::reflection::jsonc {

/**
 * @brief Customization point for JSONC conversions.
 * @tparam T User-defined type to convert.
 * @note Specializations provide matching to_ and from_ functions for one
 * supported JSONC category: boolean, signed, unsigned, float, string, object,
 * array or any_number. The from_* function returns an optional value.
 */
template <typename T>
struct serializer {};

template <>
struct serializer<bool> {
    /// @brief Format a boolean as "true" or "false".
    /// @param t Boolean value.
    /// @return Its lowercase textual representation.
    static std::string to_string(bool t) { return t ? "true" : "false"; }
    /// @brief Parse a lowercase boolean string.
    /// @param s Text to parse.
    /// @return The boolean, or std::nullopt for any other text.
    static std::optional<bool> from_string(std::string_view s) {
        if (s == "true") { return true; }
        if (s == "false") { return false; }
        return std::nullopt;
    }
};

template <>
struct serializer<std::int8_t> {
    /// @brief Format an integer as decimal text.
    /// @param t Value to format.
    /// @return Decimal representation.
    static std::string to_string(std::int8_t t) { return std::format("{}", t); }
    /// @brief Parse a complete signed integer string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on invalid or out-of-range input.
    static std::optional<std::int8_t> from_string(std::string_view s) { return string_utils::str_to_num<std::int8_t>(s); }
};

template <>
struct serializer<std::uint8_t> {
    /// @brief Format an integer as decimal text.
    /// @param t Value to format.
    /// @return Decimal representation.
    static std::string to_string(std::uint8_t t) { return std::format("{}", t); }
    /// @brief Parse a complete unsigned integer string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on invalid or out-of-range input.
    static std::optional<std::uint8_t> from_string(std::string_view s) { return string_utils::str_to_num<std::uint8_t>(s); }
};

template <>
struct serializer<std::int16_t> {
    /// @brief Format an integer as decimal text.
    /// @param t Value to format.
    /// @return Decimal representation.
    static std::string to_string(std::int16_t t) { return std::format("{}", t); }
    /// @brief Parse a complete signed integer string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on invalid or out-of-range input.
    static std::optional<std::int16_t> from_string(std::string_view s) { return string_utils::str_to_num<std::int16_t>(s); }
};

template <>
struct serializer<std::uint16_t> {
    /// @brief Format an integer as decimal text.
    /// @param t Value to format.
    /// @return Decimal representation.
    static std::string to_string(std::uint16_t t) { return std::format("{}", t); }
    /// @brief Parse a complete unsigned integer string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on invalid or out-of-range input.
    static std::optional<std::uint16_t> from_string(std::string_view s) { return string_utils::str_to_num<std::uint16_t>(s); }
};

template <>
struct serializer<std::int32_t> {
    /// @brief Format an integer as decimal text.
    /// @param t Value to format.
    /// @return Decimal representation.
    static std::string to_string(std::int32_t t) { return std::format("{}", t); }
    /// @brief Parse a complete signed integer string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on invalid or out-of-range input.
    static std::optional<std::int32_t> from_string(std::string_view s) { return string_utils::str_to_num<std::int32_t>(s); }
};

template <>
struct serializer<std::uint32_t> {
    /// @brief Format an integer as decimal text.
    /// @param t Value to format.
    /// @return Decimal representation.
    static std::string to_string(std::uint32_t t) { return std::format("{}", t); }
    /// @brief Parse a complete unsigned integer string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on invalid or out-of-range input.
    static std::optional<std::uint32_t> from_string(std::string_view s) { return string_utils::str_to_num<std::uint32_t>(s); }
};

template <>
struct serializer<std::int64_t> {
    /// @brief Format an integer as decimal text.
    /// @param t Value to format.
    /// @return Decimal representation.
    static std::string to_string(std::int64_t t) { return std::format("{}", t); }
    /// @brief Parse a complete signed integer string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on invalid or out-of-range input.
    static std::optional<std::int64_t> from_string(std::string_view s) { return string_utils::str_to_num<std::int64_t>(s); }
};

template <>
struct serializer<std::uint64_t> {
    /// @brief Format an integer as decimal text.
    /// @param t Value to format.
    /// @return Decimal representation.
    static std::string to_string(std::uint64_t t) { return std::format("{}", t); }
    /// @brief Parse a complete unsigned integer string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on invalid or out-of-range input.
    static std::optional<std::uint64_t> from_string(std::string_view s) { return string_utils::str_to_num<std::uint64_t>(s); }
};

template <>
struct serializer<float> {
    /// @brief Format a floating-point value as text.
    /// @param t Value to format.
    /// @return Textual representation.
    static std::string to_string(float t) { return std::format("{}", t); }
    /// @brief Parse a complete floating-point string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on a reported conversion or range error.
    /// @note Uses str_to_num, including its platform-specific floating-point behavior.
    static std::optional<float> from_string(std::string_view s) { return string_utils::str_to_num<float>(s); }
};

template <>
struct serializer<double> {
    /// @brief Format a floating-point value as text.
    /// @param t Value to format.
    /// @return Textual representation.
    static std::string to_string(double t) { return std::format("{}", t); }
    /// @brief Parse a complete floating-point string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on a reported conversion or range error.
    /// @note Uses str_to_num, including its platform-specific floating-point behavior.
    static std::optional<double> from_string(std::string_view s) { return string_utils::str_to_num<double>(s); }
};

template <>
struct serializer<long double> {
    /// @brief Format a floating-point value as text.
    /// @param t Value to format.
    /// @return Textual representation.
    static std::string to_string(long double t) { return std::format("{}", t); }
    /// @brief Parse a complete floating-point string.
    /// @param s Input text.
    /// @return The value, or std::nullopt on a reported conversion or range error.
    /// @note Uses str_to_num, including its platform-specific floating-point behavior.
    static std::optional<long double> from_string(std::string_view s) { return string_utils::str_to_num<long double>(s); }
};

} // namespace sculk::reflection::jsonc
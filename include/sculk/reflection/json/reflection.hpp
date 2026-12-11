// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include "sculk/reflection/json/detail/deserialization.hpp"
#include "sculk/reflection/json/detail/options.hpp"
#include "sculk/reflection/json/detail/serialization.hpp"
#include "sculk/reflection/utils/file_utils.hpp"

#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

namespace sculk::reflection::json {

/**
 * @brief Deserialize a complete strict JSON document into an existing value.
 * @tparam T Supported reflected or container type.
 * @param value Destination; it may be partially modified on failure. Existing
 * vector elements are reused and omitted fields retain their previous values.
 * @param input Complete UTF-8 JSON text.
 * @return Success, or a diagnostic for invalid input or conversion failure.
 * @note Unknown object fields, trailing content, invalid UTF-8 and non-finite
 * numbers are rejected. Allocation exceptions propagate.
 */
template <typename T>
[[nodiscard]] std::expected<void, std::string> deserialize(T& value, std::string_view input) {
    decltype(auto) adapted = detail::adapt(value);
    if (auto error = glz::read<detail::json_options>(adapted, input)) return std::unexpected(glz::format_error(error, input));
    return {};
}

/**
 * @brief Parse a complete strict JSON document into a new value.
 * @tparam T Default-constructible supported type.
 * @param input Complete UTF-8 JSON text.
 * @return The parsed value, or a diagnostic on failure.
 * @see deserialize
 */
template <typename T>
[[nodiscard]] std::expected<T, std::string> parse(std::string_view input) {
    T value{};
    if (auto result = deserialize(value, input); !result) return std::unexpected(std::move(result.error()));
    return value;
}

/**
 * @brief Serialize a value into a reusable string buffer.
 * @tparam SortKeys Sort object keys recursively by unescaped UTF-8 bytes when
 * true. Otherwise aggregate declaration and map iteration order are used.
 * @tparam T Supported reflected or container type.
 * @param value Value to serialize.
 * @param output Destination buffer, which may be modified on failure.
 * @return Success, or a diagnostic for invalid UTF-8 or an unsupported value.
 * @note Array order is unchanged. Sorted maps require temporary storage; this
 * option does not produce canonical JSON. Allocation exceptions propagate.
 */
template <bool SortKeys = false, typename T>
[[nodiscard]] std::expected<void, std::string> serialize(const T& value, std::string& output) {
    decltype(auto) adapted = detail::adapt(value);
    if (auto error = glz::write<detail::json_write_options<SortKeys>>(adapted, output)) return std::unexpected(glz::format_error(error));
    if (!glz::validate_utf8(output.data(), output.size())) return std::unexpected("JSON output contains invalid UTF-8");
    return {};
}

/**
 * @brief Serialize a value to a new UTF-8 JSON string.
 * @tparam SortKeys Whether to sort object keys recursively.
 * @tparam T Supported reflected or container type.
 * @param value Value to serialize.
 * @return The JSON text, or a diagnostic on failure.
 * @see serialize(const T&, std::string&)
 */
template <bool SortKeys = false, typename T>
[[nodiscard]] std::expected<std::string, std::string> serialize(const T& value) {
    std::string output;
    if (auto result = serialize<SortKeys>(value, output); !result) return std::unexpected(std::move(result.error()));
    return output;
}

/**
 * @brief Read an entire file and deserialize its strict JSON contents.
 * @tparam T Supported reflected or container type.
 * @param value Destination, potentially partially modified on parse failure.
 * @param path File to read; a missing file is an error.
 * @return Success, or an I/O or deserialization diagnostic.
 */
template <typename T>
[[nodiscard]] std::expected<void, std::string> load_file(T& value, const std::filesystem::path& path) {
    auto content = file_utils::read_file(path);
    if (!content) return std::unexpected(std::move(content.error()));
    if (!*content) return std::unexpected("file not found");
    return deserialize(value, **content);
}

/**
 * @brief Serialize a value and write the complete JSON document to a file.
 * @tparam SortKeys Whether to sort object keys recursively.
 * @tparam T Supported reflected or container type.
 * @param value Value to serialize.
 * @param path Destination file; missing parent directories are created.
 * @return Success, or a serialization or I/O diagnostic.
 * @note The document is buffered in memory and written through a temporary file.
 */
template <bool SortKeys = false, typename T>
[[nodiscard]] std::expected<void, std::string> save_file(const T& value, const std::filesystem::path& path) {
    auto content = serialize<SortKeys>(value);
    if (!content) return std::unexpected(std::move(content.error()));
    return file_utils::write_file(path, *content);
}

} // namespace sculk::reflection::json
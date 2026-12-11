// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include "sculk/reflection/annotated.hpp"
#include "sculk/reflection/dispatcher.hpp"
#include "sculk/reflection/fixed_number.hpp"
#include "sculk/reflection/fixed_string.hpp"
#include "sculk/reflection/jsonc/detail/deserialization.hpp"
#include "sculk/reflection/jsonc/detail/serialization.hpp"
#include "sculk/reflection/jsonc/options.hpp"
#include "sculk/reflection/renamed.hpp"
#include "sculk/reflection/utils/file_utils.hpp"

namespace sculk::reflection::jsonc {

/**
 * @brief Convert a reflected value to a JSONC document using a key formatter.
 * @tparam SortKeys Sort object keys when true; otherwise preserve insertion order.
 * @tparam AllowComments Include comment support in the document type.
 * @tparam T Reflected value type.
 * @tparam F Callable that formats aggregate field names.
 * @param t Value to serialize.
 * @param formatter Field-name formatter; renamed fields use their explicit names.
 * @param opts Serialization options.
 * @return A JSONC document, or a diagnostic for a conversion failure.
 * @note Allocation and user callback exceptions propagate.
 */
template <bool SortKeys = false, bool AllowComments = true, typename T, concepts::is_key_formatter F>
[[nodiscard]] auto serialize(const T& t, F&& formatter, const options& opts = {})
    -> std::expected<detail::basic_jsonc<!SortKeys, AllowComments>, std::string> {
    return detail::serialize_value<!SortKeys, AllowComments>(t, opts, formatter);
}

/**
 * @brief Convert a reflected value to JSONC using unchanged field names.
 * @tparam SortKeys Whether to sort object keys.
 * @tparam AllowComments Whether the result supports comments.
 * @tparam T Reflected value type.
 * @param t Value to serialize.
 * @param opts Serialization options.
 * @return A JSONC document, or a conversion diagnostic.
 */
template <bool SortKeys = false, bool AllowComments = true, typename T>
[[nodiscard]] auto serialize(const T& t, const options& opts = {}) -> std::expected<detail::basic_jsonc<!SortKeys, AllowComments>, std::string> {
    return serialize<SortKeys, AllowComments>(t, builtin_key_formatter::default_key_formatter, opts);
}

/**
 * @brief Deserialize a JSONC document with an explicitly selected ordering.
 * @tparam SortKeys Whether the input document uses sorted keys.
 * @tparam AllowComments Whether the document supports comments, deduced when possible.
 * @tparam T Destination type.
 * @tparam F Callable that formats aggregate field names.
 * @param t Destination; it may be partially modified on failure.
 * @param j Input JSONC document.
 * @param formatter Field-name formatter.
 * @param opts Deserialization options.
 * @return Success, or a diagnostic for a conversion failure.
 */
template <bool SortKeys, bool AllowComments = true, typename T, concepts::is_key_formatter F>
[[nodiscard]] std::expected<void, std::string>
deserialize(T& t, const detail::basic_jsonc<!SortKeys, AllowComments>& j, F&& formatter, const options& opts = {}) {
    return detail::deserialize_value(t, j, opts, formatter);
}

/**
 * @brief Deserialize a JSONC document with explicit ordering and default field names.
 * @tparam SortKeys Whether the input document uses sorted keys.
 * @tparam AllowComments Whether the document supports comments, deduced when possible.
 * @tparam T Destination type.
 * @param t Destination, potentially partially modified on failure.
 * @param j Input JSONC document.
 * @param opts Deserialization options.
 * @return Success, or a conversion diagnostic.
 */
template <bool SortKeys, bool AllowComments = true, typename T>
[[nodiscard]] std::expected<void, std::string> deserialize(T& t, const detail::basic_jsonc<!SortKeys, AllowComments>& j, const options& opts = {}) {
    return deserialize<SortKeys, AllowComments>(t, j, builtin_key_formatter::default_key_formatter, opts);
}

/**
 * @brief Deserialize a JSONC document with deduced ordering and a key formatter.
 * @tparam T Destination type.
 * @tparam PreserveInsertionOrder Whether the input preserves insertion order.
 * @tparam AllowComments Whether the input supports comments.
 * @tparam F Callable that formats aggregate field names.
 * @param t Destination, potentially partially modified on failure.
 * @param j Input JSONC document.
 * @param formatter Field-name formatter.
 * @param opts Deserialization options.
 * @return Success, or a conversion diagnostic.
 * @note Backend ordering is deduced separately because !SortKeys cannot be deduced.
 */
template <typename T, bool PreserveInsertionOrder, bool AllowComments, concepts::is_key_formatter F>
[[nodiscard]] std::expected<void, std::string>
deserialize(T& t, const detail::basic_jsonc<PreserveInsertionOrder, AllowComments>& j, F&& formatter, const options& opts = {}) {
    return detail::deserialize_value(t, j, opts, formatter);
}

/**
 * @brief Deserialize a JSONC document with deduced ordering and default field names.
 * @tparam T Destination type.
 * @tparam PreserveInsertionOrder Whether the input preserves insertion order.
 * @tparam AllowComments Whether the input supports comments.
 * @param t Destination, potentially partially modified on failure.
 * @param j Input JSONC document.
 * @param opts Deserialization options.
 * @return Success, or a conversion diagnostic.
 */
template <typename T, bool PreserveInsertionOrder, bool AllowComments>
[[nodiscard]] std::expected<void, std::string>
deserialize(T& t, const detail::basic_jsonc<PreserveInsertionOrder, AllowComments>& j, const options& opts = {}) {
    return deserialize(t, j, builtin_key_formatter::default_key_formatter, opts);
}

/**
 * @brief Load a JSONC file, optionally creating or rewriting it according to options.
 * @tparam SortKeys Use sorted object keys when true.
 * @tparam AllowComments Enable comment handling.
 * @tparam T Destination type.
 * @tparam F Callable that formats field names.
 * @tparam E Optional error callback type.
 * @param t Destination; parse errors can leave it partially modified.
 * @param path Input and possible output file.
 * @param key_formatter Field-name formatter.
 * @param options Parsing, rewriting and formatting options.
 * @param error_handler Called with the original nonempty text on a load error
 * when rewriting is selected.
 * @return Success, or an I/O, parse, conversion or rewrite diagnostic.
 * @note A missing file can be created from the destination's current values.
 * Existing comments are merged when the relevant comment options are enabled.
 */
template <
    bool SortKeys      = false,
    bool AllowComments = true,
    typename T,
    concepts::is_key_formatter          F,
    concepts::is_optional_error_handler E = std::nullptr_t>
[[nodiscard]] std::expected<void, std::string>
load_file(T& t, const std::filesystem::path& path, F&& key_formatter, const options& options = {}, E&& error_handler = nullptr) {
    detail::basic_jsonc<!SortKeys, AllowComments> data{};

    std::expected<void, std::string> result{};

    auto content = file_utils::read_file(path);
    if (!content) { return std::unexpected(content.error()); }
    if (*content) {
        if (auto value = detail::basic_jsonc<!SortKeys, AllowComments>::parse_full(
                **content,
                options.allow_trailing_comma,
                options.ignore_comments,
                options.float_keep_precision
            )) {
            data   = std::move(*value);
            result = deserialize<SortKeys, AllowComments>(t, data, key_formatter, options);
        } else {
            result = std::unexpected(value.error().message());
        }
    } else {
        result = std::unexpected("file not found");
        if (!options.create_if_missing) { return result; }
    }

    if (options.rewrite_condition == options::policy::always_rewrite || (options.rewrite_condition == options::policy::rewrite_on_error && !result)
        || options.rewrite_condition == options::policy::rewrite_on_format) {
        auto res = serialize<SortKeys, AllowComments>(t, key_formatter, options);
        if (!res) { return std::unexpected(res.error()); }
        if constexpr (AllowComments) {
            if (options.keep_extra_comments && !data.is_null() && !options.ignore_comments) {
                data.move_comments_to_before();
                res->merge_comments(data);
            }
        }

        if constexpr (concepts::is_error_handler<E>) {
            if (*content && !(**content).empty() && !result) { std::invoke(error_handler, **content); }
        }

        auto file = res->dump(options.indent, options.ensure_ascii, options.ignore_comments, options.multi_line_comments_format);
        if (!file) { return std::unexpected(file.error().message()); }
        if (options.rewrite_condition != options::policy::rewrite_on_format || !*content || *file != **content) {
            auto written = file_utils::write_file(path, *file);
            if (!written) { return std::unexpected(written.error()); }
        }
        if (!*content) { result = {}; }
    }

    return result;
}

/**
 * @brief Load a JSONC file using the default field-name formatter.
 * @tparam SortKeys Use sorted object keys when true.
 * @tparam AllowComments Enable comment handling.
 * @tparam T Destination type.
 * @tparam E Optional error callback type.
 * @param t Destination, potentially partially modified on failure.
 * @param path Input and possible output file.
 * @param options Parsing and rewrite options.
 * @param error_handler Optional callback for errors during a rewrite.
 * @return Success, or a diagnostic.
 */
template <bool SortKeys = false, bool AllowComments = true, typename T, concepts::is_optional_error_handler E = std::nullptr_t>
[[nodiscard]] std::expected<void, std::string>
load_file(T& t, const std::filesystem::path& path, const options& options = {}, E&& error_handler = nullptr) {
    return load_file<SortKeys, AllowComments>(t, path, builtin_key_formatter::default_key_formatter, options, std::forward<E>(error_handler));
}

/**
 * @brief Serialize a value and save it as a JSONC file.
 * @tparam SortKeys Use sorted object keys when true.
 * @tparam AllowComments Enable comment handling.
 * @tparam T Reflected value type.
 * @tparam F Callable that formats field names.
 * @param t Value to save.
 * @param path Destination file.
 * @param key_formatter Field-name formatter.
 * @param options Serialization and comment-merge options.
 * @return Success, or a diagnostic for conversion, existing-file parsing or I/O.
 * @note Existing comments are merged when enabled; the file is written through
 * the common temporary-file utility.
 */
template <bool SortKeys = false, bool AllowComments = true, typename T, concepts::is_key_formatter F>
[[nodiscard]] std::expected<void, std::string>
save_file(const T& t, const std::filesystem::path& path, F&& key_formatter, const options& options = {}) {
    auto res = serialize<SortKeys, AllowComments>(t, key_formatter, options);
    if (!res) { return std::unexpected(res.error()); }
    if constexpr (AllowComments) {
        if (options.keep_extra_comments && !options.ignore_comments) {
            auto content = file_utils::read_file(path);
            if (!content) { return std::unexpected(content.error()); }
            if (*content) {
                if (auto data = detail::basic_jsonc<!SortKeys, AllowComments>::parse_full(
                        **content,
                        options.allow_trailing_comma,
                        options.ignore_comments,
                        options.float_keep_precision
                    )) {
                    data->move_comments_to_before();
                    res->merge_comments(*data);
                } else {
                    return std::unexpected(data.error().message());
                }
            }
        }
    }
    auto file = res->dump(options.indent, options.ensure_ascii, options.ignore_comments, options.multi_line_comments_format);
    if (!file) { return std::unexpected(file.error().message()); }
    return file_utils::write_file(path, *file);
}

/**
 * @brief Save a reflected value as JSONC using the default field-name formatter.
 * @tparam SortKeys Use sorted object keys when true.
 * @tparam AllowComments Enable comment handling.
 * @tparam T Reflected value type.
 * @param t Value to save.
 * @param path Destination file.
 * @param options Serialization and comment-merge options.
 * @return Success, or a diagnostic.
 */
template <bool SortKeys = false, bool AllowComments = true, typename T>
[[nodiscard]] std::expected<void, std::string> save_file(const T& t, const std::filesystem::path& path, const options& options = {}) {
    return save_file<SortKeys, AllowComments>(t, path, builtin_key_formatter::default_key_formatter, options);
}

} // namespace sculk::reflection::jsonc
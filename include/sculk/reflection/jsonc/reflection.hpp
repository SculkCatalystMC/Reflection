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
#include "sculk/reflection/jsonc/detail/comment_merge.hpp"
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
[[nodiscard]] auto serialize(const T& t, F&& formatter, const serialization_options& opts = {})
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
[[nodiscard]] auto serialize(const T& t, const serialization_options& opts = {})
    -> std::expected<detail::basic_jsonc<!SortKeys, AllowComments>, std::string> {
    return serialize<SortKeys, AllowComments>(t, builtin_key_formatter::default_key_formatter, opts);
}

/**
 * @brief Deserialize a JSONC document with an explicitly selected ordering.
 * @tparam SortKeys Whether the input document uses sorted keys.
 * @tparam AllowComments Whether the document supports comments, deduced when possible.
 * @tparam T Destination type.
 * @tparam F Callable that formats aggregate field names.
 * @param t Destination. Failed fields retain their values while other fields,
 * including fields of nested objects, continue to be processed.
 * @param j Input JSONC document.
 * @param formatter Field-name formatter.
 * @param opts Deserialization options.
 * @return Success, or diagnostics for conversion failures.
 * @note Missing and null variant fields select std::monostate when available.
 * Tuple values must be copy-constructible and move-assignable; variant
 * alternatives must be default-constructible.
 */
template <bool SortKeys, bool AllowComments = true, typename T, concepts::is_key_formatter F>
[[nodiscard]] std::expected<void, std::string>
deserialize(T& t, const detail::basic_jsonc<!SortKeys, AllowComments>& j, F&& formatter, const deserialization_options& opts = {}) {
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
[[nodiscard]] std::expected<void, std::string>
deserialize(T& t, const detail::basic_jsonc<!SortKeys, AllowComments>& j, const deserialization_options& opts = {}) {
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
deserialize(T& t, const detail::basic_jsonc<PreserveInsertionOrder, AllowComments>& j, F&& formatter, const deserialization_options& opts = {}) {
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
deserialize(T& t, const detail::basic_jsonc<PreserveInsertionOrder, AllowComments>& j, const deserialization_options& opts = {}) {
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
 * @param error_handler Receives invalid input before rewriting, or (diagnostic, optional input) for all errors.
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
load_file(T& t, const std::filesystem::path& path, F&& key_formatter, const load_options& options = {}, E&& error_handler = nullptr) {
    detail::basic_jsonc<!SortKeys, AllowComments> data{};

    std::expected<void, std::string> result{};

    auto content = file_utils::read_file(path);
    if (!content) {
        reflection::detail::adapters::notify_load_error(error_handler, content.error());
        return std::unexpected(content.error());
    }
    if (*content) {
        if (auto value = detail::basic_jsonc<!SortKeys, AllowComments>::parse_full(
                **content,
                options.deserialize.allow_trailing_comma,
                options.deserialize.ignore_comments,
                options.deserialize.float_keep_precision
            )) {
            data   = std::move(*value);
            result = deserialize<SortKeys, AllowComments>(t, data, key_formatter, options.deserialize);
        } else {
            result = std::unexpected(value.error().message());
        }
    } else {
        result = std::unexpected("file not found");
        if (!options.create_if_missing) {
            reflection::detail::adapters::notify_load_error(error_handler, result.error());
            return result;
        }
    }

    const std::optional<std::string_view> input = *content ? std::optional<std::string_view>(**content) : std::nullopt;
    if (*content && !result) reflection::detail::adapters::notify_load_error(error_handler, result.error(), input);
    auto rewrite_error = [&](const std::string& error) -> std::expected<void, std::string> {
        if constexpr (reflection::detail::adapters::detailed_error_handler<E>)
            reflection::detail::adapters::notify_load_error(error_handler, error, input);
        return std::unexpected(error);
    };

    if (options.rewrite_condition == load_options::policy::always_rewrite
        || (options.rewrite_condition == load_options::policy::rewrite_on_error && !result)
        || options.rewrite_condition == load_options::policy::rewrite_on_format) {
        auto res = serialize<SortKeys, AllowComments>(t, key_formatter, options.serialize);
        if (!res) return rewrite_error(res.error());
        if constexpr (AllowComments) {
            if (options.serialize.keep_extra_comments && !data.is_null() && !options.deserialize.ignore_comments
                && !options.serialize.ignore_comments) {
                data.move_comments_to_before();
                res->merge_comments(data);
                if (auto merged = detail::merge_sequence_comments(*res, data); !merged) return rewrite_error(merged.error());
            }
        }

        auto file = res->dump(
            options.serialize.indent,
            options.serialize.ensure_ascii,
            options.serialize.ignore_comments,
            options.serialize.multi_line_comments_format
        );
        if (!file) return rewrite_error(file.error().message());
        if (options.rewrite_condition != load_options::policy::rewrite_on_format || !*content || *file != **content) {
            auto written = file_utils::write_file(path, *file);
            if (!written) return rewrite_error(written.error());
        }
        if (!*content) { result = {}; }
    }

    if (!*content && !result) reflection::detail::adapters::notify_load_error(error_handler, result.error());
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
 * @param error_handler Optional callback for errors when reading the content.
 * @return Success, or a diagnostic.
 */
template <bool SortKeys = false, bool AllowComments = true, typename T, concepts::is_optional_error_handler E = std::nullptr_t>
[[nodiscard]] std::expected<void, std::string>
load_file(T& t, const std::filesystem::path& path, const load_options& options = {}, E&& error_handler = nullptr) {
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
template <
    bool SortKeys      = false,
    bool AllowComments = true,
    typename T,
    concepts::is_key_formatter          F,
    concepts::is_optional_error_handler E = std::nullptr_t>
[[nodiscard]] std::expected<void, std::string> save_file(
    const T&                       t,
    const std::filesystem::path&   path,
    F&&                            key_formatter,
    const serialization_options&   options       = {},
    const deserialization_options& input_options = {},
    E&&                            error_handler = nullptr
) {
    auto result = [&]() -> std::expected<void, std::string> {
        auto res = serialize<SortKeys, AllowComments>(t, key_formatter, options);
        if (!res) { return std::unexpected(res.error()); }
        if constexpr (AllowComments) {
            if (options.keep_extra_comments && !options.ignore_comments && !input_options.ignore_comments) {
                auto content = file_utils::read_file(path);
                if (!content) { return std::unexpected(content.error()); }
                if (*content) {
                    if (auto data = detail::basic_jsonc<!SortKeys, AllowComments>::parse_full(
                            **content,
                            input_options.allow_trailing_comma,
                            input_options.ignore_comments,
                            input_options.float_keep_precision
                        )) {
                        data->move_comments_to_before();
                        res->merge_comments(*data);
                        if (auto merged = detail::merge_sequence_comments(*res, *data); !merged) return merged;
                    } else {
                        return std::unexpected(data.error().message());
                    }
                }
            }
        }
        auto file = res->dump(options.indent, options.ensure_ascii, options.ignore_comments, options.multi_line_comments_format);
        if (!file) { return std::unexpected(file.error().message()); }
        return file_utils::write_file(path, *file);
    }();
    if (!result) reflection::detail::adapters::notify_save_error(error_handler, result.error());
    return result;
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
template <bool SortKeys = false, bool AllowComments = true, typename T, concepts::is_optional_error_handler E = std::nullptr_t>
[[nodiscard]] std::expected<void, std::string> save_file(
    const T&                       t,
    const std::filesystem::path&   path,
    const serialization_options&   options       = {},
    const deserialization_options& input_options = {},
    E&&                            error_handler = nullptr
) {
    return save_file<SortKeys, AllowComments>(
        t,
        path,
        builtin_key_formatter::default_key_formatter,
        options,
        input_options,
        std::forward<E>(error_handler)
    );
}
template <bool SortKeys = false, bool AllowComments = true, typename T, concepts::is_key_formatter F, concepts::is_error_handler E>
[[nodiscard]] std::expected<void, std::string>
save_file(const T& t, const std::filesystem::path& path, F&& formatter, const serialization_options& options, E&& error_handler) {
    return save_file<SortKeys, AllowComments>(
        t,
        path,
        std::forward<F>(formatter),
        options,
        deserialization_options{},
        std::forward<E>(error_handler)
    );
}
template <bool SortKeys = false, bool AllowComments = true, typename T, concepts::is_error_handler E>
[[nodiscard]] std::expected<void, std::string>
save_file(const T& t, const std::filesystem::path& path, const serialization_options& options, E&& error_handler) {
    return save_file<SortKeys, AllowComments>(
        t,
        path,
        builtin_key_formatter::default_key_formatter,
        options,
        deserialization_options{},
        std::forward<E>(error_handler)
    );
}

} // namespace sculk::reflection::jsonc
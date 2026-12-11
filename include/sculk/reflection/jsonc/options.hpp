// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include <cstdint>

namespace sculk::reflection::jsonc {

/**
 * @brief Configure JSONC parsing, serialization, and file rewriting.
 *
 * Individual functions use only the options relevant to their operation.
 */
struct options {
    /// @brief Control when load_file rewrites the input file.
    enum class policy : std::uint8_t {
        /// @brief Rewrite after every load attempt that reaches the rewrite step.
        always_rewrite = 0,
        /// @brief Rewrite when the serialized output differs from the original text.
        rewrite_on_format = 1,
        /// @brief Rewrite only when loading or deserialization fails.
        rewrite_on_error = 2,
        /// @brief Do not rewrite as part of loading.
        never_rewrite = 3,
    };

    /// @brief Allow load_file to create a missing file when its rewrite policy permits.
    bool create_if_missing = true;
    /// @brief Output indentation width; negative values produce compact output.
    int indent = 4;
    /// @brief Discard comments during parsing and omit them during output.
    bool ignore_comments = false;
    /// @brief Accept trailing commas when parsing arrays and objects.
    bool allow_trailing_comma = true;
    /// @brief Escape non-ASCII characters in output and validate UTF-8.
    bool ensure_ascii = false;
    /// @brief Include null-valued aggregate fields when serializing.
    bool keep_null = false;
    /// @brief Merge existing file comments into the serialized result when enabled.
    bool keep_extra_comments = true;
    /// @brief Prefer enum names over underlying numbers when names are available.
    bool enum_cast_prefer_string = true;
    /// @brief Match enum names case-sensitively during deserialization.
    bool enum_cast_case_sensitive = false;
    /// @brief Format multiple comments as a multiline block when emitting comments.
    bool multi_line_comments_format = true;
    /// @brief Preserve parsed float text when conversion changes its decimal value.
    bool float_keep_precision = true;
    /// @brief Report missing non-optional aggregate fields during deserialization.
    bool check_missing_fields = false;
    /// @brief Select the load_file rewrite policy; save_file always writes.
    policy rewrite_condition = policy::always_rewrite;
};

} // namespace sculk::reflection::jsonc

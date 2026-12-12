// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <cstdint>

namespace sculk::reflection::yaml {

/** @brief Configure YAML serialization. */
struct serialization_options {
    /// @brief Indentation width (1-9); zero uses the backend default.
    int indent = 0;
    /// @brief Omit comments during output.
    bool ignore_comments = false;
    /// @brief Preserve existing file comments when saving.
    bool keep_extra_comments = true;
    /// @brief Include null-valued object fields and map entries.
    bool keep_null = false;
    /// @brief Serialize registered enum names instead of numeric values.
    bool enum_cast_prefer_string = true;
};

/** @brief Configure YAML deserialization. */
struct deserialization_options {
    /// @brief Discard comments during deserialization.
    bool ignore_comments = false;
    /// @brief Reject unknown fields in reflected objects.
    bool check_unknown_fields = false;
    /// @brief Report missing fields except optionals and variants containing std::monostate.
    bool check_missing_fields = false;
    /// @brief Match enum names case-sensitively.
    bool enum_cast_case_sensitive = false;
};

/** @brief Configure file loading and optional rewriting. */
struct load_options {
    enum class policy : std::uint8_t {
        always_rewrite    = 0,
        rewrite_on_format = 1,
        rewrite_on_error  = 2,
        never_rewrite     = 3,
    };

    deserialization_options deserialize{};
    serialization_options   serialize{};
    bool                    create_if_missing = true;
    policy                  rewrite_condition = policy::always_rewrite;
};

} // namespace sculk::reflection::yaml

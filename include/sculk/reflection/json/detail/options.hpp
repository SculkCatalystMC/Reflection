// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <glaze/core/opts.hpp>

namespace sculk::reflection::json::detail {

struct strict_options : glz::opts {
    bool validate_skipped             = true;
    bool validate_trailing_whitespace = true;
    bool escape_control_characters    = true;
    bool sort_keys                    = false;
};

inline constexpr auto json_options = [] {
    strict_options opts{};
    opts.null_terminated   = false;
    opts.skip_null_members = false;
    return opts;
}();

template <bool SortKeys>
inline constexpr auto json_write_options = [] {
    auto opts      = json_options;
    opts.sort_keys = SortKeys;
    return opts;
}();

} // namespace sculk::reflection::json::detail

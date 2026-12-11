// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <string>

namespace sculk::reflection::yaml {

/** @brief A typed value and its explicit YAML tag in YAML syntax, or an empty tag. */
template <typename T>
struct tagged {
    std::string tag;
    T           value{};

    [[nodiscard]] T&       storage() { return value; }
    [[nodiscard]] const T& storage() const { return value; }
};

} // namespace sculk::reflection::yaml

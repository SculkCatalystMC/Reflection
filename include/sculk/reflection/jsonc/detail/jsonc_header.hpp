// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#ifndef JSONC_USE_EXPECTED
#error "Reflection requires libjsonc to be configured with JSONC_USE_EXPECTED"
#endif
#ifdef JSONC_EXPECTED_NO_DETAIL_INFO
#error "Reflection requires detailed libjsonc errors"
#endif
#include <sculk/jsonc/jsonc.hpp>

namespace sculk::reflection::jsonc::detail {
template <bool O, bool A>
using basic_jsonc = ::sculk::jsonc::detail::basic_jsonc<O, A>;
}
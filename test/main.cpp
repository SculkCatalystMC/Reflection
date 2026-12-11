// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#undef JSONC_USE_EXPECTED
#include "sculk/reflection/jsonc/detail/jsonc_header.hpp"
#ifndef JSONC_USE_EXPECTED
#error "Reflection must enable JSONC_USE_EXPECTED before including libjsonc"
#endif
#include "tests.hpp"

int main() { return test_jsonc(); }
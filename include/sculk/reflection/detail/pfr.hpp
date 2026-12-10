// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
// Boost.PFR 2.2 selects MSVC signature parsing for clang-cl, which uses Clang's spelling.
#if defined(__clang__) && defined(_MSC_VER)
#ifndef BOOST_PFR_FUNCTION_SIGNATURE
#define BOOST_PFR_FUNCTION_SIGNATURE __PRETTY_FUNCTION__
#endif
#ifndef BOOST_PFR_CORE_NAME_PARSING
#define BOOST_PFR_CORE_NAME_PARSING (sizeof("auto boost::pfr::detail::name_of_field_impl() [MsvcWorkaround = ") - 1, sizeof("}]") - 1, backward("."))
#endif
#endif
#include <boost/pfr.hpp>

namespace sculk::reflection::pfr {

template <typename T, typename F>
constexpr void for_each_field_with_name(T&& value, F&& func) {
    return boost::pfr::for_each_field(std::forward<T>(value), [f = std::forward<F>(func)](auto&& field, auto index) mutable {
        using IndexType     = decltype(index);
        using FieldType     = decltype(field);
        constexpr auto name = boost::pfr::detail::get_name<std::remove_reference_t<T>, IndexType::value>();
        if constexpr (std::is_invocable_v<F, std::string_view, FieldType, IndexType>) {
            f(name, std::forward<FieldType>(field), index);
        } else {
            f(name, std::forward<FieldType>(field));
        }
    });
}

} // namespace sculk::reflection::pfr
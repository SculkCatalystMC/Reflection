// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include "sculk/reflection/detail/enum.hpp"
#include "sculk/reflection/json/detail/adapters.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace glz {

template <typename T>
struct to<JSON, sculk::reflection::json::detail::object_view<T>> {
    template <auto Opts>
    static void op(auto view, is_context auto&& ctx, auto&& buffer, auto& index) {
        using View           = sculk::reflection::json::detail::object_view<T>;
        constexpr auto order = [] {
            std::array<std::size_t, reflect<View>::size> indices{};
            for (std::size_t i = 0; i < indices.size(); ++i) indices[i] = i;
            if constexpr (Opts.sort_keys) {
                std::ranges::sort(indices, {}, [](std::size_t i) { return reflect<View>::keys[i]; });
            }
            return indices;
        }();
        dump('{', buffer, index);
        [&]<std::size_t... I>(std::index_sequence<I...>) {
            (
                [&] {
                    if (bool(ctx.error)) return;
                    if constexpr (I != 0) dump(',', buffer, index);
                    constexpr auto field_index = order[I];
                    constexpr auto key         = reflect<View>::keys[field_index];
                    constexpr bool plain       = std::ranges::all_of(key, [](unsigned char c) { return c >= 0x20 && c != '"' && c != '\\'; });
                    if constexpr (plain) {
                        dump('"', buffer, index);
                        dump(key, buffer, index);
                        dump('"', buffer, index);
                    } else {
                        serialize<JSON>::op<opening_and_closing_handled_off<Opts>()>(key, ctx, buffer, index);
                    }
                    if (bool(ctx.error)) return;
                    dump(':', buffer, index);
                    decltype(auto) field = get_member(view, get<field_index>(reflect<View>::values));
                    serialize<JSON>::op<opening_and_closing_handled_off<Opts>()>(field, ctx, buffer, index);
                }(),
                ...);
        }(std::make_index_sequence<reflect<View>::size>{});
        if (!bool(ctx.error)) dump('}', buffer, index);
    }
};

template <typename T>
struct to<JSON, sculk::reflection::json::detail::enum_view<T>> {
    template <auto Opts>
    static void op(auto view, is_context auto&& ctx, auto&& buffer, auto& index) {
        auto name = sculk::reflection::enum_detail::to_name(*view.value);
        if (name) serialize<JSON>::op<Opts>(*name, ctx, buffer, index);
        else {
            using U      = std::underlying_type_t<T>;
            using Number = std::conditional_t<(sizeof(U) < sizeof(int)) || std::same_as<U, char>, int, U>;
            serialize<JSON>::op<Opts>(static_cast<Number>(std::to_underlying(*view.value)), ctx, buffer, index);
        }
    }
};

template <typename T>
struct to<JSON, sculk::reflection::json::detail::float_view<T>> {
    template <auto Opts>
    static void op(auto view, is_context auto&& ctx, auto&& buffer, auto& index) {
        if (!std::isfinite(*view.value)) {
            ctx.error                = error_code::constraint_violated;
            ctx.custom_error_message = "non-finite numbers cannot be serialized";
            return;
        }
        serialize<JSON>::op<Opts>(*view.value, ctx, buffer, index);
    }
};

template <typename T>
struct to<JSON, sculk::reflection::json::detail::sequence_view<T>> {
    template <auto Opts>
    static void op(auto view, is_context auto&& ctx, auto&& buffer, auto& index) {
        dump('[', buffer, index);
        bool first = true;
        for (auto& value : *view.value) {
            if (!first) dump(',', buffer, index);
            first               = false;
            decltype(auto) item = sculk::reflection::json::detail::adapt(value);
            serialize<JSON>::op<opening_and_closing_handled_off<Opts>()>(item, ctx, buffer, index);
            if (bool(ctx.error)) return;
        }
        dump(']', buffer, index);
    }
};

template <typename T>
struct to<JSON, sculk::reflection::json::detail::optional_view<T>> {
    template <auto Opts>
    static void op(auto view, is_context auto&& ctx, auto&& buffer, auto& index) {
        if (!*view.value) {
            dump("null", buffer, index);
        } else {
            decltype(auto) item = sculk::reflection::json::detail::adapt(**view.value);
            serialize<JSON>::op<opening_and_closing_handled_off<Opts>()>(item, ctx, buffer, index);
        }
    }
};

template <typename T>
struct to<JSON, sculk::reflection::json::detail::map_view<T>> {
    template <auto Opts>
    static void op(auto view, is_context auto&& ctx, auto&& buffer, auto& index) {
        dump('{', buffer, index);
        bool first       = true;
        auto write_entry = [&](const auto& entry) {
            if (!first) dump(',', buffer, index);
            first = false;
            serialize<JSON>::op<opening_and_closing_handled_off<Opts>()>(entry.first, ctx, buffer, index);
            if (bool(ctx.error)) return;
            dump(':', buffer, index);
            decltype(auto) item = sculk::reflection::json::detail::adapt(entry.second);
            serialize<JSON>::op<opening_and_closing_handled_off<Opts>()>(item, ctx, buffer, index);
        };
        if constexpr (Opts.sort_keys) {
            using Entry = typename std::remove_cv_t<T>::value_type;
            std::vector<const Entry*> entries;
            entries.reserve(view.value->size());
            for (const auto& entry : *view.value) entries.push_back(std::addressof(entry));
            std::ranges::sort(entries, {}, [](const Entry* entry) { return std::string_view{entry->first}; });
            for (const auto* entry : entries) {
                write_entry(*entry);
                if (bool(ctx.error)) return;
            }
        } else {
            for (const auto& entry : *view.value) {
                write_entry(entry);
                if (bool(ctx.error)) return;
            }
        }
        dump('}', buffer, index);
    }
};

} // namespace glz

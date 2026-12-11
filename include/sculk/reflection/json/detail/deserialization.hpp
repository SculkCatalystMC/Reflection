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
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace glz {

template <typename T>
struct from<JSON, sculk::reflection::json::detail::object_view<T>> {
    template <auto Options>
    static void op(auto view, is_context auto&& ctx, auto&& it, auto end) {
        constexpr auto Opts = ws_handled_off<Options>();
        if constexpr (!check_ws_handled(Options)) {
            if (skip_ws<Opts>(ctx, it, end)) return;
        }
        if (match_invalid_end<'{', Opts>(ctx, it, end) || enter_depth(ctx)) return;
        using View           = sculk::reflection::json::detail::object_view<T>;
        constexpr auto count = reflect<View>::size;
        std::string    decoded_key;
        if (skip_ws<Opts>(ctx, it, end)) return;
        if (*it != '}') {
            while (true) {
                // Glaze's reflected-key lookup compares escaped spellings literally.
                if (*it != '"') {
                    ctx.error = error_code::expected_quote;
                    return;
                }
                const auto    opening = it++;
                const auto    start   = it;
                std::uint64_t ascii{};
                skip_string_view(ctx, it, end, ascii);
                if (bool(ctx.error)) return;
                std::string_view key{start, static_cast<std::size_t>(it - start)};
                const bool       requires_decoding = std::ranges::any_of(key, [](unsigned char c) { return c == '\\' || c < 0x20; });
                if (requires_decoding) {
                    it = opening;
                    decoded_key.clear();
                    parse<JSON>::op<ws_handled<Opts>()>(decoded_key, ctx, it, end);
                    key = decoded_key;
                } else {
                    if (validate_utf8_span<Opts>(ctx, start, it, ascii)) return;
                    ++it;
                    if (it == end) {
                        ctx.error = error_code::unexpected_end;
                        return;
                    }
                }
                if (bool(ctx.error) || skip_ws<Opts>(ctx, it, end)) return;
                if (match_invalid_end<':', Opts>(ctx, it, end) || skip_ws<Opts>(ctx, it, end)) return;
                if constexpr (count == 0) {
                    ctx.error = error_code::unknown_key;
                    return;
                } else {
                    constexpr auto& info  = hash_info<View>;
                    const auto      index = decode_hash_with_size<JSON, View, info, info.type>::op(key.data(), key.data() + key.size(), key.size());
                    if (index >= count || reflect<View>::keys[index] != key) {
                        ctx.error = error_code::unknown_key;
                        return;
                    }
                    visit<count>([&]<std::size_t I>() { decode_field_value<Opts, ws_handled<Opts>(), View, I>(view, ctx, it, end); }, index);
                    if (bool(ctx.error) || skip_ws<Opts>(ctx, it, end)) return;
                }
                if (*it == '}') break;
                if (match_invalid_end<',', Opts>(ctx, it, end) || skip_ws<Opts>(ctx, it, end)) return;
                if (*it == '}') {
                    ctx.error = error_code::syntax_error;
                    return;
                }
            }
        }
        ++it;
        --ctx.depth;
    }
};

template <typename T>
struct from<JSON, sculk::reflection::json::detail::tuple_view<T>> {
    template <auto Options>
    static void op(auto view, is_context auto&& ctx, auto&& it, auto end) {
        constexpr auto Opts = ws_handled_off<Options>();
        if constexpr (!check_ws_handled(Options)) {
            if (skip_ws<Opts>(ctx, it, end)) return;
        }
        if (match_invalid_end<'[', Opts>(ctx, it, end) || enter_depth(ctx)) return;
        constexpr auto size  = std::tuple_size_v<std::remove_cv_t<T>>;
        std::size_t    count = 0;
        if (skip_ws<Opts>(ctx, it, end)) return;
        if (*it != ']') {
            while (true) {
                if (count == size) {
                    ctx.error = error_code::invalid_length;
                    return;
                }
                if constexpr (size > 0) {
                    visit<size>(
                        [&]<std::size_t I> {
                            decltype(auto) item = sculk::reflection::json::detail::adapt(std::get<I>(*view.value));
                            parse<JSON>::op<ws_handled<Opts>()>(item, ctx, it, end);
                        },
                        count
                    );
                }
                if (bool(ctx.error) || skip_ws<Opts>(ctx, it, end)) return;
                ++count;
                if (*it == ']') break;
                if (match_invalid_end<',', Opts>(ctx, it, end) || skip_ws<Opts>(ctx, it, end)) return;
                if (*it == ']') {
                    ctx.error = error_code::syntax_error;
                    return;
                }
            }
        }
        if (count != size) {
            ctx.error = error_code::invalid_length;
            return;
        }
        ++it;
        --ctx.depth;
    }
};

template <typename T>
struct from<JSON, sculk::reflection::json::detail::enum_view<T>> {
    template <auto Opts>
    static void op(auto view, is_context auto&& ctx, auto&& it, auto end) {
        if constexpr (!check_ws_handled(Opts)) {
            if (skip_ws<Opts>(ctx, it, end)) return;
        }
        if (*it == '"') {
            std::string name;
            parse<JSON>::op<ws_handled<Opts>()>(name, ctx, it, end);
            if (bool(ctx.error) && ctx.error != error_code::end_reached) return;
            auto result = sculk::reflection::enum_detail::from_name<std::remove_cv_t<T>>(name, false);
            if (!result) {
                ctx.error = error_code::unexpected_enum;
                return;
            }
            *view.value = *result;
        } else {
            using U      = std::underlying_type_t<T>;
            using Number = std::conditional_t<(sizeof(U) < sizeof(int)) || std::same_as<U, char>, int, U>;
            Number value{};
            parse<JSON>::op<ws_handled<Opts>()>(value, ctx, it, end);
            if (bool(ctx.error) && ctx.error != error_code::end_reached) return;
            if constexpr (!std::same_as<Number, U>) {
                if (value < static_cast<int>(std::numeric_limits<U>::lowest()) || value > static_cast<int>(std::numeric_limits<U>::max())) {
                    ctx.error = error_code::parse_number_failure;
                    return;
                }
            }
            *view.value = static_cast<T>(value);
        }
    }
};

template <typename T>
struct from<JSON, sculk::reflection::json::detail::float_view<T>> {
    template <auto Opts>
    static void op(auto view, is_context auto&& ctx, auto&& it, auto end) {
        parse<JSON>::op<Opts>(*view.value, ctx, it, end);
        if ((!bool(ctx.error) || ctx.error == error_code::end_reached) && !std::isfinite(*view.value)) ctx.error = error_code::parse_number_failure;
    }
};

template <typename T>
struct from<JSON, sculk::reflection::json::detail::sequence_view<T>> {
    template <auto Options>
    static void op(auto view, is_context auto&& ctx, auto&& it, auto end) {
        constexpr auto Opts = ws_handled_off<Options>();
        if constexpr (!check_ws_handled(Options)) {
            if (skip_ws<Opts>(ctx, it, end)) return;
        }
        if (match_invalid_end<'[', Opts>(ctx, it, end) || enter_depth(ctx)) return;
        using V            = std::remove_cv_t<T>;
        auto&       result = *view.value;
        std::size_t count  = 0;
        if (skip_ws<Opts>(ctx, it, end)) return;
        if (*it != ']') {
            while (true) {
                if constexpr (sculk::reflection::json::detail::sequence_traits<V>::dynamic) {
                    if (count == result.size()) result.emplace_back();
                } else if (count == result.size()) {
                    ctx.error = error_code::exceeded_static_array_size;
                    return;
                }
                decltype(auto) item = sculk::reflection::json::detail::adapt(result[count]);
                parse<JSON>::op<ws_handled<Opts>()>(item, ctx, it, end);
                if (bool(ctx.error) || skip_ws<Opts>(ctx, it, end)) return;
                ++count;
                if (*it == ']') break;
                if (match_invalid_end<',', Opts>(ctx, it, end) || skip_ws<Opts>(ctx, it, end)) return;
                if (*it == ']') {
                    ctx.error = error_code::syntax_error;
                    return;
                }
            }
        }
        if constexpr (sculk::reflection::json::detail::sequence_traits<V>::dynamic) {
            result.erase(result.begin() + static_cast<typename V::difference_type>(count), result.end());
        } else {
            if (count != result.size()) {
                ctx.error = error_code::invalid_length;
                return;
            }
        }
        ++it;
        --ctx.depth;
    }
};

template <typename T>
struct from<JSON, sculk::reflection::json::detail::optional_view<T>> {
    template <auto Opts>
    static void op(auto view, is_context auto&& ctx, auto&& it, auto end) {
        if constexpr (!check_ws_handled(Opts)) {
            if (skip_ws<Opts>(ctx, it, end)) return;
        }
        if (*it == 'n') {
            std::nullptr_t null{};
            parse<JSON>::op<ws_handled<Opts>()>(null, ctx, it, end);
            if (!bool(ctx.error) || ctx.error == error_code::end_reached) view.value->reset();
        } else {
            if (!*view.value) view.value->emplace();
            decltype(auto) item = sculk::reflection::json::detail::adapt(**view.value);
            parse<JSON>::op<ws_handled<Opts>()>(item, ctx, it, end);
        }
    }
};

template <typename T>
struct from<JSON, sculk::reflection::json::detail::map_view<T>> {
    template <auto Options>
    static void op(auto view, is_context auto&& ctx, auto&& it, auto end) {
        constexpr auto Opts = ws_handled_off<Options>();
        if constexpr (!check_ws_handled(Options)) {
            if (skip_ws<Opts>(ctx, it, end)) return;
        }
        if (match_invalid_end<'{', Opts>(ctx, it, end) || enter_depth(ctx)) return;
        using V  = std::remove_cv_t<T>;
        V result = [&] {
            if constexpr (requires { view.value->key_comp(); }) return V(view.value->key_comp(), view.value->get_allocator());
            else return V(0, view.value->hash_function(), view.value->key_eq(), view.value->get_allocator());
        }();
        if (skip_ws<Opts>(ctx, it, end)) return;
        if (*it != '}') {
            while (true) {
                std::string key;
                parse<JSON>::op<ws_handled<Opts>()>(key, ctx, it, end);
                if (bool(ctx.error) || skip_ws<Opts>(ctx, it, end)) return;
                if (match_invalid_end<':', Opts>(ctx, it, end) || skip_ws<Opts>(ctx, it, end)) return;
                auto [position, inserted] = result.try_emplace(std::move(key));
                if (!inserted) {
                    ctx.error = error_code::syntax_error;
                    return;
                }
                decltype(auto) item = sculk::reflection::json::detail::adapt(position->second);
                parse<JSON>::op<ws_handled<Opts>()>(item, ctx, it, end);
                if (bool(ctx.error) || skip_ws<Opts>(ctx, it, end)) return;
                if (*it == '}') break;
                if (match_invalid_end<',', Opts>(ctx, it, end) || skip_ws<Opts>(ctx, it, end)) return;
                if (*it == '}') {
                    ctx.error = error_code::syntax_error;
                    return;
                }
            }
        }
        ++it;
        --ctx.depth;
        *view.value = std::move(result);
    }
};

} // namespace glz

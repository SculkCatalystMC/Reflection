// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once

#include "sculk/reflection/detail/aggregate.hpp"
#include "sculk/reflection/renamed.hpp"
#include <glaze/json.hpp>

#include <array>
#include <concepts>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sculk::reflection::json::detail {

namespace aggregate = ::sculk::reflection::detail::aggregate::detail;

template <typename T>
struct renamed_traits {
    static constexpr bool value = false;
};
template <typename T, fixed_string Name>
struct renamed_traits<renamed<T, Name>> {
    static constexpr bool value = true;
};

template <typename T>
struct sequence_traits {
    static constexpr bool value = false;
};
template <typename T, typename A>
struct sequence_traits<std::vector<T, A>> {
    static constexpr bool value   = !std::same_as<T, bool>;
    static constexpr bool dynamic = true;
};
template <typename T, std::size_t N>
struct sequence_traits<std::array<T, N>> {
    static constexpr bool value   = true;
    static constexpr bool dynamic = false;
};

template <typename T>
struct optional_traits {
    static constexpr bool value = false;
};
template <typename T>
struct optional_traits<std::optional<T>> {
    static constexpr bool value = true;
};

template <typename T>
struct map_traits {
    static constexpr bool value = false;
};
template <typename V, typename C, typename A>
struct map_traits<std::map<std::string, V, C, A>> {
    static constexpr bool value = true;
};
template <typename V, typename H, typename E, typename A>
struct map_traits<std::unordered_map<std::string, V, H, E, A>> {
    static constexpr bool value = true;
};

template <typename T>
struct tuple_traits {
    static constexpr bool value = false;
};
template <typename... T>
struct tuple_traits<std::tuple<T...>> {
    static constexpr bool value = true;
};
template <typename A, typename B>
struct tuple_traits<std::pair<A, B>> {
    static constexpr bool value = true;
};
template <typename T>
struct vector_bool_traits {
    static constexpr bool value = false;
};
template <typename A>
struct vector_bool_traits<std::vector<bool, A>> {
    static constexpr bool value = true;
};

template <typename T>
struct object_view {
    T* value;
};
template <typename T>
struct sequence_view {
    T* value;
};
template <typename T>
struct optional_view {
    T* value;
};
template <typename T>
struct map_view {
    T* value;
};
template <typename T>
struct tuple_view {
    T* value;
};
template <typename T>
struct enum_view {
    T* value;
};
template <typename T>
struct float_view {
    T* value;
};

template <typename T>
decltype(auto) adapt(T& value) {
    using V = std::remove_cv_t<T>;
    if constexpr (renamed_traits<V>::value) {
        return adapt(value.storage());
    } else if constexpr (std::is_enum_v<V>) {
        return enum_view<T>{&value};
    } else if constexpr (std::is_floating_point_v<V>) {
        return float_view<T>{&value};
    } else if constexpr (sequence_traits<V>::value) {
        return sequence_view<T>{&value};
    } else if constexpr (optional_traits<V>::value) {
        return optional_view<T>{&value};
    } else if constexpr (map_traits<V>::value) {
        return map_view<T>{&value};
    } else if constexpr (tuple_traits<V>::value) {
        return tuple_view<T>{&value};
    } else if constexpr (std::is_aggregate_v<V> && std::is_class_v<V>) {
        return object_view<T>{&value};
    } else {
        static_assert(
            std::is_integral_v<V> || std::same_as<V, std::string> || std::same_as<V, std::nullptr_t> || vector_bool_traits<V>::value,
            "This type is not supported by JSON reflection"
        );
        return (value);
    }
}

template <typename T, std::size_t I>
using field_type = std::remove_cvref_t<decltype(*aggregate::pointer_at<I>(aggregate::fields(std::declval<T&>())))>;

template <typename T, std::size_t I>
consteval std::string_view field_name() {
    using V = field_type<T, I>;
    if constexpr (renamed_traits<V>::value) return V::view();
    else return aggregate::name<T, I>();
}

template <std::size_t I>
struct field_accessor {
    template <typename T>
    decltype(auto) operator()(object_view<T> view) const {
        auto fields = aggregate::fields(*view.value);
        return adapt(*aggregate::pointer_at<I>(fields));
    }
};

template <typename T, std::size_t... I>
consteval auto object_metadata(std::index_sequence<I...>) {
    constexpr std::array<std::string_view, sizeof...(I)> names{field_name<T, I>()...};
    static_assert(
        [](const auto& values) {
            for (std::size_t i = 0; i < values.size(); ++i)
                for (std::size_t j = 0; j < i; ++j)
                    if (values[i] == values[j]) return false;
            return true;
        }(names),
        "JSON reflection fields must have distinct names"
    );
    return std::apply([](auto... args) { return glz::object(args...); }, std::tuple_cat(std::tuple{field_name<T, I>(), field_accessor<I>{}}...));
}

template <std::size_t I>
struct tuple_accessor {
    template <typename T>
    decltype(auto) operator()(tuple_view<T> view) const {
        return adapt(std::get<I>(*view.value));
    }
};

template <std::size_t... I>
consteval auto tuple_metadata(std::index_sequence<I...>) {
    return glz::array(tuple_accessor<I>{}...);
}

} // namespace sculk::reflection::json::detail

namespace glz {

template <typename T>
struct meta<sculk::reflection::json::detail::object_view<T>> {
    using V = std::remove_cv_t<T>;
    static constexpr auto value =
        sculk::reflection::json::detail::object_metadata<V>(std::make_index_sequence<sculk::reflection::json::detail::aggregate::count<V>()>{});
};
template <typename T>
struct meta<sculk::reflection::json::detail::tuple_view<T>> {
    static constexpr auto value = sculk::reflection::json::detail::tuple_metadata(std::make_index_sequence<std::tuple_size_v<std::remove_cv_t<T>>>{});
};

} // namespace glz

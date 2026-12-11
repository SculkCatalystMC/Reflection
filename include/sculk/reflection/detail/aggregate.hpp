// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>

namespace sculk::reflection::detail::aggregate {
namespace detail {
inline constexpr std::size_t max_fields = 100;
template <typename T>
struct placeholder {
    template <typename U>
        requires(!std::is_same_v<std::remove_cvref_t<U>, T>)
    operator U() const; // NOLINT(google-explicit-constructor)
};
template <typename T, std::size_t... I>
consteval bool initializable(std::index_sequence<I...>) {
    return requires { T{(static_cast<void>(I), placeholder<T>{})...}; };
}
template <typename T, std::size_t N>
consteval std::size_t count_up() {
    if constexpr (N < max_fields) {
        if constexpr (initializable<T>(std::make_index_sequence<N + 1>{})) return count_up<T, N + 1>();
    }
    return N;
}
template <typename T, std::size_t N>
consteval std::size_t count_down() {
    if constexpr (initializable<T>(std::make_index_sequence<N>{})) return N;
    else if constexpr (N > 1) return count_down<T, N - 1>();
    else {
        static_assert(N != 1, "Unsupported aggregate fields");
        return 0;
    }
}
template <typename T>
consteval std::size_t count() {
    static_assert(std::is_aggregate_v<T> && !std::is_union_v<T> && !std::is_array_v<T>, "Expected non-union aggregate class");
    static_assert(!initializable<T>(std::make_index_sequence<max_fields + 1>{}), "Aggregate reflection supports at most 100 fields");
    if constexpr (initializable<T>(std::index_sequence<>{})) {
        constexpr auto n = count_up<T, 0>();
        static_assert(n != 0 || std::is_empty_v<T>, "Unsupported aggregate fields");
        return n;
    } else {
        return count_down<T, max_fields>();
    }
}
template <std::size_t I, typename T>
struct field_pointer {
    T* value;
};

template <typename Sequence, typename... T>
struct field_pointers;

template <std::size_t... I, typename... T>
struct field_pointers<std::index_sequence<I...>, T...> : field_pointer<I, T>... {};

template <typename... T>
constexpr auto pointers(T&... values) {
    return field_pointers<std::index_sequence_for<T...>, T...>{{std::addressof(values)}...};
}

template <std::size_t I, typename T>
constexpr T* pointer_at(const field_pointer<I, T>& value) {
    return value.value;
}
// Structured bindings require a separate decomposition for each supported arity.
#define SCULK_AGGREGATE_FIELDS_1   f0
#define SCULK_AGGREGATE_FIELDS_2   SCULK_AGGREGATE_FIELDS_1, f1
#define SCULK_AGGREGATE_FIELDS_3   SCULK_AGGREGATE_FIELDS_2, f2
#define SCULK_AGGREGATE_FIELDS_4   SCULK_AGGREGATE_FIELDS_3, f3
#define SCULK_AGGREGATE_FIELDS_5   SCULK_AGGREGATE_FIELDS_4, f4
#define SCULK_AGGREGATE_FIELDS_6   SCULK_AGGREGATE_FIELDS_5, f5
#define SCULK_AGGREGATE_FIELDS_7   SCULK_AGGREGATE_FIELDS_6, f6
#define SCULK_AGGREGATE_FIELDS_8   SCULK_AGGREGATE_FIELDS_7, f7
#define SCULK_AGGREGATE_FIELDS_9   SCULK_AGGREGATE_FIELDS_8, f8
#define SCULK_AGGREGATE_FIELDS_10  SCULK_AGGREGATE_FIELDS_9, f9
#define SCULK_AGGREGATE_FIELDS_11  SCULK_AGGREGATE_FIELDS_10, f10
#define SCULK_AGGREGATE_FIELDS_12  SCULK_AGGREGATE_FIELDS_11, f11
#define SCULK_AGGREGATE_FIELDS_13  SCULK_AGGREGATE_FIELDS_12, f12
#define SCULK_AGGREGATE_FIELDS_14  SCULK_AGGREGATE_FIELDS_13, f13
#define SCULK_AGGREGATE_FIELDS_15  SCULK_AGGREGATE_FIELDS_14, f14
#define SCULK_AGGREGATE_FIELDS_16  SCULK_AGGREGATE_FIELDS_15, f15
#define SCULK_AGGREGATE_FIELDS_17  SCULK_AGGREGATE_FIELDS_16, f16
#define SCULK_AGGREGATE_FIELDS_18  SCULK_AGGREGATE_FIELDS_17, f17
#define SCULK_AGGREGATE_FIELDS_19  SCULK_AGGREGATE_FIELDS_18, f18
#define SCULK_AGGREGATE_FIELDS_20  SCULK_AGGREGATE_FIELDS_19, f19
#define SCULK_AGGREGATE_FIELDS_21  SCULK_AGGREGATE_FIELDS_20, f20
#define SCULK_AGGREGATE_FIELDS_22  SCULK_AGGREGATE_FIELDS_21, f21
#define SCULK_AGGREGATE_FIELDS_23  SCULK_AGGREGATE_FIELDS_22, f22
#define SCULK_AGGREGATE_FIELDS_24  SCULK_AGGREGATE_FIELDS_23, f23
#define SCULK_AGGREGATE_FIELDS_25  SCULK_AGGREGATE_FIELDS_24, f24
#define SCULK_AGGREGATE_FIELDS_26  SCULK_AGGREGATE_FIELDS_25, f25
#define SCULK_AGGREGATE_FIELDS_27  SCULK_AGGREGATE_FIELDS_26, f26
#define SCULK_AGGREGATE_FIELDS_28  SCULK_AGGREGATE_FIELDS_27, f27
#define SCULK_AGGREGATE_FIELDS_29  SCULK_AGGREGATE_FIELDS_28, f28
#define SCULK_AGGREGATE_FIELDS_30  SCULK_AGGREGATE_FIELDS_29, f29
#define SCULK_AGGREGATE_FIELDS_31  SCULK_AGGREGATE_FIELDS_30, f30
#define SCULK_AGGREGATE_FIELDS_32  SCULK_AGGREGATE_FIELDS_31, f31
#define SCULK_AGGREGATE_FIELDS_33  SCULK_AGGREGATE_FIELDS_32, f32
#define SCULK_AGGREGATE_FIELDS_34  SCULK_AGGREGATE_FIELDS_33, f33
#define SCULK_AGGREGATE_FIELDS_35  SCULK_AGGREGATE_FIELDS_34, f34
#define SCULK_AGGREGATE_FIELDS_36  SCULK_AGGREGATE_FIELDS_35, f35
#define SCULK_AGGREGATE_FIELDS_37  SCULK_AGGREGATE_FIELDS_36, f36
#define SCULK_AGGREGATE_FIELDS_38  SCULK_AGGREGATE_FIELDS_37, f37
#define SCULK_AGGREGATE_FIELDS_39  SCULK_AGGREGATE_FIELDS_38, f38
#define SCULK_AGGREGATE_FIELDS_40  SCULK_AGGREGATE_FIELDS_39, f39
#define SCULK_AGGREGATE_FIELDS_41  SCULK_AGGREGATE_FIELDS_40, f40
#define SCULK_AGGREGATE_FIELDS_42  SCULK_AGGREGATE_FIELDS_41, f41
#define SCULK_AGGREGATE_FIELDS_43  SCULK_AGGREGATE_FIELDS_42, f42
#define SCULK_AGGREGATE_FIELDS_44  SCULK_AGGREGATE_FIELDS_43, f43
#define SCULK_AGGREGATE_FIELDS_45  SCULK_AGGREGATE_FIELDS_44, f44
#define SCULK_AGGREGATE_FIELDS_46  SCULK_AGGREGATE_FIELDS_45, f45
#define SCULK_AGGREGATE_FIELDS_47  SCULK_AGGREGATE_FIELDS_46, f46
#define SCULK_AGGREGATE_FIELDS_48  SCULK_AGGREGATE_FIELDS_47, f47
#define SCULK_AGGREGATE_FIELDS_49  SCULK_AGGREGATE_FIELDS_48, f48
#define SCULK_AGGREGATE_FIELDS_50  SCULK_AGGREGATE_FIELDS_49, f49
#define SCULK_AGGREGATE_FIELDS_51  SCULK_AGGREGATE_FIELDS_50, f50
#define SCULK_AGGREGATE_FIELDS_52  SCULK_AGGREGATE_FIELDS_51, f51
#define SCULK_AGGREGATE_FIELDS_53  SCULK_AGGREGATE_FIELDS_52, f52
#define SCULK_AGGREGATE_FIELDS_54  SCULK_AGGREGATE_FIELDS_53, f53
#define SCULK_AGGREGATE_FIELDS_55  SCULK_AGGREGATE_FIELDS_54, f54
#define SCULK_AGGREGATE_FIELDS_56  SCULK_AGGREGATE_FIELDS_55, f55
#define SCULK_AGGREGATE_FIELDS_57  SCULK_AGGREGATE_FIELDS_56, f56
#define SCULK_AGGREGATE_FIELDS_58  SCULK_AGGREGATE_FIELDS_57, f57
#define SCULK_AGGREGATE_FIELDS_59  SCULK_AGGREGATE_FIELDS_58, f58
#define SCULK_AGGREGATE_FIELDS_60  SCULK_AGGREGATE_FIELDS_59, f59
#define SCULK_AGGREGATE_FIELDS_61  SCULK_AGGREGATE_FIELDS_60, f60
#define SCULK_AGGREGATE_FIELDS_62  SCULK_AGGREGATE_FIELDS_61, f61
#define SCULK_AGGREGATE_FIELDS_63  SCULK_AGGREGATE_FIELDS_62, f62
#define SCULK_AGGREGATE_FIELDS_64  SCULK_AGGREGATE_FIELDS_63, f63
#define SCULK_AGGREGATE_FIELDS_65  SCULK_AGGREGATE_FIELDS_64, f64
#define SCULK_AGGREGATE_FIELDS_66  SCULK_AGGREGATE_FIELDS_65, f65
#define SCULK_AGGREGATE_FIELDS_67  SCULK_AGGREGATE_FIELDS_66, f66
#define SCULK_AGGREGATE_FIELDS_68  SCULK_AGGREGATE_FIELDS_67, f67
#define SCULK_AGGREGATE_FIELDS_69  SCULK_AGGREGATE_FIELDS_68, f68
#define SCULK_AGGREGATE_FIELDS_70  SCULK_AGGREGATE_FIELDS_69, f69
#define SCULK_AGGREGATE_FIELDS_71  SCULK_AGGREGATE_FIELDS_70, f70
#define SCULK_AGGREGATE_FIELDS_72  SCULK_AGGREGATE_FIELDS_71, f71
#define SCULK_AGGREGATE_FIELDS_73  SCULK_AGGREGATE_FIELDS_72, f72
#define SCULK_AGGREGATE_FIELDS_74  SCULK_AGGREGATE_FIELDS_73, f73
#define SCULK_AGGREGATE_FIELDS_75  SCULK_AGGREGATE_FIELDS_74, f74
#define SCULK_AGGREGATE_FIELDS_76  SCULK_AGGREGATE_FIELDS_75, f75
#define SCULK_AGGREGATE_FIELDS_77  SCULK_AGGREGATE_FIELDS_76, f76
#define SCULK_AGGREGATE_FIELDS_78  SCULK_AGGREGATE_FIELDS_77, f77
#define SCULK_AGGREGATE_FIELDS_79  SCULK_AGGREGATE_FIELDS_78, f78
#define SCULK_AGGREGATE_FIELDS_80  SCULK_AGGREGATE_FIELDS_79, f79
#define SCULK_AGGREGATE_FIELDS_81  SCULK_AGGREGATE_FIELDS_80, f80
#define SCULK_AGGREGATE_FIELDS_82  SCULK_AGGREGATE_FIELDS_81, f81
#define SCULK_AGGREGATE_FIELDS_83  SCULK_AGGREGATE_FIELDS_82, f82
#define SCULK_AGGREGATE_FIELDS_84  SCULK_AGGREGATE_FIELDS_83, f83
#define SCULK_AGGREGATE_FIELDS_85  SCULK_AGGREGATE_FIELDS_84, f84
#define SCULK_AGGREGATE_FIELDS_86  SCULK_AGGREGATE_FIELDS_85, f85
#define SCULK_AGGREGATE_FIELDS_87  SCULK_AGGREGATE_FIELDS_86, f86
#define SCULK_AGGREGATE_FIELDS_88  SCULK_AGGREGATE_FIELDS_87, f87
#define SCULK_AGGREGATE_FIELDS_89  SCULK_AGGREGATE_FIELDS_88, f88
#define SCULK_AGGREGATE_FIELDS_90  SCULK_AGGREGATE_FIELDS_89, f89
#define SCULK_AGGREGATE_FIELDS_91  SCULK_AGGREGATE_FIELDS_90, f90
#define SCULK_AGGREGATE_FIELDS_92  SCULK_AGGREGATE_FIELDS_91, f91
#define SCULK_AGGREGATE_FIELDS_93  SCULK_AGGREGATE_FIELDS_92, f92
#define SCULK_AGGREGATE_FIELDS_94  SCULK_AGGREGATE_FIELDS_93, f93
#define SCULK_AGGREGATE_FIELDS_95  SCULK_AGGREGATE_FIELDS_94, f94
#define SCULK_AGGREGATE_FIELDS_96  SCULK_AGGREGATE_FIELDS_95, f95
#define SCULK_AGGREGATE_FIELDS_97  SCULK_AGGREGATE_FIELDS_96, f96
#define SCULK_AGGREGATE_FIELDS_98  SCULK_AGGREGATE_FIELDS_97, f97
#define SCULK_AGGREGATE_FIELDS_99  SCULK_AGGREGATE_FIELDS_98, f98
#define SCULK_AGGREGATE_FIELDS_100 SCULK_AGGREGATE_FIELDS_99, f99
#define SCULK_AGGREGATE_BIND(N)                                                                                                                      \
    else if constexpr (count_v == (N)) {                                                                                                             \
        auto& [SCULK_AGGREGATE_FIELDS_##N] = value;                                                                                                  \
        return pointers(SCULK_AGGREGATE_FIELDS_##N);                                                                                                 \
    }
template <typename T>
constexpr auto fields(T& value) {
    constexpr auto count_v = count<std::remove_cv_t<T>>();
    if constexpr (count_v == 0) return pointers();
    SCULK_AGGREGATE_BIND(1)
    SCULK_AGGREGATE_BIND(2)
    SCULK_AGGREGATE_BIND(3)
    SCULK_AGGREGATE_BIND(4)
    SCULK_AGGREGATE_BIND(5)
    SCULK_AGGREGATE_BIND(6)
    SCULK_AGGREGATE_BIND(7)
    SCULK_AGGREGATE_BIND(8)
    SCULK_AGGREGATE_BIND(9)
    SCULK_AGGREGATE_BIND(10)
    SCULK_AGGREGATE_BIND(11)
    SCULK_AGGREGATE_BIND(12)
    SCULK_AGGREGATE_BIND(13)
    SCULK_AGGREGATE_BIND(14)
    SCULK_AGGREGATE_BIND(15)
    SCULK_AGGREGATE_BIND(16)
    SCULK_AGGREGATE_BIND(17)
    SCULK_AGGREGATE_BIND(18)
    SCULK_AGGREGATE_BIND(19)
    SCULK_AGGREGATE_BIND(20)
    SCULK_AGGREGATE_BIND(21)
    SCULK_AGGREGATE_BIND(22)
    SCULK_AGGREGATE_BIND(23)
    SCULK_AGGREGATE_BIND(24)
    SCULK_AGGREGATE_BIND(25)
    SCULK_AGGREGATE_BIND(26)
    SCULK_AGGREGATE_BIND(27)
    SCULK_AGGREGATE_BIND(28)
    SCULK_AGGREGATE_BIND(29)
    SCULK_AGGREGATE_BIND(30)
    SCULK_AGGREGATE_BIND(31)
    SCULK_AGGREGATE_BIND(32)
    SCULK_AGGREGATE_BIND(33)
    SCULK_AGGREGATE_BIND(34)
    SCULK_AGGREGATE_BIND(35)
    SCULK_AGGREGATE_BIND(36)
    SCULK_AGGREGATE_BIND(37)
    SCULK_AGGREGATE_BIND(38)
    SCULK_AGGREGATE_BIND(39)
    SCULK_AGGREGATE_BIND(40)
    SCULK_AGGREGATE_BIND(41)
    SCULK_AGGREGATE_BIND(42)
    SCULK_AGGREGATE_BIND(43)
    SCULK_AGGREGATE_BIND(44)
    SCULK_AGGREGATE_BIND(45)
    SCULK_AGGREGATE_BIND(46)
    SCULK_AGGREGATE_BIND(47)
    SCULK_AGGREGATE_BIND(48)
    SCULK_AGGREGATE_BIND(49)
    SCULK_AGGREGATE_BIND(50)
    SCULK_AGGREGATE_BIND(51)
    SCULK_AGGREGATE_BIND(52)
    SCULK_AGGREGATE_BIND(53)
    SCULK_AGGREGATE_BIND(54)
    SCULK_AGGREGATE_BIND(55)
    SCULK_AGGREGATE_BIND(56)
    SCULK_AGGREGATE_BIND(57)
    SCULK_AGGREGATE_BIND(58)
    SCULK_AGGREGATE_BIND(59)
    SCULK_AGGREGATE_BIND(60)
    SCULK_AGGREGATE_BIND(61)
    SCULK_AGGREGATE_BIND(62)
    SCULK_AGGREGATE_BIND(63)
    SCULK_AGGREGATE_BIND(64)
    SCULK_AGGREGATE_BIND(65)
    SCULK_AGGREGATE_BIND(66)
    SCULK_AGGREGATE_BIND(67)
    SCULK_AGGREGATE_BIND(68)
    SCULK_AGGREGATE_BIND(69)
    SCULK_AGGREGATE_BIND(70)
    SCULK_AGGREGATE_BIND(71)
    SCULK_AGGREGATE_BIND(72)
    SCULK_AGGREGATE_BIND(73)
    SCULK_AGGREGATE_BIND(74)
    SCULK_AGGREGATE_BIND(75)
    SCULK_AGGREGATE_BIND(76)
    SCULK_AGGREGATE_BIND(77)
    SCULK_AGGREGATE_BIND(78)
    SCULK_AGGREGATE_BIND(79)
    SCULK_AGGREGATE_BIND(80)
    SCULK_AGGREGATE_BIND(81)
    SCULK_AGGREGATE_BIND(82)
    SCULK_AGGREGATE_BIND(83)
    SCULK_AGGREGATE_BIND(84)
    SCULK_AGGREGATE_BIND(85)
    SCULK_AGGREGATE_BIND(86)
    SCULK_AGGREGATE_BIND(87)
    SCULK_AGGREGATE_BIND(88)
    SCULK_AGGREGATE_BIND(89)
    SCULK_AGGREGATE_BIND(90)
    SCULK_AGGREGATE_BIND(91)
    SCULK_AGGREGATE_BIND(92)
    SCULK_AGGREGATE_BIND(93)
    SCULK_AGGREGATE_BIND(94)
    SCULK_AGGREGATE_BIND(95)
    SCULK_AGGREGATE_BIND(96)
    SCULK_AGGREGATE_BIND(97)
    SCULK_AGGREGATE_BIND(98)
    SCULK_AGGREGATE_BIND(99)
    SCULK_AGGREGATE_BIND(100)
    else { static_assert(count_v <= 100, "Aggregate reflection supports at most 100 fields"); }
}
#undef SCULK_AGGREGATE_BIND
#undef SCULK_AGGREGATE_FIELDS_1
#undef SCULK_AGGREGATE_FIELDS_2
#undef SCULK_AGGREGATE_FIELDS_3
#undef SCULK_AGGREGATE_FIELDS_4
#undef SCULK_AGGREGATE_FIELDS_5
#undef SCULK_AGGREGATE_FIELDS_6
#undef SCULK_AGGREGATE_FIELDS_7
#undef SCULK_AGGREGATE_FIELDS_8
#undef SCULK_AGGREGATE_FIELDS_9
#undef SCULK_AGGREGATE_FIELDS_10
#undef SCULK_AGGREGATE_FIELDS_11
#undef SCULK_AGGREGATE_FIELDS_12
#undef SCULK_AGGREGATE_FIELDS_13
#undef SCULK_AGGREGATE_FIELDS_14
#undef SCULK_AGGREGATE_FIELDS_15
#undef SCULK_AGGREGATE_FIELDS_16
#undef SCULK_AGGREGATE_FIELDS_17
#undef SCULK_AGGREGATE_FIELDS_18
#undef SCULK_AGGREGATE_FIELDS_19
#undef SCULK_AGGREGATE_FIELDS_20
#undef SCULK_AGGREGATE_FIELDS_21
#undef SCULK_AGGREGATE_FIELDS_22
#undef SCULK_AGGREGATE_FIELDS_23
#undef SCULK_AGGREGATE_FIELDS_24
#undef SCULK_AGGREGATE_FIELDS_25
#undef SCULK_AGGREGATE_FIELDS_26
#undef SCULK_AGGREGATE_FIELDS_27
#undef SCULK_AGGREGATE_FIELDS_28
#undef SCULK_AGGREGATE_FIELDS_29
#undef SCULK_AGGREGATE_FIELDS_30
#undef SCULK_AGGREGATE_FIELDS_31
#undef SCULK_AGGREGATE_FIELDS_32
#undef SCULK_AGGREGATE_FIELDS_33
#undef SCULK_AGGREGATE_FIELDS_34
#undef SCULK_AGGREGATE_FIELDS_35
#undef SCULK_AGGREGATE_FIELDS_36
#undef SCULK_AGGREGATE_FIELDS_37
#undef SCULK_AGGREGATE_FIELDS_38
#undef SCULK_AGGREGATE_FIELDS_39
#undef SCULK_AGGREGATE_FIELDS_40
#undef SCULK_AGGREGATE_FIELDS_41
#undef SCULK_AGGREGATE_FIELDS_42
#undef SCULK_AGGREGATE_FIELDS_43
#undef SCULK_AGGREGATE_FIELDS_44
#undef SCULK_AGGREGATE_FIELDS_45
#undef SCULK_AGGREGATE_FIELDS_46
#undef SCULK_AGGREGATE_FIELDS_47
#undef SCULK_AGGREGATE_FIELDS_48
#undef SCULK_AGGREGATE_FIELDS_49
#undef SCULK_AGGREGATE_FIELDS_50
#undef SCULK_AGGREGATE_FIELDS_51
#undef SCULK_AGGREGATE_FIELDS_52
#undef SCULK_AGGREGATE_FIELDS_53
#undef SCULK_AGGREGATE_FIELDS_54
#undef SCULK_AGGREGATE_FIELDS_55
#undef SCULK_AGGREGATE_FIELDS_56
#undef SCULK_AGGREGATE_FIELDS_57
#undef SCULK_AGGREGATE_FIELDS_58
#undef SCULK_AGGREGATE_FIELDS_59
#undef SCULK_AGGREGATE_FIELDS_60
#undef SCULK_AGGREGATE_FIELDS_61
#undef SCULK_AGGREGATE_FIELDS_62
#undef SCULK_AGGREGATE_FIELDS_63
#undef SCULK_AGGREGATE_FIELDS_64
#undef SCULK_AGGREGATE_FIELDS_65
#undef SCULK_AGGREGATE_FIELDS_66
#undef SCULK_AGGREGATE_FIELDS_67
#undef SCULK_AGGREGATE_FIELDS_68
#undef SCULK_AGGREGATE_FIELDS_69
#undef SCULK_AGGREGATE_FIELDS_70
#undef SCULK_AGGREGATE_FIELDS_71
#undef SCULK_AGGREGATE_FIELDS_72
#undef SCULK_AGGREGATE_FIELDS_73
#undef SCULK_AGGREGATE_FIELDS_74
#undef SCULK_AGGREGATE_FIELDS_75
#undef SCULK_AGGREGATE_FIELDS_76
#undef SCULK_AGGREGATE_FIELDS_77
#undef SCULK_AGGREGATE_FIELDS_78
#undef SCULK_AGGREGATE_FIELDS_79
#undef SCULK_AGGREGATE_FIELDS_80
#undef SCULK_AGGREGATE_FIELDS_81
#undef SCULK_AGGREGATE_FIELDS_82
#undef SCULK_AGGREGATE_FIELDS_83
#undef SCULK_AGGREGATE_FIELDS_84
#undef SCULK_AGGREGATE_FIELDS_85
#undef SCULK_AGGREGATE_FIELDS_86
#undef SCULK_AGGREGATE_FIELDS_87
#undef SCULK_AGGREGATE_FIELDS_88
#undef SCULK_AGGREGATE_FIELDS_89
#undef SCULK_AGGREGATE_FIELDS_90
#undef SCULK_AGGREGATE_FIELDS_91
#undef SCULK_AGGREGATE_FIELDS_92
#undef SCULK_AGGREGATE_FIELDS_93
#undef SCULK_AGGREGATE_FIELDS_94
#undef SCULK_AGGREGATE_FIELDS_95
#undef SCULK_AGGREGATE_FIELDS_96
#undef SCULK_AGGREGATE_FIELDS_97
#undef SCULK_AGGREGATE_FIELDS_98
#undef SCULK_AGGREGATE_FIELDS_99
#undef SCULK_AGGREGATE_FIELDS_100

// The object is only used to form compile-time member addresses; it is never evaluated.
template <typename T>
struct holder {
    static T object;
};
template <typename T>
struct address_wrapper {
    T value;
};
template <typename T>
address_wrapper(T) -> address_wrapper<T>;
template <typename T, auto Pointer>
consteval std::string_view signature() {
#if defined(__clang__) || defined(__GNUC__)
    return __PRETTY_FUNCTION__;
#elif defined(_MSC_VER)
    return __FUNCSIG__;
#else
    static_assert(sizeof(T) == 0, "Unsupported compiler for field names");
#endif
}
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wundefined-var-template"
#endif
template <typename T, std::size_t I>
consteval std::string_view name() {
#if defined(__clang__)
    constexpr auto s = signature<T, address_wrapper{pointer_at<I>(fields(holder<T>::object))}>();
#else
    constexpr auto s = signature<T, pointer_at<I>(fields(holder<T>::object))>();
#endif
#if defined(_MSC_VER) && !defined(__clang__)
    constexpr auto delimiter = s.rfind("->");
    constexpr auto length    = 2;
#else
    constexpr auto delimiter = s.rfind('.');
    constexpr auto length    = 1;
#endif
    static_assert(delimiter != std::string_view::npos, "Unsupported compiler field name signature");
    constexpr auto begin = delimiter + length;
    constexpr auto end   = s.find_first_of(")>}]; ", begin);
    static_assert(end != std::string_view::npos && end > begin, "Invalid compiler field name");
    constexpr auto qualified = s.substr(begin, end - begin);
    constexpr auto scope     = qualified.rfind("::");
    constexpr auto result    = scope == std::string_view::npos ? qualified : qualified.substr(scope + 2);
    constexpr bool valid     = [](std::string_view text) {
        if (text.empty()) return false;
        if (text.front() >= '0' && text.front() <= '9') return false;
        return std::ranges::all_of(text, [](unsigned char c) {
            return c >= 128 || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        });
    }(result);
    static_assert(valid, "Invalid compiler field name");
    return result;
}
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
struct name_check {
    int field;
};
static_assert(name<name_check, 0>() == "field", "Compiler field name extraction is not supported");
template <typename T, typename F, std::size_t... I>
constexpr void visit(T&& value, F&& func, std::index_sequence<I...>) {
    if constexpr (sizeof...(I) > 0) {
        auto tuple = fields(value);
        auto call  = [&]<std::size_t J>() {
            auto&& field     = *pointer_at<J>(tuple);
            auto&& forwarded = [&]() -> decltype(auto) {
                if constexpr (std::is_rvalue_reference_v<T&&>) return std::move(field);
                else return (field);
            }();
            using index = std::integral_constant<std::size_t, J>;
            if constexpr (std::is_invocable_v<F&, std::string_view, decltype(forwarded), index>)
                std::invoke(func, name<std::remove_cvref_t<T>, J>(), std::forward<decltype(forwarded)>(forwarded), index{});
            else std::invoke(func, name<std::remove_cvref_t<T>, J>(), std::forward<decltype(forwarded)>(forwarded));
        };
        (call.template operator()<I>(), ...);
    }
}
} // namespace detail
template <typename T, typename F>
constexpr void for_each_field_with_name(T&& value, F&& func) {
    detail::visit(std::forward<T>(value), std::forward<F>(func), std::make_index_sequence<detail::count<std::remove_cvref_t<T>>()>{});
}
} // namespace sculk::reflection::detail::aggregate

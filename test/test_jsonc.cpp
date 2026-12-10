// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#include "sculk/reflection/jsonc/reflection.hpp"
#include "tests.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <list>
#include <map>
#include <new>
#include <set>
#include <variant>
#include <vector>

namespace r = sculk::reflection;
namespace j = sculk::reflection::jsonc;

struct NumberText {
    std::string value;
};
struct ThrowingValue {
    // NOLINTNEXTLINE(google-explicit-constructor)
    operator std::string() const { throw std::bad_alloc(); }
};
struct ThrowingNumber {};
namespace sculk::reflection::jsonc {
template <>
struct serializer<NumberText> {
    static std::string               to_any_number(const NumberText& n) { return n.value; }
    static std::optional<NumberText> from_any_number(std::string_view n) { return NumberText{std::string(n)}; }
};
template <>
struct serializer<ThrowingNumber> {
    static double                        to_float(const ThrowingNumber&) { throw std::bad_alloc(); }
    static std::optional<ThrowingNumber> from_float(double) { return ThrowingNumber{}; }
};
} // namespace sculk::reflection::jsonc

enum class Choice { first, second };
enum Unscoped { unscoped_zero, unscoped_one };
enum class Bounds { below = -129, low = -128, high = 127, above = 128 };
enum class CharEnum : char { letter = 65 };
enum class BoolEnum : bool { no = false, yes = true };
enum class Extended { named = 1000, value = 1001 };
enum class Wide : std::uint64_t { big = 1ULL << 63 };
enum class Flags : std::uint64_t { none = 0, read = 1, write = 2, high = 1ULL << 63 };
enum class SignedFlags : int { low = 1, high = std::numeric_limits<int>::min() };
enum class TinyFlags : unsigned char { low = 1, high = 128 };
enum class Named { large = 5000, other = -9000 };
enum class Overlay { first = 0, second = 1, third = 2, outside = 1000 };
enum class PartialFlags : unsigned { read = 1, write = 2, execute = 4, both = 3 };

template <>
struct sculk::reflection::enum_traits<Extended> : sculk::reflection::enum_defaults {
    static constexpr int  min     = 1000;
    static constexpr int  max     = 1002;
    static constexpr auto entries = std::array{
        std::pair{Extended::named, std::string_view{"custom_name"}}
    };
};
template <>
struct sculk::reflection::enum_traits<Wide> : sculk::reflection::enum_defaults {
    static constexpr auto entries = std::array{
        std::pair{Wide::big, std::string_view{"big"}}
    };
};
template <>
struct sculk::reflection::enum_traits<Flags> : sculk::reflection::enum_defaults {
    static constexpr bool is_flags = true;
};
template <>
struct sculk::reflection::enum_traits<SignedFlags> : sculk::reflection::enum_defaults {
    static constexpr bool is_flags = true;
};
template <>
struct sculk::reflection::enum_traits<TinyFlags> : sculk::reflection::enum_defaults {
    static constexpr bool is_flags = true;
};
template <>
struct sculk::reflection::enum_traits<Named> : sculk::reflection::enum_defaults {
    static constexpr auto entries = std::array{
        std::pair{Named::large, std::string_view{"large"}},
        std::pair{Named::other, std::string_view{"other"}}
    };
};
template <>
struct sculk::reflection::enum_traits<Overlay> : sculk::reflection::enum_defaults {
    static constexpr auto entries = std::array{
        std::pair{Overlay::first,   std::string_view{"custom"}},
        std::pair{Overlay::outside, std::string_view{"SECOND"}}
    };
};
template <>
struct sculk::reflection::enum_traits<PartialFlags> : sculk::reflection::enum_defaults {
    static constexpr bool is_flags = true;
    static constexpr auto entries  = std::array{
        std::pair{PartialFlags::read, std::string_view{"r"}   },
        std::pair{PartialFlags::both, std::string_view{"both"}}
    };
};
struct Settings {
    r::annotated<int, "comment">            count{5};
    r::renamed<std::string, "display-name"> name{"example"};
    std::vector<int>                        values{1, 2, 3};
    std::list<int>                          list{4, 5};
    std::set<int>                           set{6, 7};
    std::map<int, std::string>              labels{
        {12, "twelve"}
    };
    std::optional<int>                                    optional{7};
    std::variant<bool, int, double>                       variant{2.5};
    std::array<int, 2>                                    pair{4, 9};
    Choice                                                choice{Choice::second};
    NumberText                                            number{"123456789012345678901234567890"};
    std::vector<sculk::jsonc::ordered_jsonc::object_type> json_objects;
};

struct Listener {
    int  calls{};
    void call(int) { ++calls; }
};
struct Two {
    int first{};
    int second{};
};
struct PatchInner {
    int x{1};
    int y{2};
};
struct PatchSettings {
    PatchInner         nested{};
    std::vector<int>   values{1, 2};
    std::optional<int> optional{7};
};
struct EmptyAggregate {};
struct NonDefaultField {
    explicit NonDefaultField(int value) : value(value) {}
    int value;
};
struct RequiredFields {
    NonDefaultField first;
    int             second;
};
#define REFLECTION_TEST_TEN_FIELDS(N)                                                                                                                \
    int f##N##0 {}, f##N##1 {}, f##N##2 {}, f##N##3 {}, f##N##4 {}, f##N##5 {}, f##N##6 {}, f##N##7 {}, f##N##8 {}, f##N##9 {};
struct HundredFields {
    REFLECTION_TEST_TEN_FIELDS(0)
    REFLECTION_TEST_TEN_FIELDS(1)
    REFLECTION_TEST_TEN_FIELDS(2)
    REFLECTION_TEST_TEN_FIELDS(3)
    REFLECTION_TEST_TEN_FIELDS(4)
    REFLECTION_TEST_TEN_FIELDS(5)
    REFLECTION_TEST_TEN_FIELDS(6)
    REFLECTION_TEST_TEN_FIELDS(7)
    REFLECTION_TEST_TEN_FIELDS(8)
    REFLECTION_TEST_TEN_FIELDS(9)
};
#undef REFLECTION_TEST_TEN_FIELDS

static_assert(!noexcept(std::declval<r::fixed_string<4>>().operator std::string()));
static_assert(noexcept(std::declval<r::fixed_string<4>>().view()));
static_assert(!noexcept(std::declval<r::annotated<ThrowingValue>>().operator std::string()));
static_assert(!noexcept(std::declval<r::renamed<ThrowingValue, "x">>().operator std::string()));
static_assert((r::fixed_string{"ab"} + r::fixed_string{"cd"}).view() == "abcd");
static_assert(std::is_convertible_v<int, r::annotated<int>>);
static_assert(std::is_convertible_v<int, r::ranged<int>>);
static_assert(std::is_convertible_v<r::annotated<int>, int>);
static_assert(r::string_utils::str_to_enum<Choice>("SECOND") == Choice::second);

namespace {
int failures = 0;
#define CHECK(expr)                                                                                                                                  \
    do {                                                                                                                                             \
        if (!(expr)) {                                                                                                                               \
            std::cerr << __FILE__ << ':' << __LINE__ << ": " << #expr << '\n';                                                                       \
            ++failures;                                                                                                                              \
        }                                                                                                                                            \
    } while (false)

template <bool O, bool A>
void round_trip() {
    Settings input;
    input.json_objects.emplace_back();
    input.json_objects.back()["value"] = 13;
    auto encoded                       = j::serialize<O, A>(input);
    CHECK(encoded.has_value());
    if (!encoded) { return; }
    auto text = encoded->dump();
    CHECK(text.has_value());
    if (!text) { return; }
    using J     = j::detail::basic_jsonc<O, A>;
    auto parsed = J::parse_full(*text);
    CHECK(parsed.has_value());
    if (!parsed) { return; }
    Settings result;
    result.values.clear();
    result.labels.clear();
    auto decoded = j::deserialize<O, A>(result, *parsed);
    CHECK(decoded.has_value());
    if (!decoded) {
        std::cerr << decoded.error() << '\n';
        return;
    }
    CHECK(*result.count == 5);
    CHECK(*result.name == "example");
    CHECK(result.values == input.values);
    CHECK(result.list == input.list);
    CHECK(result.set == input.set);
    CHECK(result.labels == input.labels);
    CHECK(result.optional == input.optional);
    CHECK(result.variant == input.variant);
    CHECK(result.pair == input.pair);
    CHECK(result.choice == input.choice);
    CHECK(result.number.value == input.number.value);
    CHECK(result.json_objects.size() == 1);
    if (result.json_objects.size() == 1) {
        const auto& object = result.json_objects.front();
        auto        value  = object["value"];
        CHECK(value.has_value());
        if (value) {
            auto number = value->get().get<int>();
            CHECK(number && *number == 13);
        }
    }
    if constexpr (A) { CHECK(result.count.has_comments()); }
}

template <bool O, bool A>
void merge_integration() {
    using J             = j::detail::basic_jsonc<O, A>;
    auto encoded        = j::serialize<O, A>(PatchSettings{});
    auto patch          = J::parse_full(R"({"nested":{"x":null,"y":9},"values":[3],"optional":null})");
    auto expected_patch = J::parse_full(R"({"nested":{"y":9},"values":[3]})");
    CHECK(encoded && patch && expected_patch);
    if (!encoded || !patch || !expected_patch) { return; }

    auto merged = *encoded;
    merged.merge_patch(*patch);
    CHECK(merged == *expected_patch);
    PatchSettings patched;
    auto          result = j::deserialize<O, A>(patched, merged);
    CHECK(result.has_value());
    CHECK(patched.nested.x == 1 && patched.nested.y == 9);
    CHECK(patched.values == std::vector<int>{3});
    CHECK(patched.optional == 7);

    auto expected_deep = J::parse_full(R"({"nested":{"x":null,"y":9},"values":[1,2,3],"optional":null})");
    CHECK(expected_deep.has_value());
    if (!expected_deep) { return; }
    encoded->deep_merge(*patch, true);
    auto dumped = encoded->dump();
    CHECK(dumped.has_value());
    if (!dumped) { return; }
    auto normalized = J::parse_full(*dumped);
    CHECK(normalized && *normalized == *expected_deep);
}

void errors() {
    using J             = sculk::jsonc::ordered_jsonc;
    auto invalid_number = j::serialize(NumberText{"not a number"});
    CHECK(!invalid_number);
    CHECK(!j::serialize(std::numeric_limits<double>::infinity()));
    r::annotated<ThrowingValue> throwing;
    bool                        propagated = false;
    try {
        (void)throwing.operator std::string();
    } catch (const std::bad_alloc&) { propagated = true; }
    CHECK(propagated);
    propagated = false;
    try {
        auto result = j::serialize(ThrowingNumber{});
        CHECK(!result);
    } catch (const std::bad_alloc&) { propagated = true; }
    CHECK(propagated);
    auto invalid = J::parse_full("{\"a\": 1} trailing");
    CHECK(!invalid);
    if (!invalid) { CHECK(!invalid.error().message().empty()); }
    int  number   = 11;
    auto overflow = J::parse_full("999999999999999999999999999999");
    CHECK(overflow.has_value());
    if (overflow) {
        CHECK(!j::deserialize(number, *overflow));
        CHECK(number == 11);
    }
    auto     negative        = J::parse_full("-1");
    unsigned unsigned_number = 9;
    if (negative) {
        CHECK(!j::deserialize(unsigned_number, *negative));
        CHECK(unsigned_number == 9);
    }
    auto                         wrong = J::parse_full("\"not a number\"");
    r::dispatcher<int, Listener> dispatch{4};
    if (wrong) {
        CHECK(!j::deserialize(dispatch, *wrong));
        CHECK(dispatch.listener().calls == 0);
    }
    auto valid = J::parse_full("12");
    if (valid) {
        CHECK(j::deserialize(dispatch, *valid));
        CHECK(dispatch.listener().calls == 1);
    }
    auto             array = J::parse_full("[1,\"bad\"]");
    std::vector<int> values{42};
    if (array) {
        CHECK(!j::deserialize(values, *array));
        CHECK(values == std::vector<int>{42});
    }
    auto     object = J::parse_full(R"({"values": [1,"bad"]})");
    Settings settings;
    if (object) {
        auto result = j::deserialize(settings, *object);
        CHECK(!result);
        if (!result) { CHECK(result.error().find("values") != std::string::npos); }
    }
    auto                       collision = J::parse_full(R"({"1":"a","01":"b"})");
    std::map<int, std::string> map{
        {7, "unchanged"}
    };
    if (collision) {
        CHECK(!j::deserialize(map, *collision));
        CHECK(map.size() == 1 && map.at(7) == "unchanged");
    }
    auto same_name = [](std::string_view) -> std::string { return "duplicate"; };
    CHECK(!j::serialize(settings, same_name));
    auto one_key = J::parse_full("{\"duplicate\": 1}");
    if (one_key) {
        auto two_names = [](std::string_view) -> std::string { return "duplicate"; };
        Two  two;
        CHECK(!j::deserialize(two, *one_key, two_names));
    }
    r::ranged<double> negative_range{-2.0};
    CHECK(*negative_range == -2.0);
    r::renamed<std::string, "alias"> renamed{"hello"};
    CHECK(std::format("{}", renamed) == "hello");
}

void utility_tests() {
    CHECK(r::string_utils::to_snake_case("HTTPServerName") == "http-server-name");
    CHECK(r::string_utils::to_pascal_case("hello-world") == "HelloWorld");
    CHECK(r::string_utils::to_camel_case("hello-world") == "helloWorld");
    const std::string high_byte(1, static_cast<char>(0xff));
    CHECK(r::string_utils::to_snake_case(high_byte) == high_byte);
    CHECK(r::string_utils::to_pascal_case(high_byte) == high_byte);
    r::annotated<int, "first", "second"> value{1};
    value.remove_comment(0);
    value.remove_comment(5);
    CHECK(value.get_comments().size() == 1 && value.get_comments().front() == "second");
}

void aggregate_tests() {
    EmptyAggregate empty;
    std::size_t    count = 0;
    r::pfr::for_each_field_with_name(empty, [&](auto, auto&) { ++count; });
    CHECK(count == 0);
    auto encoded_empty = j::serialize(empty);
    CHECK(encoded_empty && encoded_empty->is_object());
    if (encoded_empty) { CHECK(j::deserialize(empty, *encoded_empty)); }

    RequiredFields required{NonDefaultField{4}, 5};
    std::string    names;
    r::pfr::for_each_field_with_name(required, [&](std::string_view name, auto&, auto) { names += name; });
    CHECK(names == "firstsecond");

    const Two constant{3, 4};
    int       sum = 0;
    r::pfr::for_each_field_with_name(constant, [&](std::string_view, const auto& field) { sum += field; });
    CHECK(sum == 7);

    HundredFields hundred;
    count = 0;
    r::pfr::for_each_field_with_name(hundred, [&](std::string_view name, int& field, std::size_t index) {
        CHECK(name == std::format("f{:02}", index));
        field = static_cast<int>(index);
        ++count;
    });
    CHECK(count == 100);
    CHECK(hundred.f00 == 0 && hundred.f99 == 99);
}

void enum_tests() {
    using namespace r::string_utils;
    CHECK(str_to_enum<Choice>("SECOND") == Choice::second);
    CHECK(!str_to_enum<Choice>("SECOND", true));
    CHECK(str_to_enum<Unscoped>("unscoped_one") == unscoped_one);
    CHECK(enum_to_str(Bounds::low) == "low");
    CHECK(enum_to_str(Bounds::high) == "high");
    CHECK(!enum_to_str(Bounds::below));
    CHECK(!str_to_enum<Bounds>("above"));
    CHECK((str_to_enum<Bounds, true>("128") == Bounds::above));
    CHECK((enum_to_str<Bounds, true>(Bounds::below) == "-129"));
    CHECK(str_to_enum<CharEnum>("letter") == CharEnum::letter);
    CHECK(str_to_enum<BoolEnum>("yes") == BoolEnum::yes);
    CHECK((str_to_enum<BoolEnum, true>("1") == BoolEnum::yes));
    CHECK((!str_to_enum<BoolEnum, true>("2")));
    CHECK(str_to_enum<Extended>("value") == Extended::value);
    CHECK(enum_to_str(Extended::value) == "value");
    CHECK(str_to_enum<Extended>("custom_name") == Extended::named);
    CHECK(str_to_enum<Wide>("big") == Wide::big);
    CHECK(enum_to_str(Named::other) == "other");
    CHECK(str_to_enum<Named>("large") == Named::large);
    CHECK(enum_to_str(Overlay::first) == "custom");
    CHECK(str_to_enum<Overlay>("custom") == Overlay::first);
    CHECK(!str_to_enum<Overlay>("first"));
    CHECK(enum_to_str(Overlay::third) == "third");
    CHECK(str_to_enum<Overlay>("third") == Overlay::third);
    CHECK(enum_to_str(Overlay::outside) == "SECOND");
    CHECK(str_to_enum<Overlay>("second") == Overlay::outside);
    CHECK(!str_to_enum<Overlay>("second", true));
    CHECK(!enum_to_str(Overlay::second));

    CHECK(enum_to_str(PartialFlags::both) == "both");
    CHECK(str_to_enum<PartialFlags>("both") == PartialFlags::both);
    CHECK(enum_to_str(PartialFlags::write) == "write");
    CHECK(str_to_enum<PartialFlags>("write") == PartialFlags::write);
    CHECK(!str_to_enum<PartialFlags>("read"));
    auto partial = static_cast<PartialFlags>(5);
    CHECK(enum_to_str(partial) == "r|execute");
    CHECK(str_to_enum<PartialFlags>("r|execute") == partial);
    CHECK(!str_to_enum<PartialFlags>("r|"));
    auto explicit_json = j::serialize(PartialFlags::both);
    CHECK(explicit_json);
    if (explicit_json) {
        auto text = explicit_json->get<std::string>();
        CHECK(text && *text == "both");
        PartialFlags decoded{};
        CHECK(j::deserialize(decoded, *explicit_json));
        CHECK(decoded == PartialFlags::both);
    }
    auto automatic_json = j::serialize(Overlay::third);
    CHECK(automatic_json);
    if (automatic_json) {
        auto text = automatic_json->get<std::string>();
        CHECK(text && *text == "third");
        Overlay decoded{};
        CHECK(j::deserialize(decoded, *automatic_json));
        CHECK(decoded == Overlay::third);
    }

    auto combined = static_cast<Flags>(static_cast<std::uint64_t>(Flags::read) | static_cast<std::uint64_t>(Flags::high));
    CHECK(enum_to_str(combined) == "read|high");
    CHECK(str_to_enum<Flags>("READ|High") == combined);
    CHECK(!str_to_enum<Flags>("read|missing"));
    CHECK(!str_to_enum<Flags>("read|"));
    CHECK(!str_to_enum<Flags>("|read"));
    CHECK(!enum_to_str(static_cast<Flags>(4)));
    CHECK(enum_to_str(Flags::none) == "none");
    CHECK(enum_to_str(SignedFlags::high) == "high");
    CHECK(str_to_enum<SignedFlags>("high") == SignedFlags::high);
    auto tiny = static_cast<TinyFlags>(129);
    CHECK(enum_to_str(tiny) == "low|high");
    CHECK(str_to_enum<TinyFlags>("low|high") == tiny);

    auto serialized = j::serialize(combined);
    CHECK(serialized.has_value());
    if (serialized) {
        auto text = serialized->get<std::string>();
        CHECK(text && *text == "read|high");
        Flags decoded{};
        CHECK(j::deserialize(decoded, *serialized));
        CHECK(decoded == combined);
    }

    auto unknown = j::serialize(Bounds::above);
    CHECK(unknown.has_value());
    if (unknown) {
        CHECK(unknown->is_number_integer());
        Bounds decoded{};
        CHECK(j::deserialize(decoded, *unknown));
        CHECK(decoded == Bounds::above);
    }
    auto invalid_name = sculk::jsonc::ordered_jsonc::parse_full("\"above\"");
    CHECK(invalid_name.has_value());
    if (invalid_name) {
        Bounds decoded{};
        CHECK(!j::deserialize(decoded, *invalid_name));
    }

    std::map<Named, int> values{
        {Named::large,              1},
        {static_cast<Named>(12345), 2}
    };
    auto object = j::serialize(values);
    CHECK(object.has_value());
    if (object) {
        std::map<Named, int> decoded;
        CHECK(j::deserialize(decoded, *object));
        CHECK(decoded == values);
    }
}

void files() {
    const std::filesystem::path path = "reflection-test-config.jsonc";
    std::error_code             ec;
    std::filesystem::remove(path, ec);
    CHECK(!ec);
    Settings   input;
    j::options missing;
    missing.create_if_missing = false;
    CHECK(!j::load_file(input, path, missing));
    CHECK(!std::filesystem::exists(path));
    auto created = j::load_file(input, path);
    CHECK(created.has_value());
    CHECK(std::filesystem::exists(path));
    *input.name = "updated";
    auto saved  = j::save_file(input, path);
    CHECK(saved.has_value());
    if (saved) {
        Settings   output;
        j::options opts;
        opts.rewrite_condition = j::options::policy::never_rewrite;
        auto loaded            = j::load_file(output, path, opts);
        CHECK(loaded.has_value());
        CHECK(*output.name == "updated");
        CHECK(output.number.value == input.number.value);
        auto     original     = r::file_utils::read_file(path);
        Settings invalid_utf8 = input;
        *invalid_utf8.name    = std::string(1, static_cast<char>(0xff));
        j::options ascii;
        ascii.ensure_ascii = true;
        CHECK(!j::save_file(invalid_utf8, path, ascii));
        auto after = r::file_utils::read_file(path);
        CHECK(original && after && *original == *after);
    }
    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file << "{\"count\": 1} trailing";
    }
    j::options no_rewrite;
    no_rewrite.rewrite_condition = j::options::policy::never_rewrite;
    auto invalid                 = j::load_file(input, path, no_rewrite);
    CHECK(!invalid);
    if (!invalid) { CHECK(invalid.error().find("trailing") != std::string::npos); }
    CHECK(!j::save_file(input, path));
    auto content = r::file_utils::read_file(path);
    CHECK(content && *content && (**content).find("trailing") != std::string::npos);
    CHECK(!j::save_file(input, path / "child"));
    std::filesystem::remove(path, ec);
    CHECK(!ec);
    const std::filesystem::path directory = "reflection-test-directory";
    CHECK(std::filesystem::create_directory(directory, ec));
    CHECK(!ec);
    CHECK(!r::file_utils::write_file(directory, "content"));
    CHECK(std::filesystem::is_directory(directory));
    std::filesystem::remove(directory, ec);
    CHECK(!ec);
}
} // namespace

int test_jsonc() {
    round_trip<true, true>();
    round_trip<true, false>();
    round_trip<false, true>();
    round_trip<false, false>();
    merge_integration<true, true>();
    merge_integration<true, false>();
    merge_integration<false, true>();
    merge_integration<false, false>();
    errors();
    utility_tests();
    aggregate_tests();
    enum_tests();
    files();
    return failures ? 1 : 0;
}

// Copyright © 2026 SculkCatalystMC. All rights reserved.
//
// This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL was not
// distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// SPDX-License-Identifier: MPL-2.0

#include "sculk/reflection/json/reflection.hpp"
#include "tests.hpp"
#include <filesystem>
#include <functional>
#include <iostream>
#include <limits>

namespace r = sculk::reflection;
namespace j = sculk::reflection::json;

enum class JsonColor { red, blue };
enum class JsonPermission : unsigned { read = 1, write = 2 };
enum class JsonByte : unsigned char { zero = 0 };
template <>
struct r::enum_traits<JsonColor> : r::enum_defaults {
    static constexpr auto entries = std::array{
        std::pair{JsonColor::red, std::string_view{"rouge"}}
    };
};
template <>
struct r::enum_traits<JsonPermission> : r::enum_defaults {
    static constexpr bool is_flags = true;
};
struct JsonChild {
    r::renamed<int, "child-id"> id{7};
};
struct JsonParent {
    r::renamed<int, "parent-id"> id{42};
    JsonChild                    child;
    JsonColor                    color{JsonColor::red};
    double                       ratio{1.5};
};
struct JsonContainers {
    std::vector<JsonChild>                          children;
    std::array<JsonColor, 2>                        colors;
    std::map<std::string, std::optional<JsonChild>> entries;
};
struct JsonEmpty {};
struct JsonEscapedKey {
    r::renamed<int, "a\"b">        quoted{3};
    r::renamed<int, "line\nbreak"> newline{4};
};
struct JsonUnicodeKey {
    r::renamed<int, "key\xf0\x9f\x98\x80"> value{8};
};
struct JsonEmptyKey {
    r::renamed<int, ""> value{6};
};
struct JsonNulKey {
    r::renamed<int, "a\0b"> value{10};
};
struct JsonCustomGlaze {
    int original{5};
};
struct JsonOrderingLeaf {
    int                    z{2};
    r::renamed<int, "a\""> alias{1};
};
struct JsonOrderingData {
    int                           z{9};
    std::vector<JsonOrderingLeaf> items{
        {2, 1},
        {4, 3}
    };
    std::map<std::string, int, std::greater<>> reverse{
        {"z", 2},
        {"a", 1}
    };
    std::tuple<JsonOrderingLeaf>                                     tuple{};
    std::unordered_map<std::string, std::optional<JsonOrderingLeaf>> unordered{
        {"z", JsonOrderingLeaf{}},
        {"a", std::nullopt      }
    };
};
struct JsonOrderingKeys {
    r::renamed<int, "!">  punctuation{1};
    r::renamed<int, "\n"> control{2};
    r::renamed<int, "">   empty{3};
};
template <>
struct glz::meta<JsonCustomGlaze> {
    static constexpr auto value = glz::object("external-name", &JsonCustomGlaze::original);
};

int test_json() {
    JsonParent original{};
    auto       encoded = j::serialize(original);
    if (!encoded) {
        std::cerr << encoded.error() << '\n';
        return 1;
    }
    if (*encoded != R"({"parent-id":42,"child":{"child-id":7},"color":"rouge","ratio":1.5})") return 2;
    auto default_order = j::serialize(JsonOrderingLeaf{});
    auto sorted_order  = j::serialize<true>(JsonOrderingLeaf{});
    if (!default_order || *default_order != R"({"z":2,"a\"":1})" || !sorted_order || *sorted_order != R"({"a\"":1,"z":2})") return 42;
    auto sorted_data = j::serialize<true>(JsonOrderingData{});
    if (
        !sorted_data
        || *sorted_data
               != R"({"items":[{"a\"":1,"z":2},{"a\"":3,"z":4}],"reverse":{"a":1,"z":2},"tuple":[{"a\"":1,"z":2}],"unordered":{"a":null,"z":{"a\"":1,"z":2}},"z":9})"
    )
        return 43;
    auto sorted_keys = j::serialize<true>(JsonOrderingKeys{});
    if (!sorted_keys || *sorted_keys != R"({"":3,"\n":2,"!":1})") return 44;
    std::map<std::string, int, std::greater<>> prefix_keys{
        {"a",                   1},
        {std::string{"a\0", 2}, 2},
        {"",                    3}
    };
    auto default_map = j::serialize(prefix_keys);
    auto sorted_map  = j::serialize<true>(prefix_keys);
    if (!default_map || *default_map != R"({"a\u0000":2,"a":1,"":3})" || !sorted_map || *sorted_map != R"({"":3,"a":1,"a\u0000":2})") return 47;
    auto sorted_empty     = j::serialize<true>(JsonEmpty{});
    auto sorted_empty_map = j::serialize<true>(std::map<std::string, int>{});
    if (!sorted_empty || *sorted_empty != "{}" || !sorted_empty_map || *sorted_empty_map != "{}"
        || j::serialize<true>(std::numeric_limits<double>::infinity()))
        return 45;
    std::string sorted_buffer;
    if (!j::serialize<true>(JsonOrderingData{}, sorted_buffer) || sorted_buffer != *sorted_data) return 46;
    auto decoded = j::parse<JsonParent>(*encoded);
    if (!decoded) {
        std::cerr << decoded.error() << '\n';
        return 3;
    }
    if (*decoded->id != 42 || *decoded->child.id != 7 || decoded->color != JsonColor::red) return 4;
    if (j::deserialize(original, R"({"parent-id":1} trailing)")) return 5;
    JsonContainers data{
        {JsonChild{11},          JsonChild{12}          },
        {JsonColor::red,         JsonColor::blue        },
        {{"one", JsonChild{13}}, {"empty", std::nullopt}}
    };
    auto encoded_data = j::serialize(data);
    if (!encoded_data) {
        std::cerr << encoded_data.error() << '\n';
        return 6;
    }
    auto decoded_data = j::parse<JsonContainers>(*encoded_data);
    if (!decoded_data) {
        std::cerr << decoded_data.error() << '\n';
        return 7;
    }
    if (decoded_data->children.size() != 2 || *decoded_data->children[1].id != 12 || decoded_data->colors[0] != JsonColor::red
        || !decoded_data->entries["one"] || *decoded_data->entries["one"]->id != 13 || decoded_data->entries["empty"])
        return 8;
    if (j::parse<std::vector<int>>("[1,]") || j::parse<std::array<int, 2>>("[1]") || j::parse<std::map<std::string, int>>(R"({"a":1,"a":2})"))
        return 9;
    if (j::serialize(std::numeric_limits<double>::infinity())) return 10;
    for (std::string_view invalid : {"", "[", "[1", "[1,]", "[1,,2]", "[1] trailing", "/*comment*/[1]", "[01]", "[+1]", "[1.]", "[NaN]"}) {
        if (j::parse<std::vector<double>>(invalid)) {
            std::cerr << "invalid JSON accepted: " << invalid << '\n';
            return 11;
        }
    }
    std::string invalid_utf8{"\xC0\xAF", 2};
    if (j::serialize(invalid_utf8) || j::parse<std::string>("\"" + invalid_utf8 + "\"") || j::parse<JsonParent>("{\"" + invalid_utf8 + "\":1}"))
        return 12;
    auto root_enum   = j::parse<JsonColor>(R"("rouge")");
    auto number_enum = j::parse<JsonColor>("1");
    if (!root_enum || *root_enum != JsonColor::red || !number_enum || *number_enum != JsonColor::blue) return 13;
    using Tuple = std::tuple<JsonChild, JsonColor, std::vector<bool>>;
    Tuple tuple{
        JsonChild{9},
        JsonColor::red,
        {true, false}
    };
    auto tuple_json = j::serialize(tuple);
    if (!tuple_json) {
        std::cerr << tuple_json.error() << '\n';
        return 14;
    }
    auto tuple_read = j::parse<Tuple>(*tuple_json);
    if (!tuple_read) {
        std::cerr << tuple_read.error() << '\n';
        return 15;
    }
    if (*std::get<0>(*tuple_read).id != 9 || std::get<1>(*tuple_read) != JsonColor::red || std::get<2>(*tuple_read) != std::get<2>(tuple)) return 16;
    for (std::string_view invalid : {R"({"parent-id":1,})", R"({"parent-id":1}//comment)", R"({"parent-id":1} false)"}) {
        if (j::parse<JsonParent>(invalid)) {
            std::cerr << "invalid object accepted: " << invalid << '\n';
            return 17;
        }
    }
    if (j::parse<std::string>("\"line\nbreak\"") || j::parse<std::string>(R"("\uD800")") || j::parse<double>("1e9999") || j::parse<double>("1."))
        return 18;
    if (j::parse<JsonParent>("{\"bad\nkey\":1}") || j::parse<JsonParent>(R"({"bad\q":1})")) return 40;
    auto escaped = j::serialize(std::string{"line\nbreak"});
    if (!escaped || *escaped != R"("line\nbreak")") return 19;
    auto empty = j::parse<std::optional<int>>("null");
    if (!empty || *empty) return 20;
    std::string buffer = "previous value";
    if (!j::serialize(data, buffer) || buffer != *encoded_data) return 21;
    auto empty_struct = j::parse<JsonEmpty>("{}");
    auto empty_string = j::serialize(JsonEmpty{});
    if (!empty_struct || !empty_string || *empty_string != "{}") return 22;
    if (j::parse<std::vector<int>>("[999999999999999999999]") || j::parse<std::map<std::string, int>>(R"({"key":1,})")
        || j::parse<JsonParent>(R"({"unknown":1})"))
        return 23;
    std::unordered_map<std::string, std::vector<JsonChild>> mapping{
        {"x", {JsonChild{19}}}
    };
    auto map_json = j::serialize(mapping);
    if (!map_json) return 24;
    auto map_result = j::parse<decltype(mapping)>(*map_json);
    if (!map_result || *map_result->at("x")[0].id != 19) return 25;
    auto key_json = j::serialize(JsonEscapedKey{});
    if (!key_json) {
        std::cerr << key_json.error() << '\n';
        return 26;
    }
    auto key_result = j::parse<JsonEscapedKey>(*key_json);
    if (!key_result || *key_result->quoted != 3 || *key_result->newline != 4) {
        std::cerr << "invalid key output: " << *key_json << '\n';
        return 27;
    }
    auto escaped_name = j::parse<JsonParent>(R"({"parent-\u0069d":5})");
    if (!escaped_name) {
        std::cerr << escaped_name.error() << '\n';
        return 28;
    }
    if (*escaped_name->id != 5) return 28;
    auto unicode_key = j::parse<JsonUnicodeKey>(R"({"key\ud83d\ude00":8})");
    auto empty_key   = j::parse<JsonEmptyKey>(R"({"":6})");
    auto nul_key     = j::parse<JsonNulKey>(R"({"a\u0000b":10})");
    auto nul_encoded = j::serialize(JsonNulKey{});
    if (!unicode_key || *unicode_key->value != 8 || !empty_key || *empty_key->value != 6 || !nul_key || *nul_key->value != 10 || !nul_encoded
        || !j::parse<JsonNulKey>(*nul_encoded))
        return 32;
    auto own_meta        = glz::write_json(JsonCustomGlaze{});
    auto reflection_meta = j::serialize(JsonCustomGlaze{});
    if (!own_meta || *own_meta != R"({"external-name":5})" || !reflection_meta || *reflection_meta != R"({"original":5})") return 33;
    const std::filesystem::path path = "reflection-test-pure-json.json";
    if (std::filesystem::exists(path)) return 29;
    auto saved = j::save_file(data, path);
    if (!saved) {
        std::cerr << saved.error() << '\n';
        return 30;
    }
    JsonContainers  loaded{};
    auto            loaded_result        = j::load_file(loaded, path);
    auto            sorted_saved         = j::save_file<true>(data, path);
    auto            sorted_file          = r::file_utils::read_file(path);
    auto            expected_sorted_file = j::serialize<true>(data);
    std::error_code ec;
    std::filesystem::remove(path, ec);
    if (ec || !loaded_result || loaded.children.size() != 2 || *loaded.children[0].id != 11 || !sorted_saved || !sorted_file || !*sorted_file
        || !expected_sorted_file || **sorted_file != *expected_sorted_file)
        return 31;
    auto flags      = j::serialize(static_cast<JsonPermission>(3));
    auto flags_read = j::parse<JsonPermission>(R"("READ|write")");
    if (!flags || *flags != R"("read|write")" || !flags_read || std::to_underlying(*flags_read) != 3) {
        std::cerr << "flags failed\n";
        return 34;
    }
    if (j::parse<JsonByte>("256") || j::parse<JsonByte>("-1")) {
        std::cerr << "enum range failed\n";
        return 35;
    }
    if (j::parse<std::tuple<int, int>>("[1]") || j::parse<std::tuple<int, int>>("[1,2,3]")) {
        std::cerr << "tuple size failed\n";
        return 36;
    }
    if (!j::parse<std::tuple<>>("[]") || j::parse<std::tuple<>>("[1]")) return 39;
    std::vector<JsonChild> large(20000, JsonChild{27});
    auto                   large_text = j::serialize(large);
    if (!large_text) return 37;
    auto large_result = j::parse<decltype(large)>(*large_text);
    if (!large_result || large_result->size() != large.size() || *large_result->back().id != 27) return 38;
    if (!j::deserialize(large, R"([{"child-id":3}])") || large.size() != 1 || *large[0].id != 3 || !j::deserialize(large, "[]") || !large.empty())
        return 41;
    return 0;
}

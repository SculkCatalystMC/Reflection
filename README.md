# Reflection

[中文文档](README.zh.md)

> 🧩 C++23 Header-only Reflection Library

A C++23 header-only reflection library for strongly typed data mapping and metaprogramming-friendly workflows.

The current built-in backend provides JSON and JSON with Comments (JSONC) support, while the core reflection model is designed to support broader backends.

It is designed for config-centric workflows where a C++ struct is the single source of truth:

- Define config with regular C++ types.
- Deserialize from JSON/JSONC into typed objects.
- Serialize typed objects back to JSON/JSONC.
- Preserve comments and formatting behavior through configurable policies.
- Integrate with CMake.

## ✨ Features

- Header-only library (no core binary target required).
- C++23.
- Built-in JSON and JSONC file loading/saving.
- Strong typed mapping with support for aggregates.
- Field comments via `annotated<T, ...>`.
- Field renaming via `renamed<T, "alias">`.
- Numeric clamping via `ranged<T, Min, Max>`.
- Custom type support via `sculk::reflection::jsonc::serializer<T>` specialization.
- Rewrite policies for format/recovery workflows.

## 📁 Project Layout

- `include/`: public headers
- `test/`: examples and tests
- `CMakeLists.txt`: CMake build entry

## 📦 Dependencies

The repository currently uses:

- `libjsonc` 2.0.0 development commit `4e11506ea6dabbeca8d83c8a61b57a381de28caf`

In CMake integration, dependencies are pulled with `FetchContent`.

Aggregate field reflection requires MSVC, Clang, or GCC and supports up to 100 fields. It is intended for simple
aggregates without base classes, C arrays, reference fields, bit-fields, or unions. Field name extraction requires a
type with external linkage; local or anonymous-namespace types are not portable. Unsupported aggregates may fail to
compile. Ordinary aggregate fields require no registration.

## 🚀 Quick Start

### Include

```cpp
#include "sculk/reflection/jsonc/reflection.hpp"
```

### Minimal Example

```cpp
#include "sculk/reflection/jsonc/reflection.hpp"

struct AppConfig {
    sculk::reflection::annotated<std::string, "host comment"> host{"127.0.0.1"};
    sculk::reflection::ranged<int, 1, 65535>                   port{8080};
    sculk::reflection::renamed<std::string, "log-level">      level{"Info"};
    bool                                                        enable_metrics{true};
};

int main() {
    AppConfig cfg{};

    sculk::reflection::jsonc::options opts{};
    opts.indent = 4;
    opts.allow_trailing_comma = true;
    opts.keep_extra_comments = true;

    // Read if file exists; generate defaults if missing
    auto loaded = sculk::reflection::jsonc::load_file(cfg, "./config.jsonc", opts);
    if (!loaded) { return 1; }

    // Explicit save
    auto saved = sculk::reflection::jsonc::save_file(cfg, "./config.jsonc", opts);
    if (!saved) { return 1; }
}
```

## 🛠️ Custom Serialization

```cpp
struct UserId {
    int value{};
};

namespace sculk::reflection::jsonc {
template <>
struct serializer<UserId> {
    static int to_signed(const UserId& v) { return v.value; }
    static std::optional<UserId> from_signed(int v) { return UserId{v}; }
};
} // namespace sculk::reflection::jsonc
```

## Enum names

Enum names are detected using compiler signatures on MSVC, Clang and GCC. Ordinary enums are scanned from -128 to
127 by default. Values outside this range serialize as numbers unless explicitly registered; strings with unknown names fail deserialization.
Automatic detection accepts ASCII identifiers; use explicit entries for other names or compiler limitations.
Enum aliases with the same value cannot be distinguished automatically.

Customize the range, register explicit names, or enable flags by specializing `enum_traits`:

```cpp
enum class Color { red = 1000, blue = 1001 };
template <>
struct sculk::reflection::enum_traits<Color> : sculk::reflection::enum_defaults {
    static constexpr int min = 1000;
    static constexpr int max = 1001;
};

enum class Permission : unsigned { read = 1, write = 2, both = 3 };
template <>
struct sculk::reflection::enum_traits<Permission> : sculk::reflection::enum_defaults {
    static constexpr bool is_flags = true;
    static constexpr auto entries = std::array{
        std::pair{Permission::both, std::string_view{"both"}}
    };
};
```

Explicit entries take precedence; other values are still detected automatically within the scan range. An explicit
entry replaces an automatically detected entry with the same value or the same name (ignoring ASCII case), so a
shadowed name or value is not available automatically, even for case-sensitive parsing. Explicit entries must have
unique values and nonempty, unique names. Flags names may not contain `|`; combined flags use that separator.
Flags automatically scan individual bits (and zero), not composite values.
Unrecognized flag bits cannot be represented as names. Case-insensitive matching folds ASCII letters only.
Existing `magic_enum::customize::enum_range` specializations must be migrated to `enum_traits`.

## 🔧 CMake Integration

### FetchContent (Recommended)

```cmake
include(FetchContent)

FetchContent_Declare(
    reflection
    GIT_REPOSITORY https://github.com/SculkCatalystMC/Reflection.git
    GIT_TAG main
)
FetchContent_MakeAvailable(reflection)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE reflection::reflection)
```

## ⚙️ Common Options

Useful fields in `sculk::reflection::jsonc::options`:

- `indent`: indentation width
- `ignore_comments`: ignore comments during parse/dump
- `allow_trailing_comma`: allow trailing commas
- `keep_extra_comments`: keep non-schema comments while rewriting
- `float_keep_precision`: preserve floating-point precision
- `rewrite_condition`: `always_rewrite` / `rewrite_on_format` / `rewrite_on_error` / `never_rewrite`

## Errors and file safety

`serialize`, `deserialize`, `load_file`, and `save_file` return `std::expected`; check the result before using it.
libjsonc is configured with `JSONC_USE_EXPECTED` and detailed errors. Every translation unit exchanging libjsonc
types must use the same libjsonc configuration, including ordered-map settings. Reflection defines `JSONC_USE_EXPECTED`
before including libjsonc; if libjsonc is included first, define it beforehand instead. The CMake target provides it
for all consumers. Allocation and user callback exceptions
are not caught by this library. libjsonc itself does not guarantee recovery from allocation failure in expected mode.

File parsing requires the entire input. Missing files and I/O errors are distinct. Saves write a temporary file in
the same directory and replace the destination only after a successful write; replacement semantics depend on the
filesystem and do not guarantee crash durability or preservation of file metadata. Replacing a symlink replaces the
link, not its target. When preserving comments, saving an existing invalid file fails rather than overwriting it.

`serialize` exposes a libjsonc value. Its `merge_patch` applies RFC 7396: null object members delete keys and arrays
are replaced. Code using the former recursive `merge_patch(value, merge_list)` API should use
`deep_merge(value, merge_list)` instead; `deep_merge` retains null values.

The default `rewrite_condition` is `always_rewrite`: loading an invalid file can overwrite it with serialized current
values. Set it to `never_rewrite` to prevent this. Deserializing an aggregate can modify earlier fields before a later
field fails; sequence and map values are committed only after successful conversion.

## 🧪 Build

Tests are disabled by default; enable them explicitly when running the test suite:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DREFLECTION_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

Existing build directories retain cached options; set `REFLECTION_BUILD_TESTS=OFF` to disable tests there.
GitHub Actions runs the tests on Linux (GCC and Clang), macOS (Apple Clang), and Windows (MSVC).

`cmake --install build --prefix <prefix>` installs the headers, their pinned dependencies and CMake package. Use
`find_package(reflection CONFIG REQUIRED)` and link `reflection::reflection`.

## 📜 License

This project is licensed under **MPL-2.0**. See `LICENSE`.

Key MPL-2.0 obligations (high level):

- If you modify MPL-covered files and distribute binaries or source, you must make the modified source of those files available under MPL-2.0.
- Keep existing copyright, license, and notice headers.
- Include a copy of the MPL-2.0 license text when redistributing.
- MPL is file-level copyleft: your larger project can use a different license, but modified MPL files remain under MPL-2.0.

For legal certainty, review the full license text.

## 💬 Feedback and Contributing

- Report bugs or request features via Issues: https://github.com/SculkCatalystMC/Reflection/issues
- Contributions are welcome via Pull Requests: https://github.com/SculkCatalystMC/Reflection/pulls

Please include reproducible steps, environment details, and tests when possible.

### Copyright © 2026 SculkCatalystMC. All rights reserved.
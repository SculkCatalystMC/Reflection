# Reflection

[English](README.md)

> 🧩 C++23 纯头文件反射库

一个基于 C++23 的纯头文件反射库，面向强类型数据映射与易于扩展的元编程工作流。

核心默认不启用任何格式后端；JSONC 和严格 JSON 后端可分别启用。

它适合以配置为中心的开发方式：

- 用普通 C++ 结构体定义配置。
- 从 JSON/JSONC 反序列化到强类型对象。
- 将对象序列化回 JSON/JSONC。
- 通过可配置策略保留注释与格式行为。
- 支持 CMake 集成。

## ✨ 特性

- 纯头文件，无需构建主库二进制。
- C++23。
- 内置 JSON 与 JSONC 文件读写支持。
- 面向聚合类型的强类型映射。
- 字段注释：`annotated<T, ...>`。
- 字段重命名：`renamed<T, "alias">`。
- 数值约束：`ranged<T, Min, Max>`。
- 自定义类型序列化：特化 `sculk::reflection::jsonc::serializer<T>`。
- 支持格式化/恢复等回写策略。

## 📁 项目结构

- `include/`: 公共头文件
- `include/sculk/reflection/json/reflection.hpp`: JSON 公共接口；`json/detail/` 存放内部实现
- `include/sculk/reflection/jsonc/reflection.hpp`: JSONC 公共接口；`jsonc/detail/` 存放内部实现
- `test/`: 示例与测试
- `CMakeLists.txt`: CMake 构建入口

## 📦 依赖

当前仓库使用：

- `libjsonc` 2.0.0 开发版提交 `4e11506ea6dabbeca8d83c8a61b57a381de28caf`
- Glaze 9.1.0 提交 `43b175e7446862b84ed07b2e5f5138433777680e`（JSON 后端）

开启 `REFLECTION_ENABLE_JSONC=ON` 时拉取 libjsonc，开启 `REFLECTION_ENABLE_JSON=ON` 时拉取 Glaze；
核心目标不依赖任何后端。Glaze 后端要求 CMake 3.31+、GCC 13+、Clang 19+、MSVC 14.50+（VS 2026）
或较新的 Apple Clang。

聚合字段反射依赖 MSVC、Clang 或 GCC，最多支持 100 个字段，适用于不包含基类、C 数组、引用字段、
位字段或联合体的简单聚合类型。字段名提取要求类型具有外部链接；局部类型或匿名命名空间中的类型不具备可移植性。
不支持的聚合类型可能无法编译。普通聚合字段无需注册。

## 🚀 快速开始

### 引入头文件

```cpp
#include "sculk/reflection/jsonc/reflection.hpp"
```

### 最小示例

```cpp
#include "sculk/reflection/jsonc/reflection.hpp"

struct AppConfig {
    sculk::reflection::annotated<std::string, "host 注释"> host{"127.0.0.1"};
    sculk::reflection::ranged<int, 1, 65535>                port{8080};
    sculk::reflection::renamed<std::string, "log-level">   level{"Info"};
    bool                                                     enable_metrics{true};
};

int main() {
    AppConfig cfg{};

    sculk::reflection::jsonc::options opts{};
    opts.indent = 4;
    opts.allow_trailing_comma = true;
    opts.keep_extra_comments = true;

    // 文件存在时读取，不存在时生成默认配置
    auto loaded = sculk::reflection::jsonc::load_file(cfg, "./config.jsonc", opts);
    if (!loaded) { return 1; }

    // 主动保存
    auto saved = sculk::reflection::jsonc::save_file(cfg, "./config.jsonc", opts);
    if (!saved) { return 1; }
}
```

JSONC 可通过 `serialize<true>(value)` 和 `save_file<true>(value, path)` 对对象键排序；
`load_file<true>(value, path)` 使用排序对象，并在回写策略允许回写时按排序结果写入文件。
默认 `SortKeys = false` 保留插入顺序。第二个模板参数 `AllowComments` 控制注释支持。

## 🛠️ 自定义序列化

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

## 枚举名称

枚举名称通过 MSVC、Clang 和 GCC 的编译器签名提取。普通枚举默认扫描 −128 到 127；未显式注册的范围外值序列化为数字，
未知名称的字符串反序列化会失败。自动提取支持 ASCII 标识符；其他名称或编译器限制可通过显式注册解决。
相同值的枚举别名无法自动区分。

通过特化 `enum_traits` 可调整范围、显式注册名称或启用 flags：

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

显式注册优先，其他值仍在扫描范围内自动识别。显式项会覆盖值相同或名称相同（忽略 ASCII 大小写）的自动项；
被覆盖的名称或值不再自动识别，即使开启大小写敏感匹配也是如此。显式项的值和名称均不可重复，名称不可为空。
flags 名称不能包含 `|`，组合值使用该符号分隔；flags 自动扫描单独的位和零值，不扫描组合值。
含未知位的 flags 无法表示为名称。不区分大小写的匹配仅折叠 ASCII 字母。
原有的 `magic_enum::customize::enum_range` 特化需要迁移到 `enum_traits`。

## 🔧 CMake 集成

### FetchContent（推荐）

```cmake
include(FetchContent)

set(REFLECTION_ENABLE_JSONC ON CACHE BOOL "Enable JSONC reflection")
FetchContent_Declare(
    reflection
    GIT_REPOSITORY https://github.com/SculkCatalystMC/Reflection.git
    GIT_TAG main
)
FetchContent_MakeAvailable(reflection)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE reflection::jsonc)
```

纯 JSON 使用 `REFLECTION_ENABLE_JSON` 和 `reflection::json`；两个后端可同时启用。

### 纯 JSON

```cpp
#include "sculk/reflection/json/reflection.hpp"

struct Item {
    sculk::reflection::renamed<int, "item-id"> id{};
    std::string name;
};

int main() {
    auto item = sculk::reflection::json::parse<Item>(R"({"item-id":42,"name":"example"})");
    if (!item) return 1;
    auto json = sculk::reflection::json::serialize(*item);
    if (!json) return 1;
}
```

`deserialize(value, text)` 读取到已有对象，`serialize(value, buffer)` 复用字符串缓冲区。
`load_file` 和 `save_file` 使用公共文件工具，整个文件会读入内存。所有接口返回 `std::expected`；
读取失败可能已部分修改对象，写入失败也可能已修改输出缓冲区。
JSON 不接受注释、尾逗号、尾随内容、无效 UTF-8 或非有限浮点数。未知对象字段报错，缺失字段保持原值；
映射中的重复键报错。
读取到已有 vector 时会复用元素；元素中缺失的字段保留原值。

序列化默认按聚合字段声明顺序和映射容器迭代顺序输出。使用 `serialize<true>(value)`、
`serialize<true>(value, buffer)` 或 `save_file<true>(value, path)` 可递归排序所有对象（包括映射）的键。
键按转义前的 UTF-8 字节字典序排列，数组顺序不变。聚合字段顺序在编译期计算；映射排序需要临时存储，
时间复杂度为 O(n log n)。这不是规范化 JSON 格式。

JSON 后端直接读写 JSON，不经过 JSONC DOM。支持基础类型、字符串、枚举、普通聚合、`renamed`、
`std::vector`、`std::array`、`std::optional`、字符串键的 `std::map` 和 `std::unordered_map`、
`std::tuple` 及 `std::pair`，支持嵌套组合。枚举遵循 `enum_traits`。
不支持的类型（包括 `annotated`、`dispatcher`、`ranged`、`std::variant` 和作为字段保存的
`std::string_view`）会在编译时报错。聚合类型须满足前述限制；容器元素与 `parse<T>` 结果须可默认构造。

## ⚙️ 常用配置

`sculk::reflection::jsonc::options` 的常用字段：

- `indent`: 缩进宽度
- `ignore_comments`: 解析/输出时忽略注释
- `allow_trailing_comma`: 允许尾逗号
- `keep_extra_comments`: 回写时尽量保留额外注释
- `float_keep_precision`: 保留浮点精度
- `rewrite_condition`: `always_rewrite` / `rewrite_on_format` / `rewrite_on_error` / `never_rewrite`

## 错误与文件安全

`serialize`、`deserialize`、`load_file` 和 `save_file` 返回 `std::expected`，使用前应检查结果。
libjsonc 使用带详细错误信息的 `JSONC_USE_EXPECTED` 模式。交换 libjsonc 类型的所有翻译单元必须使用一致的
libjsonc 配置（包括有序映射选项）。本库会在包含 libjsonc 前自动定义 `JSONC_USE_EXPECTED`；如果先包含
libjsonc，则须提前定义该宏。CMake 目标会为所有使用者提供该定义。本库不捕获分配异常或用户回调异常；
libjsonc 自身不保证 expected 模式下的分配失败可恢复。

文件解析要求消费完整输入，并区分文件不存在与 I/O 错误。保存时先在同目录写入临时文件，成功后再替换目标；
替换行为取决于文件系统，不保证断电持久性或保留原文件元数据。替换符号链接时替换的是链接本身，而非目标。
保留注释时，现有文件格式无效会导致保存失败，不会覆盖该文件。

`serialize` 返回的值暴露了 libjsonc 接口。`merge_patch` 遵循 RFC 7396：对象中的 null 字段会删除对应键，
数组会被整体替换。此前使用递归合并接口 `merge_patch(value, merge_list)` 的代码应改为
`deep_merge(value, merge_list)`；后者将 null 保留为普通值。

默认 `rewrite_condition` 为 `always_rewrite`：加载无效文件时可能用当前值重写该文件。
设置为 `never_rewrite` 可以阻止重写。聚合类型反序列化可能在后续字段失败前修改前面的字段；
序列和映射在整个转换成功后才提交。

## 🧪 构建

默认不构建测试；运行 JSONC 测试时还需启用 JSONC 后端：

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DREFLECTION_BUILD_TESTS=ON -DREFLECTION_ENABLE_JSONC=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

已有构建目录会保留缓存选项；在其中设置 `REFLECTION_BUILD_TESTS=OFF` 可关闭测试。
GitHub Actions 会在 Linux（GCC 和 Clang）、macOS（Apple Clang）和 Windows（MSVC）上运行测试。

`cmake --install build --prefix <prefix>` 会安装头文件、已启用后端的依赖及 CMake 包。
消费工程可使用 `find_package(reflection CONFIG REQUIRED)`，核心链接 `reflection::reflection`，
安装时启用了对应后端则可链接 `reflection::jsonc` 或 `reflection::json`。

## 📜 开源协议

本项目采用 **MPL-2.0** 协议，详见 `LICENSE`。

MPL-2.0 核心要求（高层说明）：

- 如果你修改了 MPL 覆盖的文件并进行分发（源码或二进制），必须以 MPL-2.0 公开这些被修改文件的源码。
- 必须保留原有版权、许可和声明信息。
- 再分发时应附带 MPL-2.0 协议文本。
- MPL 属于文件级弱 copyleft：你的整体工程可以使用其他协议，但被修改的 MPL 文件仍需保持 MPL-2.0。

如需法律层面的准确解释，请以协议原文为准。

## 💬 反馈与贡献

- 问题反馈与功能建议（Issues）：https://github.com/SculkCatalystMC/Reflection/issues
- 欢迎提交贡献（Pull Requests）：https://github.com/SculkCatalystMC/Reflection/pulls

建议在反馈中附上复现步骤、环境信息与最小示例；提交 PR 时尽量附带测试。

### 版权所有 © 2026 SculkCatalystMC。保留所有权利。
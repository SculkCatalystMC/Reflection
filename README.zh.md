# Reflection

[English](README.md)

> 🧩 C++23 纯头文件反射库

一个基于 C++23 的纯头文件反射库，面向强类型数据映射与易于扩展的元编程工作流。

当前内置后端提供 JSON 与 JSON with Comments (JSONC) 支持，核心反射模型可扩展到更广泛的后端。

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
- `test/`: 示例与测试
- `CMakeLists.txt`: CMake 构建入口

## 📦 依赖

当前仓库使用：

- `libjsonc` 2.0.0 开发版提交 `4e11506ea6dabbeca8d83c8a61b57a381de28caf`

在 CMake 集成场景下，依赖通过 `FetchContent` 自动拉取。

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

FetchContent_Declare(
    reflection
    GIT_REPOSITORY https://github.com/SculkCatalystMC/Reflection.git
    GIT_TAG main
)
FetchContent_MakeAvailable(reflection)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE reflection::reflection)
```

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

默认不构建测试；运行测试时需显式启用：

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DREFLECTION_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

已有构建目录会保留缓存选项；在其中设置 `REFLECTION_BUILD_TESTS=OFF` 可关闭测试。
GitHub Actions 会在 Linux（GCC 和 Clang）、macOS（Apple Clang）和 Windows（MSVC）上运行测试。

`cmake --install build --prefix <prefix>` 会安装头文件、固定版本的依赖及 CMake 包。
消费工程可使用 `find_package(reflection CONFIG REQUIRED)` 并链接 `reflection::reflection`。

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
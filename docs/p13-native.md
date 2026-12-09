# P13 在 C 和 C++ 中静态接入 aUILib

[表单清单](../profiles/form.json)启用 `flex` 和 `virtualList`，没有桌面适配器。[C 示例](../tests/sdk/native/form.c)与 [C++ 示例](../tests/sdk/native/form.cpp)各自包含 SDK 的头文件和 `auimanifest.inc`，直接调用两个汇编入口。示例只计算表单布局与列表范围，不开窗口，也不编译 `examples/form` 下的代码。

以下命令在仓库根目录执行。将 `sdk` 设为解包后的 Linux SDK 目录，内含 `include/`、`lib/libaui.a` 和选定的接入文件。即使 `lib/libaui.so` 在同一目录，两种接入方式都会指定归档文件的完整路径，避免 `-laui` 优先找到共享库。

## CMake

应用只需通过导入目标传递头文件路径、静态库和所选适配器的系统链接参数。

```cmake
find_package(aUILib CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE aUILib::aui)
```

用 [CMake 示例](../tests/sdk/native/CMakeLists.txt)构建并运行两个程序。

```sh
sdk="$PWD/build/form SDK"
cmake -S tests/sdk/native -B build/native-consumer -DCMAKE_PREFIX_PATH="$sdk"
cmake --build build/native-consumer
build/native-consumer/form-c
build/native-consumer/form-cpp
```

`lib/cmake/aUILib/aUILibConfig.cmake` 从自身目录推导安装前缀。移动 SDK 后请重新配置新的构建目录，旧的 CMake 缓存保存了上一次发现的目录。

## pkg-config

`lib/pkgconfig/auilib.pc` 使用 `${pcfiledir}` 定位归档和头文件。静态库的链接参数在调用方源文件或目标文件之后传入。路径含空格时，用 `shlex.split` 将 pkg-config 的转义输出还原为单个参数。直接在 shell 中用未加引号的命令替换会拆开路径。

```sh
PKG_CONFIG_LIBDIR="$sdk/lib/pkgconfig" python3 - <<'PY'
import shlex
import subprocess as sp
flags = shlex.split(sp.check_output(
    ["pkg-config", "--static", "--cflags", "--libs", "auilib"], text=True))
for compiler, std, ext in [("cc", "c11", "c"), ("c++", "c++17", "cpp")]:
    output = f"build/pkg-{ext}"
    sp.run([compiler, f"-std={std}", "-Os", f"tests/sdk/native/form.{ext}",
            *flags, "-o", output], check=True)
    sp.run([output], check=True)
PY
```

两种配置都启用 `-Wl,--gc-sections`。生成器只接受当前 Linux 适配器表中的 `-l` 形式，不写入开发机绝对路径。原生 SDK 暂无独立发布版本，`.pc` 中的 `Version: 0` 仅作占位。用清单宏判断具体模块是否存在。

## 搬迁和运行依赖

```sh
python3 tests/sdk/native/check.py "$sdk"
```

测试把 SDK 和三个示例文件复制到含空格的临时目录，使用干净的构建环境和私有 pkg-config 搜索目录。四次链接完成后移除临时 SDK、示例源文件和 CMake 构建目录。检查每个 ELF 只有 `aui_flex` 和 `aui_virtual_list` 两个全局 aUILib 定义，无 `libaui.so`、RPATH 或 RUNPATH，剥离符号后用空环境逐一执行。仍使用本机系统编译器、标准头文件、系统动态加载器与宿主运行库。

| 消费端 | CMake | pkg-config | 本机直接依赖 |
| --- | ---: | ---: | --- |
| C11 | 14,472 B | 14,472 B | libc.so.6 |
| C++17 | 14,472 B | 14,472 B | libstdc++.so.6、libm.so.6、libgcc_s.so.1、libc.so.6 |

实测环境为 Linux x86-64、GCC 16.2.1、GNU ld 2.47、CMake 3.31.6、pkgconf 3.0.11，编译选项为 `-Os`。表中大小仅计剥离后的整个示例文件，系统库单列。此处 C++ 仅用 `std::array` 和 `std::printf`，额外指定 `-Wl,--as-needed` 复测后仅直接依赖 libc.so.6，文件仍为 14,472 B。使用其他 C++ 功能时应重新检查实际依赖。

表单在 300 × 72 像素内折成两行，每行一个 212 像素输入框和一个 80 像素按钮。列表共有十万行，行高 20 像素，视口高 105 像素，向下滚动 65 像素。可见范围为 `[3, 9)`，连同预取共请求 `[1, 11)` 的十行。统一输出依次是行数、四个矩形的 x/y/宽/高、请求行数、请求范围、可见范围和第一条请求行的纵坐标。

```text
2 10 20 212 32 230 20 80 32 10 60 212 32 230 60 80 32 10 1 11 3 9 -45
```

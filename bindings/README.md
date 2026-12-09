# aUILib 多语言接入

示例通过 64 位小端 C ABI 调用当前 CPU 的汇编库。绑定只在宿主侧使用，构建原生库不需要任何语言运行时。示例在内存中画圆角矩形、编辑 UTF-8 文本并验证 64 位掩码。成功时打印 `e46c560f`，不会创建桌面窗口。

## 选择原生库

在解压后的项目根目录执行。Linux SDK 已经包含以下常用配置及其他预编译文件，选择一个目录即可。

| 目录 | 内容 | 导出数 |
| --- | --- | ---: |
| lib/core | 全部核心功能，无图形系统依赖 | 43 |
| lib/wayland | 核心 + Wayland | 50 |
| lib/x11 | 核心 + X11 | 47 |
| lib/desktop | 核心 + Wayland + X11 | 54 |
| lib/input-full | 输入示例所需的四项输入功能、栅格、编辑和文字 | 22 |
| lib/complete | 全核心与 Linux 适配器 | 69 |

```sh
export AUILIB_DIR="$PWD/lib/core"
export AUILIB_PATH="$AUILIB_DIR/libaui.so"
export LD_LIBRARY_PATH="$AUILIB_DIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
```

如果用的是源码包，先在根目录运行下面的命令，生成示例所需的最小模块组合，然后执行上面的环境变量设置。

```sh
python3 build.py lib --manifest profiles/bindings.json --output lib/core
```

示例组合只选用 raster、edit、focus 和 route。完整核心可用 `python3 build.py lib --full --output lib/core`，需要平台适配时追加 `--platform wayland`、`--platform x11` 或在 Windows 上追加 `--platform win32`。同一程序只分发实际使用的库。未编入的函数不可调用。

## Python 3.9+

```sh
PYTHONPATH=bindings/python python3 bindings/python/example.py
```

也可通过 `python3 -m pip install ./bindings/python` 或安装提供的 wheel。绑定使用标准库 ctypes。安装 wheel 后仍需指定原生库路径。

```python
import auilib as a
lib = a.load("lib/core/libaui.so")
canvas = a.Canvas(lib, 320, 200)
canvas.round(20, 20, 160, 48, 8, 0xff36d9ba)
print(hex(canvas.pixels[40 * 320 + 60]))
```

`a.raw` 提供结构体、常量和回调类型。通过 `hasattr(lib, "aui_wl_apply")` 检测可选符号。原始接口中的文本参数传 UTF-8 bytes，便利类 Editor 接受 str。

## C 和 C++17

```sh
gcc -std=c11 -Iinclude bindings/c/example.c -L"$AUILIB_DIR" -laui -o demo-c
./demo-c
g++ -std=c++17 -Iinclude bindings/cpp/example.cpp -L"$AUILIB_DIR" -laui -o demo-cpp
./demo-cpp
```

C 使用 include 下的公开头文件。C++ 可直接调用 C ABI，也可包含 bindings/cpp/aui.hpp 使用 aui::Canvas 和 aui::Editor。平台头按需包含。链接静态库时在宿主对象之后指定 libaui.a，必要时追加对应系统库。

## Rust 1.82+

```sh
cargo run --offline --manifest-path bindings/rust/Cargo.toml --example draw
```

将 `auilib = { path = "相对于宿主 Cargo.toml 的 bindings/rust 路径" }` 写入 dependencies。构建脚本读取 AUILIB_DIR，运行时仍由系统动态加载器查找共享库。Canvas 和 Editor 管理缓冲区。全部底层声明在 auilib::sys，原始指针调用需要 unsafe。

## C# / .NET 8

```sh
dotnet run --project bindings/csharp/example/Example.csproj
```

应用引用 bindings/csharp/AuiLib.csproj。AuiLib.Canvas 不要求调用方使用 unsafe。AuiLib.Native 使用 P/Invoke，直接操作指针需启用 AllowUnsafeBlocks。也可用 Mono 编译运行。

```sh
mcs -unsafe -target:library -out:AuiLib.dll bindings/csharp/Aui.cs bindings/csharp/Canvas.cs
mcs -unsafe -r:AuiLib.dll -out:Example.exe bindings/csharp/example/Example.cs
mono Example.exe
```

## Java 22+

```sh
javac --release 22 -d build/java bindings/java/auilib/Aui.java bindings/java/Example.java
java --enable-native-access=ALL-UNNAMED -cp build/java Example "$AUILIB_PATH"
```

使用 JDK Foreign Function & Memory API。Aui 的构造参数为库路径和 Arena。函数按首次调用解析，可用 lib.has 检查符号。Arena 关闭后不能继续调用或读取其内存。unsigned 参数使用对应位宽的 int 或 long 位模式。

## LuaJIT 2.1

```sh
LUA_PATH="$PWD/bindings/luajit/?.lua;;" luajit bindings/luajit/example.lua
```

使用 LuaJIT FFI。常量位于模块的 C 字段，load() 返回原生库句柄。普通 Lua 解释器不支持此接口。

## ABI 和生命周期

- 选择匹配调用进程 CPU 的库。交叉编译见[架构说明](../docs/architectures.md)。C 的 int、BOOL 均为 32 位，Linux X11 Window 为 64 位，平台句柄按原生指针传递。Windows 使用 aui.dll，放在应用程序目录或显式指定绝对路径。Windows 原生调用未在本次 Linux 测试中执行。
- AuiSurface.stride 以像素计，像素为 0xAARRGGBB。缓冲区必须在整个调用期间有效。AuiEdit 会保存缓冲区地址，必须在整个编辑器生命周期内保持有效，托管内存应固定或使用非托管内存。UTF-8 位置为字节偏移。
- 传递回调时，保持回调和上下文存活，禁止让异常跨越原生边界。C# 的 handler 存函数指针，示例使用 GC.KeepAlive。Wayland 状态在注册后不得移动，并应在销毁 surface 前调用 aui_wl_dispose。
- 宿主负责窗口、事件循环和排字。平台调用见 [平台指南](../docs/platforms.md)。语言绑定不会将不存在的后端补进库。

## 维护和验证

```sh
python3 tools/bindings.py --check
python3 tests/bindings.py --strict
```

修改头文件后的生成命令为 `python3 tools/bindings.py`。生成器只支持本项目当前使用的 C 声明子集。测试在 Linux 下用 C 编译器核对结构体大小、字段偏移和常量，编译并运行各语言示例。需 GCC、G++、Python、Wayland 开发头及各语言工具链。省略 --strict 会跳过未安装的可选工具链。


## 输入事件

头文件见 [aui_native.h](../include/aui_native.h)。绑定按可用导出调用接口，使用裁剪版动态库时先确认已选中所需模块。返回的事件载荷由窗口持有，调用下一次 poll 前将需要保留的内容复制到宿主内存。Python 的完整中文批次测试见 [ime_python.py](../tests/input/ime_python.py)。来自剪贴板和拖放的文本长度不含末尾 NUL。处于托管运行时的用户需要保证传入指针在调用时有效。

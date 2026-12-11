# aUILib

aUILib 是一个手写汇编的 Fluent 风格 UI 库。Linux 核心面向 x86-64、AArch64 和 RV64GC，Windows 适配器面向 x86-64。连下图的演示程序 Material Studio 一起算，发布文件也在 **100,000 字节**以内。

<img src="docs/material-studio.png" alt="Material Studio 在山景上绘制毛玻璃面板，可调节模糊半径和着色层透明度" width="560">

[SDK 与多语言接入](docs/sdk.md) · [Aulc · 48.4 KiB 科学和程序员计算器](samples/Aulc/) · [P12 至 P18 开发计划和验收记录](docs/roadmap.md)

## 单文件分发

把用到的汇编模块直接链接进应用，用户无需另装 aUILib。Linux x86-64 的只读目录预览含 C 宿主、中文输入、剪贴板、拖放、系统目录选择、后台唤醒及滚动日志，当前体积见[稳定性验收](docs/stability.md)。运行依赖系统 Wayland、xkbcommon、Pango/Cairo、GLib、GObject 和 libc。系统选择器不可用时可以手动输入。

```sh
sh examples/form/linux.sh build/form profiles/tea-preview.json
./build/form/example
```

[当前验收和复建](docs/stability.md) · [P11 发布记录](docs/release.md) · [表单控件](docs/forms.md) · [系统服务](docs/services.md) · [移动端增量](docs/mobile-cost.md)

## Linux 原生输入示例

在原生 Wayland 窗口内使用输入法、Ctrl+C/X/V、文本与 URI 列表拖放、按键重复。四个选项可以单独编译。示例使用 C，窗口、事件、数据交换和编辑器均由汇编实现。运行前准备 Wayland、XKB、Pango/Cairo 开发库及 LLD。

```sh
python3 build.py lib --compact --manifest profiles/input-full.json --output build/all-input
gcc -Os -Iinclude -include build/all-input/auimanifest.inc examples/input.c -Lbuild/all-input -laui -Wl,-rpath,'$ORIGIN' -o build/all-input/example
build/all-input/example
```

Linux SDK 解压后可直接运行 `./lib/input-full/example`。若解压工具未保留执行权限，执行 `chmod +x lib/input-full/example`。详见[接口约定与裁剪](docs/native.md)、[开发验收记录](docs/plan.md)和[隔离桌面测试](tests/input/lab/README.md)。

## 适合做什么

给现有程序加个设置面板，用不着换掉原来的窗口和事件循环。aUILib 直接往像素缓冲区里画按钮、开关、滑块、单行输入框和滚动条，处理鼠标、键盘输入和动画。文字可由应用绘制，也可选用位图字形或 Pango。

Linux x86-64 可直接使用[原生 Wayland 窗口](docs/native.md)，包括分数缩放、双缓冲、键鼠事件和可选背景模糊。

图里的山景由[演示程序](examples/landscape.h)绘制，aUILib 只模糊面板覆盖的部分。系统支持时，也可以透过窗口看到模糊的桌面。在 niri 和 Hyprland 下，演示程序右上角的 `Tile / Float` 用来切换平铺和浮动。

[应用清单和输入控件](docs/manifest.md)介绍如何通过 `auimanifest.json` 设置窗口策略，以及如何处理 UTF-8 输入、选区与滚动。

## 多语言调用

[绑定和可运行示例](bindings/README.md)涵盖 C、C++17、Python、Rust、C#、Java 22+ 和 LuaJIT。各语言通过 C ABI 调用同一个汇编库。用 `profiles/bindings.json` 可以只构建示例需要的四个模块。

## 按需编译

[交互扩展](docs/interaction.md)包括动作映射、焦点、触控手势、字素位置、编辑事务和语义快照。v2 清单单独选择，旧应用不会自动加入。

[模块和构建指南](docs/modules.md)列出 38 个可选模块。根目录清单用于 Material Studio。应用可以单独选用按钮、布局、事件分发或输入控件。用 `--full` 获取全部核心导出。

[平台构建和调用示例](docs/platforms.md)覆盖 Wayland、X11 和 Win32。通过清单的 `platforms` 或命令行 `--platform` 单独选择。

```sh
python3 build.py lib --manifest profiles/button.json --output build/button
python3 build.py static --manifest profiles/form.json --output build/form
```

## 有多小

以下是 Material Studio 配置的文件大小，未经压缩，不含系统库和字体。发布上限按十进制 **100,000 字节**计算，不能通过 `--budget` 放宽。静态开发归档按最终链接进应用的内容计量。

| x86-64 | 动态库 | 加上演示程序 |
| --- | ---: | ---: |
| Windows（本机运行） | 8,192 B | 72,192 B |
| Linux（Wayland + X11，常规链接） | 13,728 B | 82,944 B |
| Linux（Wayland + X11，--compact） | 12,992 B | 78,112 B |

以上大小取决于工具链。[Windows 本机验收](docs/windows-validation.md)记录缩放、窗口操作、DWM 和资源检查；[稳定性验收](docs/stability.md)记录 Linux 全量配置、单文件示例及预算回归。

## 跑起来

准备好 Python 3.9+ 和 GCC，在项目根目录运行下面的命令。Windows 用 MinGW-w64，Linux 还需要 [X11、Wayland 和 Cairo 等开发包](docs/guide.md#构建依赖)。

```powershell
# Windows
python build.py demo
.\build\windows-x64\MaterialStudio.exe
```

```sh
# Linux
python3 build.py demo
./build/linux-x64/MaterialStudio
```

想看图里的山景，启动时加 `--local`。只编译动态库，把 `demo` 换成 `lib`。接入自己的程序可以从 [C 示例](docs/guide.md#画一块毛玻璃面板) 和 [头文件](include/aui.h) 开始。

## 技术栈

库内实现只用目标架构的汇编。清单由 Python 构建工具读取，平台适配函数也使用汇编，适配头只保留接口声明和类型。x86-64 使用 Intel 语法和 SSE2。ARM64 和 RV64 使用各自的标量实现，三者提供同一套 C 接口。演示程序用 C 编写，Windows 端用 Win32、GDI 和 DWM，Linux 端用 Wayland 或 X11，配合 Cairo 绘制文字。

## 接下来

[P12–P18 计划](docs/roadmap.md)中，接下来是 Windows 表单后端、按需控件和真实应用替换评估。[跨架构构建](docs/architectures.md)已在 Linux 三种架构验证全部 38 个核心模块，ARM64 和 RV64 目前使用 QEMU，完整桌面 SDK 仍面向 x86-64。

niri 26.04 上已验证平铺切换和桌面模糊。接下来要在 Hyprland 上实测平铺切换，在 KDE Plasma 上实测桌面模糊。这两项目前只做过模拟测试。

[使用与调试指南](docs/guide.md) · [AGPL-3.0-only](LICENSE)

# aUILib

aUILib 是个用 x86-64 汇编写的 Fluent 风格 UI 库，支持 Windows 和 Linux。连下图的演示程序 Material Studio 一起算，编译出来也不到 100 KB。

<img src="docs/material-studio.png" alt="Material Studio 在山景上绘制毛玻璃面板，可调节模糊半径和着色层透明度" width="560">

## 适合做什么

给现有程序加个设置面板，用不着换掉原来的窗口和事件循环。aUILib 直接往像素缓冲区里画按钮、开关和滑块，处理鼠标、键盘输入和动画。文字由你的程序绘制。

图里的山景由[演示程序](examples/landscape.h)绘制，aUILib 只模糊面板覆盖的部分。系统支持时，也可以透过窗口看到模糊的桌面。在 niri 和 Hyprland 下，演示程序右上角的 `Tile / Float` 用来切换平铺和浮动。

## 有多小

这是本次构建的文件大小，未经压缩，不含系统库和字体。合计超过 100,000 字节，[构建脚本](build.py)就会报错。

| x86-64 | 动态库 | 加上演示程序 |
| --- | ---: | ---: |
| Windows | 8,192 B | 73,216 B |
| Linux（Wayland + X11） | 13,256 B | 90,696 B |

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

核心用 GNU 汇编器（Intel 语法）和 SSE2，提供 C ABI。演示程序用 C 编写，Windows 端用 Win32、GDI 和 DWM，Linux 端用 Wayland 或 X11，配合 Cairo 绘制文字。

## 接下来

niri 26.04 上已验证平铺切换和桌面模糊。接下来要在 Hyprland 上实测平铺切换，在 KDE Plasma 上实测桌面模糊。这两项目前只做过模拟测试。

[使用与调试指南](docs/guide.md) · [AGPL-3.0-only](LICENSE)

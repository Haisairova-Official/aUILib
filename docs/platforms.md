# 平台适配器的编译与调用

本文覆盖的 13 个窗口特效适配函数位于 `src/platform/`，头文件只提供 ABI 声明和结构体。已有应用可以沿用函数名，重新编译宿主并链接包含相应平台的 aUILib。原来只包含头文件的做法现在会缺少链接符号。

## 构建

从项目根目录执行。每个变体使用独立的输出目录，避免覆盖其他应用的同名库。

```sh
# Linux，分别构建只含适配函数的静态库
python3 build.py static --manifest profiles/wayland.json --output build/wl
python3 build.py static --manifest profiles/x11.json --output build/x11

# 只要按钮和 Wayland，选择动态库
python3 build.py lib --manifest profiles/button.json --platform wayland --output build/button-wl

# 为 Material Studio 只编入 Wayland 窗口后端
python3 build.py demo --platform wayland --output build/wl-demo --smoke --probe

# 同时选择两个 Linux 后端
python3 build.py demo --platform wayland --platform x11 --output build/desktop
```

```powershell
# Windows x86-64，MinGW-w64
python build.py static --manifest profiles/win32.json --output build/win
```

`lib` 和 `static` 默认不链接平台库。`--full` 只打开全部核心模块。演示程序需要至少一个后端，未指定时在 Linux 使用 Wayland 和 X11，在 Windows 使用 Win32。命令行 `--platform` 覆盖清单，可重复指定，`--platform none` 用于不需要平台的核心库。错误平台会在构建前被拒绝。

应用清单示例

```json
{
  "version": 1,
  "platforms": ["wayland"],
  "modules": {"manifest": true, "button": true, "editPaint": true},
  "transparent": true
}
```

只需要适配器时将 `modules` 写成 `{}`。完全省略 modules 为兼容旧配置会启用所有核心模块。`transparent` 是宿主可读取的偏好，不能替代平台选择。自有 Makefile 可使用 `python3 tools/manifest.py auimanifest.json build/auimanifest.inc --make build/modules.mk`，将 AUI_SOURCES 中的路径加上 `src/` 前缀，预处理时加 `-include build/auimanifest.inc`，链接时在对象后追加 AUI_LIBS。

## 可直接编译的探测程序

[examples/platform_probe.c](../examples/platform_probe.c) 不创建窗口。它读取生成的编译宏，调用当前变体的公开接口。先运行上面的 static 构建命令。

```sh
gcc -Os -Iinclude -include build/wl/auimanifest.inc examples/platform_probe.c build/wl/libaui.a -Wl,--gc-sections -lwayland-client -o build/wl/probe
./build/wl/probe

gcc -Os -Iinclude -include build/x11/auimanifest.inc examples/platform_probe.c build/x11/libaui.a -Wl,--gc-sections -lXrender -lX11 -o build/x11/probe
./build/x11/probe
```

```powershell
gcc -Os -Iinclude -include build/win/auimanifest.inc examples/platform_probe.c build/win/libaui.a -Wl,--gc-sections -ldwmapi -luser32 -ladvapi32 -o build/win/probe.exe
.\build\win\probe.exe
```

静态库链接顺序为宿主对象、libaui.a、系统库。动态库可把上例的 `build/wl/libaui.a` 换成 `-Lbuild/wl -laui -Wl,-rpath,'$ORIGIN'`，让可执行文件和 libaui.so 同目录。仅包含一种适配器头文件时无需在宿主中强制包含生成的 .inc，示例使用它来选择后端。

## Wayland

包含 `aui_wayland.h`，需要 libwayland-client 1.20 及以上。每个窗口持有一个地址稳定、初始为零的 AuiWaylandBlur。以下是宿主不同阶段的调用片段，完整代码见 [examples/wayland.c](../examples/wayland.c)。

```c
AuiWaylandBlur blur = {0};
// registry.global 和 global_remove 两个回调内分别调用
aui_wl_global(&blur, registry, id, name, version);
aui_wl_remove(&blur, id);

// 注册监听后由宿主完成两次 roundtrip，之后正常分发事件
int provider = aui_wl_available(&blur);
// 每帧 commit 前调用，宽高用 surface 逻辑尺寸
int active = aui_wl_apply(&blur, compositor, surface, width, height, 1);
// 关闭模糊时调用，随后由宿主提交
aui_wl_clear(&blur);
// 销毁 surface 和断开 display 之前调用
aui_wl_dispose(&blur);
```

`aui_wl_capabilities` 是内部注册的能力监听回调，应用通常无需手动调用。provider 为 0、1、2 分别代表不可用、EXT、KDE。active 表示请求已设置，实际效果由合成器决定。宿主仍需提交带透明度的预乘 ARGB 表面。

## X11

包含 `aui_x11.h`。先选择视觉格式，再用相应的深度和 colormap 创建窗口。示例见 [examples/linux.c](../examples/linux.c)。

```c
Visual *visual = aui_x11_argb_visual(display, screen);
int composited = aui_x11_composited(display, screen);
int blur = visual && composited && aui_x11_blur_available(display, screen);
// 已使用 ARGB visual 创建 window 后
if (blur) aui_x11_set_blur(display, window, 0, 0, width, height);
XFlush(display);
// 取消时传零宽高
aui_x11_set_blur(display, window, 0, 0, 0, 0);
XFlush(display);
```

ARGB 和合成器可用不保证 KWin 模糊属性存在。32 位属性在 Linux x86-64 的 Xlib 调用边界仍使用原生 long 数组。

## Win32

包含 `aui_win32.h`。宿主拥有 HWND，在窗口创建后和系统设置改变时重新应用。示例见 [examples/windows.c](../examples/windows.c)。

```c
BOOL allowed = aui_win32_can_blur();
BOOL active = allowed && aui_win32_backdrop(hwnd, TRUE);
// 关闭时
aui_win32_backdrop(hwnd, FALSE);
```

can_blur 检查合成、高对比度和透明度设置。实际启用以 backdrop 的结果为准。启用失败会尝试恢复普通边框和背景类型，此时宿主应使用不透明绘制。

## 自测

Linux 上运行 `python3 tests/platform/check.py` 检查三套 ABI、导出、失败回滚和 Linux 依赖隔离。安装 LLVM 后还会交叉链接 Win64 DLL 并检查导入导出。它不验证真实 Windows 桌面效果。运行 `python3 build.py demo` 后可用 `python3 tests/wayland/check.py` 测试隔离合成器。

原生窗口、IME、剪贴板、拖放和键盘重复由独立模块提供。见[原生窗口指南](native.md)。

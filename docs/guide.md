# aUILib 使用与调试指南

[返回项目首页](../README.md)

## 构建依赖

只编译核心库或跑单元测试，需要 Python 3.9+ 和 x86-64 GCC。Windows 下用 MinGW-w64。构建脚本默认调用 `gcc`，也可以通过环境变量 `CC` 指定编译器路径。

Linux 版 Material Studio 把 X11 和 Wayland 两个后端编进同一个可执行文件。编译时要装齐两边的开发包，使用原生 Wayland 时无需启动 X 服务器。可以在项目根目录运行下面的命令检查依赖。

```sh
pkg-config --modversion x11 xrender cairo wayland-client wayland-cursor wayland-protocols
wayland-scanner --version
```

建议使用 libwayland 1.20 或更新版本。`wayland-protocols` 需要包含 xdg-shell、viewporter 和 fractional-scale-v1 的 XML 文件。只做 `lib` 和 `test` 两个目标可以跳过这些依赖。

## 运行 Material Studio

[按首页的命令构建](../README.md#跑起来)后，Windows 下的 `MaterialStudio.exe` 和 `aui.dll` 在 `build/windows-x64/`，Linux 下的 `MaterialStudio` 和 `libaui.so` 在 `build/linux-x64/`。移动程序时请把对应动态库一起带上。下文的 `./MaterialStudio` 命令都从 Linux 构建目录运行。

- **Desktop glass** 打开后，左侧直接透出桌面，拖动窗口可以看到后景改变。用 **Desktop tint** 控制着色强度，**Panel opacity** 调整右侧面板的着色层，**Next tint** 切换三种颜色。系统合成器控制模糊半径。
- 关闭 **Desktop glass** 就会回到程序绘制的山景。此时 **Blur radius** 调整窗口内模糊，**Next scene** 切换三幅背景。系统不支持桌面毛玻璃时，首个开关显示 **Frosted glass**，用于启停场景面板毛玻璃。
- **Dark mode** 切换主题。按 Tab 或 Shift+Tab 切换焦点，空格或 Enter 激活控件，左右键调节滑块，Esc 退出。

开关滑动与主题过渡为 180 ms，悬停为 125 ms，按压为 95 ms，键盘调节滑块为 110 ms。鼠标拖动直接跟手。背景场景交叉淡化为 300 ms，桌面着色切换为 280 ms。动画完成后停止帧刷新。Windows 关闭系统动画时直接显示最终状态。

## 窗口缩放与平铺

Material Studio 在 Windows、X11 和 Wayland 共用自绘标题栏，背景延伸到顶边。右上角使用几何线条绘制最小化、最大化或还原、关闭按钮，悬停过渡为 115 ms。按住按钮拖出后松开会取消操作。标题栏绘制与命中测试位于 `examples/demo.c`，随演示程序编译。

拖动顶部空白处移动窗口，拖动边缘或角落调整尺寸，双击标题栏最大化或还原。默认窗口为 880 × 560 个逻辑像素，包含 44 个逻辑像素高的标题栏。宽度小于 704 个逻辑像素时，示例隐藏左侧装饰，将面板居中。控件和文字按目标像素重新绘制，场景按原比例裁剪。Windows 和 X11 最小内容区为 400 × 460 个逻辑像素，Wayland 提示最小窗口为 240 × 310，便于放在窄列中。

- Windows 使用每显示器 DPI 感知，处理 WM_DPICHANGED、窗口缩放和最大化。X11 监听 Xft.dpi，也可用 `AUI_DPI=144 ./MaterialStudio --x11` 指定 DPI。
- 在 Wayland 会话中默认优先原生后端。显式运行 `./MaterialStudio --wayland` 可禁止退回 X11，`./MaterialStudio --x11` 强制使用 X11。Wayland 使用 xdg-shell、wl_shm、fractional-scale-v1 与 viewporter，缺少分数缩放协议时使用输出整数倍率。
- 在 niri 或 Hyprland 的原生 Wayland 会话中，标题栏右上角的 **Tile / Float** 在平铺与浮动之间切换。此按钮位于最小化按钮左边，没有键盘绑定。窗口宽度小于 300 个逻辑像素时只显示分栏图标。Wayland 全屏时隐藏标题栏。环境须能访问当前合成器的 IPC 和 PATH 中的 `niri` 或 `hyprctl`。未检测到会话和工具时不显示此按钮。
- 演示以 `io.azklib.aUILib` 作为 app ID。点击时按进程 ID 和 app ID 匹配唯一窗口，向 niri 发送目标窗口 ID，向 Hyprland 发送目标地址。找不到唯一匹配或调用失败时，带文字的按钮会显示 Retry。切换不修改桌面规则。
- 在 niri 26.04 的实际嵌套会话中测试了 240、320、520、1060 像素宽的平铺、背景模糊，以及同一窗口平铺 → 浮动 → 平铺。Hyprland 的 Lua 和旧版命令通过模拟 CLI 验证。还没有在真实的 Hyprland 会话里测试。

## 系统背景支持范围

| 平台 | 自动模式 | 限制 |
| --- | --- | --- |
| Windows 11 Build 22621 及以上 | DWM Desktop Acrylic，扩展玻璃框架至整个客户区 | 禁用透明或使用高对比度时回退。窗口失焦时系统可能显示实色。 |
| 原生 Wayland | 优先 ext-background-effect-v1，后备 KDE blur | niri 的背景效果由合成器配置控制。Hyprland 可按规则模糊透明窗口，即使未公告协议也会尝试透明路径。 |
| Linux X11 / XWayland | 检查 32 位 ARGB Visual、合成管理器及 KWin 公告的模糊属性 | 需要窗口管理器或合成器实际支持。切换平铺与浮动请使用原生 Wayland 后端。 |
| 已启用背景模糊的 picom | 用 `./MaterialStudio --desktop` 显式使用透明窗口 | picom 必须配置模糊规则。仅开启合成而未配置模糊时可能只有透明效果。 |

平台适配器需要在构建时显式选入库，参见[平台构建与调用](platforms.md)。

Windows 使用 `aui_win32_backdrop(hwnd, TRUE)`，并把预乘 BGRA 通过 SRCCOPY 提交。集成时包含 `include/aui_win32.h`，链接 dwmapi、user32 和 advapi32。关闭时传 FALSE，系统设置改变时重新探测。

X11 使用 `include/aui_x11.h`。在创建窗口前以 `aui_x11_argb_visual` 选择带 Alpha 的 Visual，配套创建 Colormap。通过 `aui_x11_blur_available` 检查能力，再调用 `aui_x11_set_blur(display, window, 0, 0, width, height)` 写入窗口模糊区域。宽高为零会移除请求。使用 Cairo SOURCE 提交预乘 ARGB，防止多次重绘累积成不透明窗口。示例会监测合成器丢失与恢复。

原生 Wayland 适配器见 [aui_wayland.h](../include/aui_wayland.h)。将 registry 的 global / global_remove 事件转给适配器，等待能力公告后在提交前用 `aui_wl_apply` 设置窗口的逻辑模糊区域。尺寸变化、能力撤销或恢复后重算区域。先释放效果对象，再销毁 wl_surface。Wayland 窗口管理和切换逻辑见 [wayland.c](../examples/wayland.c) 与 [tiling.c](../examples/tiling.c)。

由合成器处理后景，应用不读取桌面截图。`--local` 从山景启动。Linux 在本次运行中只使用本地场景。Windows 如果支持 DWM 毛玻璃，仍能用开关切回桌面。`--desktop` 请求桌面效果，适用于已经配好模糊规则的 Linux 合成器。如果合成器不提供模糊，强制透明可能只透出清晰后景。未强制时，不支持背景协议的通用 Wayland 环境自动使用本地场景。

## 核心接口

- `aui_paint_dpi` 和 `aui_event_dpi` 沿用对应旧接口的参数并在末尾增加整数 DPI。传入物理像素边界和鼠标位置，DPI 按 48 至 768 限制，96 为基准。按钮圆角、焦点框、开关内边距、滑块位置和输入取值共用缩放规则。原有接口仍按 96 DPI 工作。
- `aui_animate(&motion, target, dt, duration)` 使用 Smoothstep 缓动。值域 0 至 1000，时间单位为毫秒。初始状态清零或以时长 0 定位。每次传单调时钟增量，静止后首帧传 0。返回 1 时继续请求下一帧，返回 0 仍须提交最终画面。中途反向时从当前值继续。
- `aui_crossfade(dst, src, count, weight)` 按像素混合两幅画面，权重 0 至 256。
- 绘制开关动画时，复制一份控件，把副本的 `value` 设为 0 至 1000 之间的滑钮位置，再向 `aui_paint` 传入 `AUI_SWITCH_TWEEN`。原控件的值仍是 0 或 1。
- `aui_matte(white, black, count)` 从黑底和白底上绘制的同一内容还原预乘 ARGB，结果写入 white。两次绘制的颜色与几何形状必须一致。示例通过它保留 GDI 字形的抗锯齿和透明背景。

| 接口 | 约定 |
| --- | --- |
| `aui_round` | 裁剪并混合抗锯齿圆角矩形，颜色为 0xAARRGGBB。目标画布为不透明 0xFFRRGGBB，stride 按像素计。 |
| `aui_blur` | 以复制边缘方式做一次横向和纵向滑动方框模糊。输入行紧密排列，另需一块等大的独立工作区。半径上限 64，非正值保持原样。 |
| `aui_glass` | 在面板内部采样，连续两次方框模糊，再着色并合成圆角边缘。矩形须完全在画布内，两块独立工作区各容纳 w × h 个像素。成功返回 1。 |
| `aui_event` | 传入清零初始化并跨帧保留的 AuiInput，及顺序固定的控件数组。返回触发或数值变化的控件序号，从 1 开始。0 表示没有触发，焦点与悬停仍可能变化。 |
| `aui_paint` | 使用 AuiTheme 和状态标志绘制按钮、开关或滑块。文本由宿主绘制。96 DPI 下滑块宽度须大于 18 像素，数值 0 至 100，开关值为 0 或 1。 |

完整接口见 [aui.h](../include/aui.h)，交互与绘制示例见 [demo.c](../examples/demo.c)。像素坐标的绝对值和画布各边最大为 16,384。调用者需保证指针有效、缓冲区足够且互不重叠。

## 画一块毛玻璃面板

`aui_glass` 只会模糊画布上已经画好的像素。要让窗口透出桌面，请看[系统背景支持范围](#系统背景支持范围)。

这里的面板从 `(24, 24)` 开始，宽 320、高 200，因此画布至少要有 344 × 224 个像素。`stride` 表示每行占多少个像素。

```c
#include "aui.h"

static uint32_t layer[320 * 200], scratch[320 * 200];

int draw_panel(uint32_t *frame, int width, int height, int stride) {
    AuiSurface surface = {frame, width, height, stride};
    AuiRect panel = {24, 24, 320, 200};
    return aui_glass(&surface, &panel, 16, 12, 0x99faf9ffu, layer, scratch);
}
```

在背景绘制之后、文字和控件之前调用。每帧先恢复未模糊的背景，否则模糊会逐帧累积。示例的静态工作区供单线程顺序复用，多个并行调用需要各自的缓冲区。编译时加 `-Iinclude`，链接时在目标文件后加 `-Lbuild/windows-x64 -laui` 或 `-Lbuild/linux-x64 -laui`，部署时让系统加载器能找到对应动态库。

## 构建与检查

下面的命令从项目根目录执行。

```powershell
python build.py all --smoke --probe
.\build\windows-x64\MaterialStudio.exe
```

```sh
python3 build.py all --smoke --probe
./build/linux-x64/MaterialStudio
```

无显示服务器时用 `python3 build.py test`。仅构建动态库用 `lib`，构建库与示例用 `demo`。测试程序链接刚生成的动态库，覆盖方框模糊、抗锯齿、裁剪、输入、标题栏命中与全屏隐藏、面板合成、缓动反向、像素混合和预乘 Alpha。Windows 的 `--snapshot preview.bmp` 导出应用内部场景，无法包含系统合成出的背景。

`--smoke` 在 Windows 和 X11 上离屏绘制一帧，在 Wayland 上会向合成器提交一帧。Linux 两个后端都需要连接对应的显示服务器。`--probe` 检查当前会话中 DWM 调用是否成功或当前 Linux 后端是否检测到模糊协议。即使探测成功，合成器也可能按桌面设置关闭模糊。开发验证另用独立后景窗口改变图案，在 Windows 11 DWM 和 Linux Xvfb + picom 下检查了合成后的边缘过渡、背景变化和模式切换。KWin 的属性切换使用模拟公告验证，尚未在真实 KDE 会话中实测。

Linux 上可在完成构建后运行 `python3 tests/wayland/check.py`。另需 wayland-server 开发包和提供 ext-background-effect-v1.xml 的 wayland-protocols。测试通过私有 socket 模拟合成器，核对 100%、125%、150% 缓冲尺寸、模糊区域和能力变化。切换按钮通过模拟的 niri / hyprctl 校验目标窗口，不操作当前桌面。

## 内存与限制

100,000 字节的上限只针对动态库和演示程序这两个文件。编译器和链接器版本可能影响文件大小。

单幅 880 × 560 的 32 位画布占 1,971,200 字节。演示另有背景、交叉淡化、黑底重绘和面板工作区。核心不自行申请堆内存。帧缓冲按尺寸分配，上限为单边 16,384 和总计 33,554,432 像素。当前示例使用自适应布局，尚未提供通用布局引擎、文本编辑、输入法与无障碍桥接。当前仅支持 x86-64，不兼容 WinUI API。

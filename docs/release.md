# P11 发布预览与体积实测

2026-12-09 的 P11 历史记录。本文保留当时的产物和测试数据；当前体积与 Windows 本机覆盖见[稳定性验收](stability.md)。现行发布硬上限为 100,000 字节，原记录中的 100 KiB 不再作为构建门槛。

分发目标是让用户下载一个应用，直接使用系统已有的窗口、文字与输入服务。先看最终程序的增量，再决定要启用哪些模块。开发用静态归档、测试工具、SDK 和符号表不随应用分发。

## 运行只读预览

在 Linux Wayland 桌面准备编译器、Python、LLD、pkg-config、Wayland、xkbcommon 和 Pango/Cairo 开发文件。仓库根目录执行

```sh
sh examples/form/linux.sh build/form profiles/tea-preview.json
./build/form/example
```

拖一个本地目录到源目录框，再拖一个到输出目录框。也可点击“选择”打开系统选择器，或直接输入路径。按回车或点击“预览”。后台线程检查两个目录并列出源目录的前 128 项。进度按这次预览的上限显示，读取结束后到 100%。程序不会提取、创建输出目录或改写文件。失败会把焦点交回有问题的输入框。后台通知通过 eventfd 合并，和窗口、选择器一起阻塞等待。P15 起可按 Esc 取消，关闭窗口时撤销工作线程的通知权限，详见[阻塞目录与取消](p15-preview.md)。

应用只需复制 `example`。已静态链接所选 aUILib 汇编段，宿主用 C。动态依赖为系统 libc、Wayland client、xkbcommon、Pango、PangoCairo、Cairo、GLib、GObject。可选的系统选择器运行时尝试加载 libsystemd.so.0 并访问桌面 Portal，缺失时可以手动填写。没有 GTK、Qt、SDL、独立的 libaui.so 或专用运行时包。目标机仍须具备兼容的系统库、桌面与中文字体。构建机和目标机的 libc 版本也须兼容。

## 用户拿到的文件

单位为字节。各架构的空壳是返回 0 的 C 程序，使用相同编译器、链接参数和段裁剪选项。完整预览的增量含界面、应用逻辑、导入和对齐。最右列另用最小消费者从全量静态库只调用 `aui_step`，与其自身空壳对照，验证未使用的控件及平台确实被丢弃。

| Linux | C 空壳 | 基本表单 | 加系统选择器 | 完整预览 | 预览增量 | 仅 step 增量 |
|---|---:|---:|---:|---:|---:|---:|
| x86-64 | 4,160 | 61,336 | 69,392 | 76,608 | 72,448 | 176 |
| ARM64 | 4,864 | 59,104 | 67,416 | 74,768 | 69,904 | 184 |
| RV64GC | 4,528 | 53,056 | 60,184 | 66,768 | 62,240 | 256 |

上表使用 P11 宿主。P10 归档中的两个程序早于滚动处理和测试跟踪的调整，数值见[系统服务](services.md)。[移动端记录](mobile-cost.md)给出同一空壳加 Android 表单后的已签名 APK 增量以及 Apple 链接模型，单列 DEX、宿主与系统服务的差异。

## 库的门槛

下表是未压缩的紧凑动态库。核心限 16 KiB，常用桌面配置限 64 KiB，最后两列当时各限 100 KiB。六个冻结的 x86-64 配方与 P5 基准相比均增加 0 B，其中原 complete 为 53,824 B。全量另建，包含 38 个核心模块、16 个扩展和当前 CPU 已实现的全部 Linux 适配器。

| Linux | 核心 | wayland-desktop | 核心与全部扩展 | 核心与可用适配器 | 再加全部扩展 |
|---|---:|---:|---:|---:|---:|
| x86-64 | 15,000 | 49,520 | 24,072 | 88,304 | 97,168 |
| ARM64 | 11,968 | 47,208 | 20,216 | 80,704 | 88,800 |
| RV64GC | 11,080 | 43,976 | 18,184 | 73,696 | 80,640 |

选择 AT-SPI 自动带入语义快照。只有 x86-64 包含 X11。ARM64、RV64 仍无 x11.S，依赖它的冻结 complete 保留为不支持。各平台的 maximal 不能按功能相同解读。Windows 使用导入声明，Apple 归档只核对 Mach-O 和模拟导入。Android 原生库不含可选 Dalvik 回调的体积，完整签名包见[服务实测](services.md)。

| maximal 目标 | 文件 B | .text B | 只读数据 B | 直接依赖和运行覆盖 |
|---|---:|---:|---:|---|
| Linux x86-64 | 97,168 | 51,514 | 9,581 | 预览的八项加 GIO、X11、Xrender。主机原生，嵌套 niri |
| Linux ARM64 预览 | 88,800 | 45,112 | 9,490 | 预览的八项加 GIO。QEMU 运行，实体设备待验 |
| Linux RV64GC 预览 | 80,640 | 36,762 | 9,490 | 预览的八项加 GIO。QEMU 运行，实体设备待验 |
| Android ARM64 预览 | 39,504 | 27,284 | 3,065 | libandroid、libc。模拟器分模块运行，实体手机待验 |
| iOS ARM64 预览 | 73,408 | 26,000 | 2,967 | 静态归档，UIKit、Foundation 等导入待 SDK 链接 |
| iOS 模拟器 ARM64 预览 | 73,408 | 26,000 | 2,967 | 独立静态归档，未运行 Apple 模拟器 |
| Windows x86-64 预览 | 25,600 | 19,734 | 3,516 | advapi32、dwmapi、user32。交叉链接，未运行 |

Linux maximal 每窗口固定状态 6,120 B。预览选定的每窗口状态 6,088 B，应用侧静态 .bss 为 227,024 B（x86-64）或 226,992 B（ARM64、RV64），含文本布局工作区和日志。每条 Portal 请求固定 552 B，AT-SPI 桥每树为 176 × (节点数 + 2) B，字符串、系统对象另计。Android 每活动后端 40 B，iOS 每视图 176 B，另选选择器 40 B、无障碍 64 B。Windows 适配器无持久窗口状态。逐段计量见 report.json 和 linked.json，文件还有符号、导入、对齐和重定位只读区。

## 实际运行

- 三个 Linux 目标在隔离的 niri 175% 缩放下通过同一套交互测试。覆盖中文和表情退格、复制、Tab、粘贴、长路径横滚和 Home、远端 URI 拒绝、双中文目录拖入、错误恢复、后台唤醒、80 条日志、三行滚轮、拖动滑块和目录内容不变。原 TeaGFX-Extractor 的 SDL3 测试和提取回归在副本中单独运行，原工程保持不变。
- 本机为 ThinkPad E14 Gen 7，Core 5 220H，Arch Linux 7.3.7，niri 26.04，Xvfb 软件绘制。x86-64 预览以 --trace 和 Wayland 客户端日志测量。7 次新进程到首个有缓冲的提交中位 66.102 ms，未清操作系统页缓存。静止 5 秒，两个持续存在的线程在 schedstat 中的调度次数、CPU 时间和客户端协议字节增量均为零。
- 预览 144 个条目中的 128 项，列表共 132 行，60 次滚轮输入对应 60 次位置变化及缓冲提交。axis 到 commit 中位 1.024 ms，P95 1.546 ms，最大 1.677 ms。测量终点在客户端，不含合成器和显示延迟。
- VmHWM 为 28,304 KiB。另一次 Heaptrack 记录活跃申请峰值 3,403,075 B。两份 597 × 744 RGBA 缓冲共 3,553,344 B。滚动从 60 扩到 240 次，堆峰值和退出留存均多 8 B。退出时有约 3.14 MB 的留存分配，包含字体与绘图库缓存，本次检查不能证明没有泄漏。内存口径有重叠，不应相加。
- ARM64 和 RV64 的运行来自用户态模拟，未将这些计时用于真机性能结论。Windows、Apple 缺少本机运行数据。未用不同功能范围的库尺寸推断相对于 GTK、Qt 或 Electron 的速度与内存差异。

## 复建与核查

使用 GCC 16.2.1、GNU as 2.47、LLVM/Clang/LLD 23.1.5、NDK r28c。需 strace、QEMU 用户态、交叉 sysroot 和桌面开发包。完整的对照用同一版本工具链在源目录和干净解包目录分别执行。移动端应用命令见[移动开销](mobile-cost.md)。

```sh
python3 tests/arch/sysroots.py "$ROOTS" --wayland --portal
python3 tools/release_audit.py --sysroots "$ROOTS" --ndk "$NDK" --output "$OUT/lib"
python3 tests/release/linked.py --sysroots "$ROOTS" --output "$OUT/app"
sh tests/input/lab/start --build-dir "$OUT/app/x86_64-linux-gnu" --tea
python3 tests/release/desktop.py "$OUT/app/x86_64-linux-gnu/form/example" --output "$OUT/desktop"
# 在另一份解包目录中执行
python3 tools/release_audit.py --sysroots "$ROOTS" --ndk "$NDK" --output "$OUT/lib2" --compare "$OUT/lib/report.json"
python3 tests/release/linked.py --sysroots "$ROOTS" --output "$OUT/app2" --compare "$OUT/app/linked.json"
```

Linux 交叉交互测试将 --build-dir 换成对应目标，并加 --sysroot 指向该架构目录。桌面堆记录另加 --heaptrack 指向 Heaptrack 的安装前缀。完整审计涵盖 7 个目标、40 个配置，检查 40 个静态库和 34 个动态库。它追踪实际执行的编译命令并检查每个 .S 输入，独立构建 C 调用测试，核对 ABI、静态裁剪、动态导出与依赖。可选的 Android DEX 手写汇编另由 tests/android/services.py 复测。所有设备待验项均保留预览标记。

# 移动端静态链接成本

## Android 表单

同一个 NDK r28c、API 24、ARM64 和 16 KiB 对齐的 NativeActivity 壳，使用相同包名、清单、签名密钥和链接参数。空壳提交一帧纯色画布，表单直接链接 P9 的 `examples/form/android.c` 和 `form.c`。两者使用同一份 50,424 字节的 `profiles/form-android.json` 静态归档。空壳仅拉入 android.o，表单拉入 20 个成员。两者都不含 DEX，均直接依赖 libandroid.so、libc.so 和 libdl.so。

| 项目 | 空壳 B | 表单 B | 增量 B |
|---|---:|---:|---:|
| 剥离后的 ELF | 9,352 | 36,976 | 27,624 |
| 已签名 APK | 33,183 | 61,855 | 28,672 |
| .text | 2,436 | 23,152 | 20,716 |
| 其中汇编归档的指令和段内常量 | 2,232 | 16,521 | 14,289 |
| 其中 C 应用与宿主 | 108 | 6,532 | 6,424 |
| .rodata | 0 | 2,728 | 2,728 |
| .data.rel.ro | 136 | 136 | 0 |

两份 .text 都包含 96 B 启动代码，表单另有 3 B 对齐填充。每个 Activity 的汇编后端状态 40 B，表单另有 56,688 B 宿主状态，含日志 36,864 B、历史文本 14,336 B、路径和预编辑存储 4,096 B。保存时另申请 2,048 B。状态尺寸由所选清单下的 NDK 类型布局和后端常量核对，不能与包含这些对象的进程堆重复相加。

```sh
python3 tests/release/mobile.py --sdk "$ANDROID_SDK_ROOT" --output build/mobile
```

给命令加 `--serial emulator-5582` 才安装并测量，需使用独立的 720×1280 竖屏 AVD。脚本先后覆盖安装测试包 org.auilib.p11mobile，运行只写内存日志的示例，结束时停止应用。构建报告在 link.json，运行报告在 run.json，原始启动、内存、呈现时间和链接映射在 empty 和 form 子目录。

## Android 运行记录

使用 Google APIs 16 KiB 的 Android 15 模拟器，系统构建 AE3A.240806.043/12960925，720×1280、60 Hz。宿主为 x86_64，ARM64 库经过 libndk_translation。先跑空壳再跑表单，每次用 `am start -W -S` 强停并确认 COLD，取 [TotalTime](https://developer.android.com/topic/performance/issues/launch-time)，在首次显示 1.1 秒后采集 [dumpsys meminfo](https://developer.android.com/tools/dumpsys)。未清空系统页缓存，空壳更接近模拟器刚开机时段。样本只描述这次运行，不能据此判定哪一个启动更快。

| 指标 | 空壳 | 表单 |
|---|---:|---:|
| 五次进程冷启动至首次显示 ms | 947、621、737、637、469 | 412、344、317、284、313 |
| 启动中位数 ms | 637 | 317 |
| 首屏 RSS / PSS 中位数 KiB | 149,916 / 32,514 | 165,820 / 44,857 |
| 首屏 Native / Dalvik Heap Alloc 中位数 KiB | 10,481 / 2,104 | 16,414 / 2,104 |
| Native / Dalvik Heap Alloc 采样最大值 KiB | 10,489 / 2,136 | 16,414 / 2,664 |
| RSS 采样最大值 KiB | 149,992 | 168,248 |
| 最后一个进程 VmHWM KiB | 152,932 | 173,956 |

进程包含 ART、系统框架、图形和翻译开销。空壳只有五次首屏样本。表单另测填满日志后的一个样本、四次额外滑动期间的 15 个样本。两种堆的采样最大值不保证同时发生，也不能替代逐分配的峰值跟踪。SurfaceFlinger 的缓存列表在两个进程下各关联三个同尺寸缓冲区。单幅可见 RGBA 像素占 3,686,400 B，三幅合计 11,059,200 B，未计行填充和驱动开销。画布在 RGBA 窗口缓冲内直接绘制，文字另用局部 Bitmap 和 int 数组。

两次空闲观察分别为 8.01 和 8.02 秒，主线程调度次数、主动及非主动上下文切换、进程 CPU 计时增量和新增呈现帧均为零。计时器分辨率为每秒 100 个进程 CPU tick。这不能证明系统无其他唤醒。

表单选两条中文示例路径，运行八次内存预览，追加 24 行。六次在日志内往返 384 像素，每次 580 ms，前后均确认日志区域像素变化。按 [SurfaceFlinger FrameTracker](https://android.googlesource.com/platform/frameworks/native/+/refs/heads/main/services/surfaceflinger/FrameTracker.cpp) 中的实际呈现时间列计算同一滑动内的相邻间隔，排除手势间停顿。每次分别呈现 19、19、19、20、19、19 帧。109 个间隔的中位数为 33.303 ms，P95 为 50.094 ms，最大为 51.859 ms。这是模拟器合成器的帧间隔，未分离输入合并、绘制耗时和显示等待。

## iOS 链接模型

Linux 上的 Clang 和 ld64.lld 仅用于评估裁剪和 Mach-O 对齐。同一个 Objective-C 测量应用切换空壳、画布触控、画布加 UITextView 三种配置，每个目标的三种配置共用 `ios-ime` 清单生成的静态归档，大小为 22,176 B。没有 SDK 时只声明系统类型和保留未解析导入，故这些文件不能运行。下表包括宿主代码，未计 Apple SDK 真实导入、签名和安装包成本。

| 目标 | 空壳 B | 画布 B | 画布加编辑器 B | 最后者相对空壳 B |
|---|---:|---:|---:|---:|
| arm64-apple-ios15.0 | 68,816 | 72,352 | 72,752 | +3,936 |
| arm64-apple-ios15.0-simulator | 52,480 | 56,088 | 72,856 | +20,376 |

两种目标的 `__text` 分别为 576、4,924、7,760 B，`__cstring` 为 91、782、1,449 B，`__bss` 为 0、16、24 B。模拟器模型到第三档时 `__TEXT` 从 16 KiB 增至 32 KiB。画布额外状态为 176 B，测量应用的触点、位置和句柄共 528 B，另有 UIKit 对象及绘制时的临时位图。未实测 iOS 内存、启动、空闲或滚动。

```sh
python3 tests/release/mobile_ios.py --output build/mobile-ios-model
# 仅在装有 Xcode 的 Mac 上运行下面几行
python3 tests/release/mobile_ios.py --sdk --output build/mobile-ios-sdk
app=build/mobile-ios-sdk/iphonesimulator/ime/AuiProbe.app
codesign --force --sign - "$app"
xcrun simctl install booted "$app"
xcrun simctl launch --console booted org.auilib.p11mobile
```

真实 SDK 复测时按 empty、canvas 和 ime 分别签名、记录大小，查验每份 link.map 和 imports.txt。设备构建还需在 Xcode 配置自己的开发团队、签名和唯一 Bundle ID。使用 Instruments 的 App Launch、Allocations、Time Profiler 和动画轨迹分别记录冷启动、堆、空闲和连续交互，另存设备和系统版本。

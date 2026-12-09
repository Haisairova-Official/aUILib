# P8 原生平台验收

2026-12-09。本地验证和设备验证分开记录。aUILib 的库和平台适配器只编译手写汇编。示例宿主、打包工具、协议对照、JNI 故障注入和 Apple SDK 测试宿主独立于库。

| 目标 | 构建 | 启动与输入 | 设备状态 |
|---|---|---|---|
| Linux x86-64 | ELF 动静态 | 嵌套 niri、KWin，Fcitx5/Rime | x86-64 本机通过 |
| Linux AArch64 / RV64GC | ELF 动静态 | QEMU 用户态客户端连同一宿主合成器，Rime 通过 | 两种设备待验 |
| Android ARM64 | NDK r28c，min 24，target 35 | Waydroid 13 做早期启动与输入试验。正式 Dialog 版用 API 30、35 的 ARM 转译模拟器复测 | ARM64 手机待验 |
| iOS ARM64 / 模拟器 ARM64 | 两套独立 Mach-O 静态库和 XCFramework | 格式、ABI、指令与模拟导入通过 | Apple SDK 链接、模拟器、签名真机和 UIKit 输入均待验 |

## Linux

从仓库根运行下列命令。最小画布含清空按钮和只处理追加、退格的中文输入框，见 tests/input/lab/README.md。多输入框、拖放、剪贴板及重复键用各自场景单独验证。

```sh
python3 tests/arch/sysroots.py build/roots --wayland
python3 tests/input/arch.py --sysroots build/roots --matrix
python3 tests/input/arch.py --sysroots build/roots --combined
python3 tests/input/waitset.py --sysroots build/roots
python3 tests/input/group.py --sysroots build/roots
python3 tests/input/wake.py --sysroots build/roots
python3 tests/decoration/run.py --sysroots build/roots
python3 build.py lib --compact --manifest profiles/wayland-desktop.json --output build/desktop
```

三架构分别检查 16 组构建与 11 项私有协议。隔离桌面在 175% 缩放下验证“你好”只提交一次、第二框取消、双向剪贴板、拖放及重复键。niri 的客户端装饰与 KWin 的服务端装饰分别验证最大化与恢复。显式 handoff 仍把控件完全交给宿主。

- wlwaitset 对最多 16 个来源共同阻塞，返回本轮所有就绪标志。计时器使用绝对单调毫秒，窗口就绪后调用 aui_window_poll(window, &event, 0)。wlwake 提供可合并的 eventfd 通知，销毁前先停止工作线程。
- wlgroup 和 wlpopup 可选。三个独立窗口及共享连接的父子窗和弹窗分别交错关闭 100 轮，FD 回基线。弹窗无输入抓取。每个句柄独立注册监听器，没有协议析构请求的服务端对象要到最后一个同组窗口断开才释放。反复创建此类窗口的长寿命父窗需留意服务端资源。
- 按 x86-64、ARM64、RV64 顺序，wayland-desktop 为 49,520、47,208、43,976 B，每窗固定区 6,088 B。input-full 为 37,648、35,864、33,496 B，每窗 6,024 B。六项冻结配置均增加 0 B。报告不含图像缓冲、字库和第三方库内存。

## Android

```sh
python3 examples/android/package.py --sdk "$ANDROID_SDK_ROOT" --output build/canvas --key build/debug.jks
python3 examples/android/package.py --sdk "$ANDROID_SDK_ROOT" --output build/ime --key build/debug.jks --ime
python3 tests/android/check.py --ndk "$ANDROID_SDK_ROOT/ndk/28.2.13676358" --sysroots build/roots
python3 tests/android/ime.py --ndk "$ANDROID_SDK_ROOT/ndk/28.2.13676358" --sysroots build/roots
```

两个调试 APK 只含 arm64-v8a，均无 DEX。画布库 8,672 B，输入库 14,104 B，APK 含示例、资源、签名和对齐开销。输入模块经 JNI 调用系统 EditText。Android 15 的 16 KiB 页面环境中，Fcitx5 拼音选“你好”一次，长按 Copy，移动到末尾粘贴，系统读取“你好你好”。编辑框位于 y=321..442，键盘从 y=720 开始。收起键盘后画布按钮从 00 增至 01。InputConnection 探针另外验证预编辑、提交、删除、UTF-8、选区、焦点及 50 轮创建销毁。QEMU 注入 204 个 JNI 失败点。见 tests/android/ime.md 和 tests/android/lifecycle.py。

## Apple

```sh
python3 tests/ios/check.py --sysroots build/roots
python3 tools/xcframework.py --output build/aUILib.xcframework
```

设备和模拟器以各自平台标记构建，最低系统版本 15。两个目标的画布归档各 12,744 B，启用 UITextView 后各 22,176 B。Linux 上的模拟导入不执行 UIKit。请在有 Xcode 的 Mac 上按 tests/ios/README.md 验证链接、触控、旋转、中文 marked text、键盘遮挡与无障碍，再保留签名设备报告。

Android 11 模拟器还对两个 APK 分别做了 50 次前后台和表面重建。画布 FD 固定为 73。输入版初始 77，打开软键盘后采样为 82，直到最后一轮保持稳定。每轮在切后台前确认系统编辑器和软键盘可见，旋转和最后一轮恢复后均读回 Aui50。BACK 后窗口、层、ViewRootImpl 和 Activity 计数归零。

在多台模拟器并行运行时，一次 ARM64 私有协议 IME 测试在 F 阶段超时。保留原断言和 1.5 秒超时，随后重跑两个架构的全部 22 个组合场景通过。该次超时原因未确定。

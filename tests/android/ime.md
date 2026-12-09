# Android ARM64 中文编辑器与独立验证

## 系统输入链路

选中 `androidime` 时，库只加入一份手写 AArch64 汇编。接口在 [aui_android_ime.h](../../include/aui_android_ime.h)，实际应用见 [app.S](../../examples/android/app.S)。只选画布的应用不需要编辑器、JNI 方法字符串或输入法测试代码。

[NativeActivity](https://developer.android.com/ndk/reference/struct/a-native-activity) 持有主画布及输入队列。编辑时，汇编通过主线程的 JNI 表把系统 [EditText](https://developer.android.com/reference/android/widget/EditText) 放在无标题 [Dialog](https://developer.android.com/reference/android/app/Dialog) 中。系统负责文本排版、插入点、选区、手柄和 [InputConnection](https://developer.android.com/reference/android/view/inputmethod/InputConnection)。应用不需要自带 JVM 类、DEX 或输入连接代理。

最初用 TYPE_APPLICATION_PANEL 时，长按选字失败。[AOSP Editor.prepareCursorControllers](https://android.googlesource.com/platform/frameworks/base/+/refs/heads/main/core/java/android/widget/Editor.java#995) 会对整个子窗口类型区间禁用选择手柄。现在采用普通应用窗口类型，借助系统 [DecorView](https://android.googlesource.com/platform/frameworks/base/+/refs/heads/main/core/java/com/android/internal/policy/DecorView.java#849) 提供浮动操作栏。取消背景调暗并设置 [FLAG_NOT_TOUCH_MODAL](https://developer.android.com/reference/android/view/WindowManager.LayoutParams#FLAG_NOT_TOUCH_MODAL)，将编辑框外的点按交给画布。

- 主窗口附着后，在主线程调用 `aui_android_ime_open(activity, &bounds, initial_utf8)`。传入 NativeActivity 画布像素坐标。成功返回一个由调用者持有的编辑器句柄。
- 窗口大小或可用区域变化时调用 `aui_android_ime_layout`。后端用主窗口在屏幕上的位置与可见区域换算坐标，避免重复添加状态栏高度。编辑器采用 ADJUST_RESIZE，尺寸由调用者指定，过大的输入框仍须由应用缩小。输入框本身可以获取窗口焦点，主画布短暂失焦时不应立即销毁它。
- 首次显示使用 Dialog 的软键盘策略。后续 `aui_android_ime_focus` 可请求显示或隐藏键盘。窗口附着及获取焦点是异步的，[显示请求需要视图和窗口同时拥有焦点](https://developer.android.com/reference/android/view/inputmethod/InputMethodManager#showSoftInput(android.view.View,int))。返回值表示 JNI 请求是否已发出，不能据此断言屏幕上已经出现键盘。
- `aui_android_ime_read` 读取完整快照，包括当前预编辑。先传 `NULL, 0` 取得字节数，再准备至少多一字节的缓冲。选区起止和[预编辑范围](https://developer.android.com/reference/android/view/inputmethod/BaseInputConnection#getComposingSpanStart(android.text.Spannable))独立返回，缺失时为 -1。重复读取应覆盖旧快照，不可再次追加候选字。跨线程编辑和密码字段不在这份接口的适用范围内。
- 标准 UTF-8 初值通过 Java 的 UTF-8 解码器传入。读取时按 UTF-16 单元转换成标准 UTF-8 字节偏移，避免将带 emoji 的内容传给要求[修改版 UTF-8](https://developer.android.com/ndk/guides/jni-tips#utf-8-and-utf-16-strings) 的接口。落在代理对内部的位置回退到字符起点。孤立代理项及字符串内的零字符用 U+FFFD 表示。
- 在主窗口销毁前先取回内容，再调用一次 `aui_android_ime_close`。该调用尝试关闭 Dialog 并释放 JNI 全局引用。即使返回失败也不能再次使用该句柄。每次调用使用独立的 JNI 局部引用帧。

## 可复现的检查

以下命令在仓库根目录执行。假设已安装 Android SDK 35、build-tools 35.0.0 和 NDK r28c，并设置 `ANDROID_HOME`。Linux 测试还需要 Clang、LLD、QEMU 和 [sysroots.py](../arch/sysroots.py) 准备的 AArch64 glibc sysroot。

```sh
NDK="$ANDROID_HOME/ndk/28.2.13676358"
python3 tests/android/ime.py --ndk "$NDK" --sysroots ../work/sysroots
```

QEMU 测试使用 NDK 的真实 JNI 函数表布局和可控的模拟对象。50 轮打开、调整、焦点、读取和关闭通过。逐次注入 204 个错误，核对异常清除、局部帧、字符串指针和全局引用的释放。额外覆盖可视区域裁剪、容量不足、UTF-16 代理对、非法代理项，以及 JNI 布尔返回值高 24 位非零的调用约定。

以下命令只构建独立探针。C 文件仅用于调用和检验系统 API，正常示例和发布库都不链接它。诊断宏也只供测试使用。

```sh
OUT=../work/ime-probe
mkdir -p "$OUT"
"$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android28-clang" \
  -DAUI_ANDROID_IME_PROBE -Os -Wall -Wextra -Werror -fPIC -shared -fvisibility=hidden \
  -Wl,-z,defs,-z,max-page-size=16384 -Iinclude tests/android/ime_probe.c \
  src/arch/aarch64/platform/androidime.S -landroid -llog -o "$OUT/libimeprobe.so"
python3 examples/android/package.py --sdk "$ANDROID_HOME" --output "$OUT" \
  --key "$OUT/debug.jks" --so "$OUT/libimeprobe.so"
```

打包工具将输入文件写入 `lib/arm64-v8a/libaui.so`，包名固定为 `org.auilib.p8probe`，入口为 `android.app.NativeActivity`。以下步骤使用单独的已授权测试目标。正常运行约需 8 至 20 秒，慢速模拟器还需等待窗口附着。按启动时刻和进程号区分历史日志。

```sh
adb -s "$SERIAL" install -r "$OUT/org.auilib.p8probe.apk"
adb -s "$SERIAL" shell am start -W -n org.auilib.p8probe/android.app.NativeActivity
adb -s "$SERIAL" logcat -s AUI-IME:I
```

## 实测范围

2026-12-09，Waydroid API 33 在 x86-64 上经 libhoudini 执行早期子面板版 ARM64 探针。Android API 35 的 16 KiB 页模拟器也运行了 Dialog 版探针，均得到以下两条通过记录。

```text
InputConnection PASS composition, commit, selection, UTF-8, delete and focus requests
PASS 50 panel open/layout/read/close cycles
```

探针使用系统编辑框实际创建的 InputConnection。先写入“中🙂”，将预编辑从“ni”扩展到“nihao”，提交一次“你好”，选中 emoji 后替换为“国”，随后删除、设置预编辑范围并验证反向选择。它同时检查容量不足和只测长度的读取。50 轮统计的是编辑窗口的创建与关闭。Activity 切后台和主画布重建另由 [lifecycle.py](lifecycle.py) 验证。

探针不访问系统剪贴板。另在 API 35 独立模拟器上用正式示例完成下列操作。

1. 用 Fcitx 拼音输入 `nihao`，选择首个候选。编辑框只出现一次“你好”。
2. 长按后出现系统选择手柄和操作栏。点 Copy，移到末尾并点 Paste。UI Automator 读回“你好你好”。
3. 720 × 1280 竖屏上，编辑框纵坐标为 [321, 442)，键盘从 720 开始，输入光标可见。收起键盘后点框外按钮，计数从 00 变为 01。

API 30 模拟器也能在旋转后读回文本。实体 ARM64 设备仍需单独验收。

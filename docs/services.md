# P10 系统选择器与无障碍

**分发原则**　以最终可执行文件或签名包为单位计量。aUILib 不需要驻留进程、独立运行时或专用安装包。应用选择需要的模块，直接链接 libaui.a，并启用未使用段裁剪。库的汇编和宿主代码分开构建。系统窗口、字体和无障碍服务仍要由目标操作系统提供。

## Linux

```sh
sh examples/form/linux.sh build/form
sh examples/form/linux.sh build/system-form profiles/form-portal.json
readelf -d build/system-form/example
```

分发每个目录里的 example 即可。两者均只把 aUILib 静态链接进去，依赖系统 Wayland、xkbcommon、Pango、Cairo、GObject、GLib、libc。在本机 x86-64 上，基本版 61,008 B，带系统选择器的版本 69,096 B，增量 8,088 B。后者加入了异步等待、父窗口导出和应用的结果处理。没有链接 GTK、Qt、SDL、libaui.so 或 libsystemd。两者都经过隔离 niri 的双框 Rime 测试。

| 配置项 | 使用方式 |
|---|---|
| portalfile | aui_portal_choose 接受标题、文件或目录选项。成功时 aui_portal_uri 借出第一条 URI，到 free 为止 |
| portaluri | aui_portal_open_uri 请求外部打开 URI。应用负责协议白名单及授权，库不自动打开拖放数据 |
| wlparent | 映射顶层窗口后调用 aui_window_export。返回 wayland: 标识，直到 unexport 或销毁窗口。缺少 xdg-foreign-v2 时返回 NULL，应用可改用空父窗口 |
| atspi | v2 配置自动选 semantics。以固定节点树导出 Accessible、Component、Action、Text、EditableText、Value 等接口，使用系统 GIO。只引入 semantics 不链接 GIO |

Portal 调用使用独立的会话总线连接，首次握手和订阅可能短暂阻塞。用户响应异步到达。先调用 aui_portal_poll，返回 WAIT 时把 fd、events 与微秒绝对期限交给宿主等待，超时后再次调用。UINT64_MAX 表示无期限。窗口关闭、取消或正常完成都调用 aui_portal_free。未完成时发出 Request.Close 并释放私有连接。未选择 Portal 时不编入其符号。缺少 libsystemd.so.0 时构造函数返回 NULL，缺少 Portal 服务时请求返回错误，示例保留手动填写路径。应用若需要语音辅助，可选 AT-SPI 并在所属线程驱动其独立 GMainContext。

AT-SPI 节点支持单焦点、单选区、编辑和按钮激活，level 的范围是 0..1000。树结构、角色和保护属性变化时需要重新打开。密码字段不导出 Text 和 EditableText。完整的复杂文字分段、逐字符坐标、表格、剪贴板和动态树仍待实现。

## Android

四种构建使用同一个空 NativeActivity 外壳、NDK r28c、API 24、同一包名和调试签名，对齐 16 KiB。下表含签名和对齐，未包含表单业务。原生库和 DEX 的大小分别列出，APK 差值无法从两者直接相加得出。

| 选择项 | ARM64 库 B | DEX B | APK B | 相对空壳增量 B |
|---|---:|---:|---:|---:|
| android | 7,744 | 0 | 33,183 | 0 |
| androidpicker | 10,616 | 1,848 | 37,336 | 4,153 |
| androidaccess | 9,840 | 6,516 | 41,432 | 8,249 |
| 两者 | 12,592 | 7,864 | 45,528 | 12,345 |

JNI 接口使用手写 AArch64 汇编。需要 Java 虚方法回调的 TreeActivity 与 AccessibilityNodeProvider 使用手写 Dalvik 汇编，按各自开关组装进应用。smali 组装器只在构建机运行。仅画布和系统 EditText 的 P8 示例没有 DEX。

```sh
python3 build.py lib --compact --manifest profiles/android-services.json \
  --target-triple aarch64-linux-android24 --sysroot "$NDK/toolchains/llvm/prebuilt/linux-x86_64/sysroot" --output build/android
python3 tools/android_dex.py --sdk "$ANDROID_SDK_ROOT" --so build/android/libaui.so \
  --report build/android/libaui.so.json --output build/apk --key build/debug.jks \
  --smali-dir build/smali --fetch
```

按 Android 返回的权限标志使用 content URI。需要长期访问时用 aui_android_tree_grant 显式申请，结束后释放。文件系统路径不能代表文档授权。选择器支持主动取消与系统取消。无障碍模块先过滤密码，再发布节点。回调传回虚拟节点 ID、动作和操作，具体业务由宿主处理。

## iOS 与 iPadOS

iospicker 接 UIDocumentPickerViewController，在授权期内借用 security-scoped NSURL。应用完成文档访问后调用 aui_ios_picker_close。iosaccess 将脱敏快照转换为 UIAccessibilityElement，支持用真实 UITextView 保留编辑能力。设备和模拟器归档分别验证。两个目标的选择器各为 5,552 B，无障碍各为 8,136 B，合并各为 13,600 B。均为静态归档，尚未计入完整 Apple 应用，不可作为安装增量。Apple SDK 链接、签名设备和 VoiceOver 保留待验。

## 复测

```sh
python3 tests/arch/sysroots.py build/roots10 --wayland --portal
python3 tests/portal/check.py --sysroots build/roots10 --xvfb /path/to/Xvfb
python3 tests/atspi/check.py --sysroots build/roots10
python3 tests/ios/services.py --sysroots build/roots10
sh tests/input/lab/start --build-dir "$PWD/build" --form --second --portal
```

最后一项先用 profiles/form-portal.json 构建到 build/form。隔离总线使用无服务激活目录的配置，测试文件服务不会访问文件。实际的 xdg-foreign-v2 父标识在 niri 和 KWin 上测试。x86-64 原生通过，ARM64 和 RV64 通过 QEMU。两种 QEMU 的 Portal 测试加 --qemu-peer-fallback 处理可选 SO_PEERGROUPS 查询的模拟器错误，详见 tests/arch/README.md。此测试桩没有进入库。验证覆盖缺少动态库、缺少服务、改变请求路径、提前和迟到响应、取消、畸形结果和连接退出。初次调试使用普通 dbus-run-session 时，私有总线自动启动了系统 Portal 后端。测试改为禁止服务激活并重新通过。

## 读屏结果

- Linux x86-64 的隔离测试连续三次启动 Orca 51.2。每轮收到 208 个对象查询，实际生成两次中文输入框、开始按钮及 77% 的播报文本。无顶层窗口的测试夹具将进度范围设为 all，默认 application 范围只读取数值。编辑、聚焦和激活由 gdbus 驱动，未测试扬声器、点显器与人工键盘操作。Orca 在 Cache.GetItems 不可用时直接查询节点。复测可运行 `python3 tests/atspi/orca_reader.py`。
- Android 15 模拟器的 TalkBack 15 通过触屏手势遍历六个节点，双击开始编辑后文本由 10 增至 14 字节，按钮回调一次。屏幕播报字幕显示中文名称及 63.0 percent。重复快照与焦点请求各产生一次焦点进入、无障碍焦点进入、退出和点击事件。DocumentsUI 打开期间终止调用进程，系统重建后仍能取回 111 字节的中文目录 URI。授权数由 0 到 1 再回到 0。未测实体手机和音频输出。
- iOS 两个切片仅核对接口和模拟导入行为。VoiceOver 仍待 Apple 环境验证。

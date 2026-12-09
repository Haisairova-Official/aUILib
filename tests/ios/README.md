# iOS / iPadOS ARM64

当前可在 Linux 构建设备和模拟器的 Mach-O 静态库，检查导出与 ABI，并在 QEMU 中用模拟系统接口运行库里的 ARM64 指令。**真实 UIKit、Xcode 链接、模拟器和签名真机仍待验收。** 本目录中的 Objective-C 代码只用于示例应用，C 和汇编测试工具只用于验证，均不会进入 `libaui.a`。

## 选择模块

```sh
python3 build.py static --target-triple arm64-apple-ios15.0 \
  --manifest profiles/ios.json --output build/ios-device
python3 build.py static --target-triple arm64-apple-ios15.0-simulator \
  --manifest profiles/ios-ime.json --output build/ios-simulator
```

两个目标都支持这两份清单。每个目标和配置使用单独的输出目录。两种归档都标为 arm64，设备的 `LC_BUILD_VERSION.platform` 必须是 2，模拟器必须是 7。普通 CPU 检查不能区分它们。链接时加入 UIKit、Foundation、CoreGraphics、libobjc 和 libSystem，使用 `-Wl,-dead_strip`。最低系统版本为 15.0。

- `ios` 用 Objective-C Runtime 注册 UIView 子类。应用在主线程调用 `aui_ios_create(parent, context)`，持有句柄，退出时调用 `aui_ios_destroy`。宿主可以提供 [aui_ios_event](../../include/aui_ios_host.h) 回调。绘制时写满临时的 0xFFRRGGBB 缓冲区，行跨度以像素计。库把图像交给当前 UIKit 上下文。每次绘制单独创建并释放位图。
- 布局和触控使用画布像素。布局回调提供千分比缩放和安全区。最多同时追踪 16 个触点。尺寸、缩放变化或应用失活会取消尚未结束的手势。生命周期来自 [UIApplication 通知](https://developer.apple.com/documentation/uikit/uiapplicationdelegate/applicationdidbecomeactive(_:))，覆盖整个应用。iPad 多场景若要逐窗口暂停，还需在自己的 UISceneDelegate 处理。
- `iosime` 另外注册 [UITextView](https://developer.apple.com/documentation/uikit/uitextview) 子类作为可见的系统编辑器。由 UIKit 处理 [UITextInput](https://developer.apple.com/documentation/uikit/uitextinput)、候选定位、选择菜单和编辑操作。宿主通过 [aui_ios_text_read](../../include/aui_ios.h) 读取完整 UTF-8 快照、UTF-16 选区、标记范围和画布像素光标。先用空缓冲区查询字节数，再提供至少多一字节的空间。选区和文本通知会合并，宿主按快照替换显示内容，避免重复追加候选文字。存在预编辑时 `aui_ios_text_set` 拒绝覆盖文档。需要字节偏移时可按示例另选 `textIndex`。
- 示例清单都显式选择了 `raster` 和 `touch`。`ios-ime.json` 另选 `textIndex`。纯画布没有 UITextView、预编辑桥接或 UTF-16 转换。示例通过键盘布局指南调整画布，输入框是原生子视图，未提供全自绘文本编辑器的自定义 UITextInput 实现。

## Linux 验证

```sh
python3 tests/ios/check.py
python3 tests/ios/check.py --sysroots /path/to/sysroots
```

第一条命令使用 Clang、llvm-ar、llvm-nm、llvm-otool、llvm-objdump 和 ld64.lld。它分别检查两种目标、两种清单的归档成员、头文件布局、[Apple ARM64 保留寄存器](https://developer.apple.com/documentation/xcode/writing-arm64-code-for-apple-platforms)、平台标识、导出和裁剪。检查错误平台时直接调用构建器的对象检查，部分 ld64.lld 版本会默许混用。

第二条命令使用 `tests/arch/sysroots.py` 准备的 `aarch64-linux-gnu` sysroot 和 qemu-aarch64。脚本只在临时目录为本次构建的归档生成测试镜像。测试程序映射原始指令，把导入表指向测试替身，验证主线程拒绝路径、布局、绘制、两指输入、取消、焦点、UTF-16 代理对边界、预编辑、合并回调和光标坐标。测试替身没有操作系统输入法，也不能核实真实框架的选择器和运行时行为。

## 在装有 Xcode 的 Mac 上复测

```sh
sh tests/ios/sdk.sh iphonesimulator
xcrun simctl install booted build/ios-probe/iphonesimulator/AuiProbe.app
xcrun simctl launch --console booted org.auilib.probe
sh tests/ios/sdk.sh iphoneos
```

使用已启动的 ARM64 模拟器。脚本在各自的构建目录写出 `link.map`，只为模拟器做临时签名。设备应用需要在 Xcode 中配置开发团队、唯一的 Bundle ID 和签名。可把 `main.m`、`Info.plist`、`include/` 头文件路径及设备版 `libaui.a` 接到一个 iOS 应用目标，按上述框架列表链接。

每轮保存系统版本、设备型号、链接映射、控制台轨迹及崩溃记录检查结果。分别在模拟器和签名设备检查以下行为。

1. 点击画布后圆点跟随触点，双指移动时 ID 各自稳定。旋转、返回手势抢占和切后台后不出现残留触点，安全区正确更新。
2. 用中文输入法输入拼音并选词。预编辑期间存在标记区域，确认后区域消失，候选只插入一次。测试长按选区、复制粘贴、删除、撤销和外接键盘。
3. 键盘出现和隐藏时确认输入框与光标可见，候选框跟随选区。另测 iPad 浮动键盘和分屏。
4. 反复进入前后台并销毁编辑器和画布，检查延迟回调、内存增长与崩溃。确认精简清单的链接映射不含 iosime。

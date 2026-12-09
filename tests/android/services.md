# Android 系统目录与无障碍复测

只用隔离的测试设备和空目录。下列构建脚本不安装应用，不与设备通信。测试宿主使用 C 以检查实际系统对象，库、JNI 适配器和 Dalvik 回调均为手写汇编。测试宿主的定时采样、日志和断言不进入库。

## 四种选择与探针

从仓库根目录运行。首次使用 `--fetch` 会从 Maven Central 下载六个固定版本且校验过 SHA-256 的组装器依赖。若已有 `smali` 命令，可省略 `--smali-dir` 和 `--fetch`。测试环境安装了 Android SDK 35、Build Tools 35.0.0、NDK 28.2.13676358 及 JDK。

```sh
python3 tests/android/services.py --sdk "$ANDROID_SDK_ROOT" \
    --output build/android-services --smali-dir build/smali --fetch
```

脚本生成 `services.json`。使用相同包名、签名密钥、16 KiB 对齐及同一个空 NativeActivity 的实测结果如下。另行链接的静态库探针不参与体积比较。

| 选择 | ARM64 ELF 字节 | DEX 字节 | 已签名 APK 字节 |
|---|---:|---:|---:|
| android | 7,744 | 0 | 33,183 |
| androidpicker | 10,616 | 1,848 | 37,336 |
| androidaccess | 9,840 | 6,516 | 41,432 |
| 两者 | 12,592 | 7,864 | 45,528 |

`tools/android_dex.py --report` 支持共享库和静态库的构建报告。它按报告选择 Dalvik 源文件。仅选择无障碍时保留平台 NativeActivity，选择目录功能时使用继承它的 TreeActivity。未选两者时没有 classes.dex，且不运行 Dalvik 组装器。脚本检查入口、权限、原生模块标记、DEX 类名、签名和对齐。组装器 JAR 不随 APK 发布。

## 独立探针与事件计数

在一次性测试 AVD 上设置 `ANDROID_SERIAL`。以下记录来自 API 35、Google APIs 16 KiB、720×1280 的 x86_64 AVD，ARM64 库通过系统翻译运行。测试应用标识符专用，不应在包含既有授权或私人文件的设备上运行。

```sh
adb -s "$ANDROID_SERIAL" install -r build/android-services/probe/org.auilib.p10probe.apk
adb -s "$ANDROID_SERIAL" shell am start -W -n org.auilib.p10probe/org.auilib.TreeActivity
adb -s "$ANDROID_SERIAL" logcat -d -s aui-p10
```

探针先循环建立并回收十次提供程序，验证 128 个节点、清空、拒绝重复 ID 和缺失父节点、错误时保留旧快照、密码保护、隐藏父节点、禁用开关、选区、进度和动作路由。受保护字段的 value 刻意设成无效指针 1。编辑值“中文🌷”的 UTF-8 字节选区 3–10 对应 UTF-16 位置 1–4。

停用 TalkBack 后用 `uiautomator dump` 检查外部服务能看到六个节点。晚于快照启用服务也应能读取子节点。另一次冷启动在启动前先执行 `adb -s "$ANDROID_SERIAL" shell 'timeout 6 uiautomator events'`，并在第二个终端启动探针。对照包名和相同焦点的两次快照，以及重复请求和清除同一无障碍焦点，实测下表。

| 事件 | 次数 |
|---|---:|
| TYPE_VIEW_FOCUSED | 1 |
| TYPE_VIEW_ACCESSIBILITY_FOCUSED | 1 |
| TYPE_VIEW_ACCESSIBILITY_FOCUS_CLEARED | 1 |
| TYPE_VIEW_CLICKED | 1 |

## DocumentsUI

1. 在测试用 Documents 下新建空目录“测试目录”。点击画布最上方蓝色区域，选择该目录，确认系统授权。探针检查测长、短缓冲不截断、完整 URI、持久授权列表 0→1→0。实测状态 2，flags 67，URI 长度 111 字节，路径部分为 `primary%3ADocuments%2F%E6%B5%8B%E8%AF%95%E7%9B%AE%E5%BD%95`。
2. 重启应用，选择器处于前台、测试进程退到后台并保存状态时，执行 `adb -s "$ANDROID_SERIAL" shell am kill --user 0 org.auilib.p10probe`。确认旧 PID 消失后再选择目录。实测新 PID 恢复请求编号，收到同一个 URI，并完成授权登记和释放。
3. 点击 y 大于 950 的区域，触发立即撤销，再从顶部打开选择器并用系统返回键取消。两次均为状态 3，flags 和 URI 长度均为零。返回退出应记录 `PASS destroy`。

应用需按返回的读写位及可持久化位决定是否保留授权。操作对象为系统 content URI，不能当作普通路径。测试不覆盖第三方云文档提供方或跨重启重新打开。

## TalkBack

独立于上面的自动化事件采集，使用 AVD 预装 TalkBack 15.0.0.639625893。在 TalkBack 高级设置的开发者设置中临时打开 Display speech output。通过虚拟触摸屏右扫并双击，使用模拟器控制台的 `emu event mouse` 可注入同样的手势。本机的 `adb shell input swipe` 会跳过 TalkBack 的手势处理。

```sh
swipe_next() {
    for x in 140 200 260 320 380 440 500 560; do
        adb -s "$ANDROID_SERIAL" emu event mouse "$x" 650 0 1
    done
    adb -s "$ANDROID_SERIAL" emu event mouse 560 650 0 0
    sleep 0.7
}
double_tap() {
    for i in 1 2; do
        adb -s "$ANDROID_SERIAL" emu event mouse 340 610 0 1
        sleep 0.04
        adb -s "$ANDROID_SERIAL" emu event mouse 340 610 0 0
        sleep 0.06
    done
    sleep 0.8
}
```

冷启动后初始焦点为 1。右扫至 2 并双击，系统 EditText 获取输入焦点，用测试键盘输入 test 并回车。探针确认文本由 10 字节变成 14 字节后关闭编辑器。连续右扫至 3、4、5、8，隐藏分支 6、7 不参与遍历。双击 8，探针收到一次动作 108，画布由蓝变绿。内建语音字幕显示“中文🌷, Edit box, 名称”“密码, Edit box”“63.0 percent, 进度, Progress bar”和“启动, Button”。进度输入为 630/1000，桥接时换算为百分数。结束后恢复原来的 TalkBack 和字幕设置，删除测试用空目录。

这些结果覆盖模拟器中的 TalkBack 遍历和激活、真实系统 EditText 与语音字幕。模拟器禁用了音频输出。没有对物理设备、中文语音效果、手指悬停探索或第三方读屏器作出验证。自绘字段的 CLICK 由应用转入原生编辑器，虚拟节点本身不提供 ACTION_SET_TEXT。

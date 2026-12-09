# Aulc · 48.4 KiB 的桌面计算器

同一个 Linux x86-64 可执行文件包含普通计算、20 项科学运算和无符号整数计算。把窗口拉宽到 640 个逻辑像素即可展开左侧面板。标题旁边的数字来自运行中程序的实际文件大小，读取不到 /proc/self/exe 时隐藏。

<img src="programmer.png" alt="Aulc 的程序员模式，32 位十六进制 DEADBEEF 转换为十进制 3,735,928,559" width="760">

## 编译与体积

在仓库根目录执行。需要 C11 编译器、Python 3、LLD、pkg-config 和 Wayland、xkbcommon、PangoCairo 的开发文件。

```sh
sh samples/Aulc/build.sh
./build/Aulc/Aulc --wide
./build/Aulc/Aulc --programmer --dark
```

省略启动参数时请求 388 × 580 的窄窗。合成器可以另行分配大小。用 `sh samples/Aulc/build.sh build/small basic` 单独构建普通版。第二个参数可选下列任一配置。

| 配置 | 计算功能 | 最终单文件 | 比普通版增加 |
|---|---|---:|---:|
| basic | 普通 | 38,864 B | 0 B |
| science | 普通、科学 | 44,360 B | 5,496 B |
| programmer | 普通、程序员 | 44,984 B | 6,120 B |
| full，默认 | 全部 | **49,512 B** | **10,648 B** |

以上为同一台 Linux x86-64 主机上使用 -Os、LLD、链接节回收和符号剥离得到的磁盘字节数，未用可执行压缩器。四份构建链接同一份按清单裁剪的汇编归档。科学函数与整数计算是 C 应用代码，可在编译时分别关闭。程序使用系统 Wayland、xkbcommon、Pango、Cairo、GObject、libm、libc 和字体，无需安装 aUILib 或随附资源包。文件大小不含系统库或运行时像素缓冲。

## 科学计算

<img src="science.png" alt="角度模式下 sin(30°) 为 0.5" width="760">

展开后按 F2 或点击「科学计算」，在 DEG 和 RAD 之间切换。支持正反三角、常用和自然对数、指数、平方与立方、开方、自定义幂、绝对值、倒数、阶乘、取余、π 和 e。先输入 30 再点 sin 得 0.5。用 xʸ 输入幂指数，也可以按 ^。

## 程序员

按 F3 或点击「程序员」。点 HEX、DEC、OCT 或 BIN 选择输入进制，F6 循环切换。四行同步显示同一整数。高于当前进制的数字键禁用，十六进制可直接键入 A 到 F。支持 AND、OR、XOR、NOT、左右移一位、取余和整数四则运算。选择 8、16、32 或 64 位决定计算范围，输入和运算只保留低位，加宽时补零，± 在当前位宽取补码负值。全部使用整数运算，可精确输入 18446744073709551615。

窄窗会收起扩展面板，继续普通计算。程序员模式的值、进制和位宽独立保存，再次展开会恢复。

## 普通计算与窗口

<img src="light.png" alt="浅色计算器" width="310"> <img src="dark.png" alt="深色计算器" width="310">

按运算符即结算上一步，因此 2 + 3 × 4 = 20。200 + 10% = 220。支持 15 位十进制数字输入与重复等号，内部使用 long double，显示最多 15 位有效数字。Esc 清空，Backspace 退格，F9 切换正负。Tab 移动焦点，空格激活。除零和溢出后可以直接输入新数字。

按 T 或点击半圆切换明暗主题。[320 毫秒圆形过渡](transition.png)用汇编 aui_animate 驱动。临时像素缓冲在动画结束时释放，随后恢复阻塞等待。niri 开启 prefer-no-csd 时仍请求显示应用窗口控件，窗口操作由合成器执行。如需交给桌面，在 [auimanifest.json](auimanifest.json) 中将 handoffWindowControls 设为 true 后重建。

## 复测

```sh
python3 -B tests/aulc_size.py --out build/aulc-sizes
python3 -B tests/aulc.py --program build/Aulc/Aulc --out build/Aulc/compact --prefer-no-csd
python3 -B tests/aulc_wide.py --program build/Aulc/Aulc --out build/Aulc/wide
```

第一条命令运行模型测试、重建四种 ELF，核对可选代码、动态依赖和汇编归档，保存 sizes.json。后两条需要 niri、Xvfb、xauth、X11 和 XTest 开发文件以及 Pillow。它们在私有显示器里验证输入、窗口控件、过渡、进制、截断和缩放状态。截图是 200% 缩放下的真实窗口。

## Android 触屏版

Android 7.0 及以上，ARM64。用系统 NativeActivity 启动，应用用 C 编写，清单仅选择汇编 grid、hit、raster、android 和 androidlabel。APK 不含 DEX，不需要网络权限。1.1 版调试签名包 29,403 B，含[单字母图标](art/Aulc.svg)和 Android 自适应图标资源，安装时系统另解压原生库。桌面版仍保留上文的逐键结算逻辑。

触屏版会预览完整算式，点等号确认，用「步骤」查看求值顺序。支持嵌套括号、幂、阶乘、隐式乘法、角度与弧度。百分号表示除以 100。INV 展开反三角等函数，Ans 引用上次结果，↑ 调回最近算式。点「程序员」切换到独立整数页，按位宽切换 8、16、32、64 位。算式最多 512 字节，嵌套上限 64 层。求值步骤是数值运算过程，不做符号推导。

Android 15 模拟器通过 ARM64 转译和 16 KiB 页实测，2+3×4 得到 14，sin(30°)+√81 得到 9.5，HEX FF 对应 DEC 255。ARM64 真机待验。

安装 Android SDK 35、Build Tools 35.0.0、NDK 28.2.13676358 和 JDK 后，设置 ANDROID_HOME，在仓库根目录运行。下列测试密钥只供本地使用。

```sh
mkdir -p build/aulc-android
keytool -genkeypair -keystore build/aulc-android/debug.jks -alias auidebug -storepass android -keypass android -keyalg RSA -keysize 2048 -validity 365 -dname "CN=Aulc test"
sh samples/Aulc/android/build.sh build/aulc-android build/aulc-android/debug.jks
adb install -r build/aulc-android/Aulc.apk
```

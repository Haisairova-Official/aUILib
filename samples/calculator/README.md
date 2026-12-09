# 计算器 · C / aUILib

一款按键即算的桌面计算器，支持小数、四则运算、百分比、正负号、退格和重复等号。点击右上角的半圆或太阳，明暗主题会从该按钮沿圆形边缘切换，约 320 ms。下面是 niri 200% 缩放下的窗口实拍。

<img src="light.png" alt="浅色计算器，128 乘 32 等于 4096" width="310"> <img src="dark.png" alt="深色计算器" width="310">

## 编译运行

在仓库根目录运行。需要 Linux Wayland 会话、C11 编译器、Python 3、LLD、pkg-config 及 Wayland、xkbcommon 和 PangoCairo 的开发文件。

```sh
sh samples/calculator/build.sh
./build/calculator/calculator
./build/calculator/calculator --dark
```

应用代码在 [main.c](main.c) 和 [calc.c](calc.c)。[auimanifest.json](auimanifest.json) 只选用清单、动画、网格、窗口控件、键盘重复、窗口装饰协商和系统文字。构建器补齐命中测试、绘制和原生窗口等依赖。库代码仍是汇编。实测 Linux x86-64 可执行文件为 39,536 B，运行时使用系统 Wayland、xkbcommon、Pango、Cairo、GObject、libm、libc 和系统字体。无需另装 aUILib。截图和构建目录中的其他文件都无需随程序分发。

在 niri 开启 `prefer-no-csd` 时，应用仍会请求客户端装饰，显示最小化、最大化和关闭。具体的窗口操作由合成器执行。如需将控件交给桌面，可在清单中把 `handoffWindowControls` 设为 true 再构建。

[切换中的窗口实拍](transition.png)。过渡使用按需选择的汇编 `aui_animate`，每次根据单调时钟推进，反向切换时从当前位置继续。应用只在过渡期间额外申请一块像素缓冲，完成后释放并恢复阻塞等待。

## 操作

| 按键 | 功能 |
|---|---|
| 数字、点、加减乘除、Enter 或等号 | 输入和运算。乘号也可以用 X |
| Esc 或 C、Backspace、F9、% | 清空、退格、切换正负、百分比 |
| Tab、Shift+Tab、方向键、空格 | 聚焦按键并操作 |
| T | 切换明暗主题 |

按下一个运算符即计算前一步，因而 2 + 3 × 4 = 20。加减百分数按左值计算，例如 200 + 10% = 220。输入最多 15 位十进制数字，内部使用 long double，显示最多保留 15 位有效数字。除零和溢出有中文提示，可以直接输入新数字。

## 测试

```sh
cc -std=c11 -Wall -Wextra -Werror samples/calculator/calc.c samples/calculator/test_calc.c -lm -o build/calculator/test
./build/calculator/test
python3 -B tests/calculator.py --program build/calculator/calculator --out build/calculator/captures
```

第二项测试另需 niri、Xvfb、xauth、X11 和 XTest 开发文件、Pillow。它在私有显示器内分别验证键盘和鼠标输入，切换主题并截图，最后关闭窗口。Xvfb 不在 PATH 时可用 --xvfb 指定。追加 --prefer-no-csd 可验证 niri 的服务端装饰偏好，脚本会检查三枚控件、主题中间帧、空闲停止重绘，并点击窗口内关闭按钮。

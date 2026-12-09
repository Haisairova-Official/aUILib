# P14 多行编辑和撤销

在 v2 清单中启用 `multiEdit`。汇编入口为 [aui_multi_edit](../include/aui_multiedit.h)。除编辑、事务、历史、软换行和文字几何外，核心路径不需要窗口、字体或剪贴板模块。

```json
{"version":2,"modules":{},"extensions":{"multiEdit":true}}
```

## 从输入到撤销

1. 初始化一个 `AuiEdit`、一个带唯一正数 ID 的 `AuiComposition` 和一个 `AuiHistory`。给历史准备容量加一份独立缓冲区，每份与编辑区等长。模块没有全局编辑状态，也不分配内存。历史会保留原文，请勿用于密码。
2. 将三者绑定到 `AuiMultiEdit`。用 `AUI_MULTI_CHANGE` 传入 `AuiChange`，其中 id 和 revision 来自发起请求时的输入框。回车和多行粘贴使用 `AUI_TX_PASTE`，接受 LF 和制表符。先在应用侧将 CRLF 正规化，传入与编辑区不重叠的字符串。等待候选期间的粘贴和迟到的异步结果返回 `AUI_TX_STALE`。
3. 每次修改已提交的文本、撤销或重做后，都要重新排版。自行提供字素单元时，用 `AUI_MULTI_WRAP` 计算换行。LF 使用零宽单元并标记 `AUI_WRAP_FORCE`。末尾是 LF 时，补一个空行单元。若排版引擎已经换行，直接传入定位好的单元，跳过 WRAP。双向重排、字素切分和断行机会由宿主提供。
4. 单击发送 HIT，拖动时把 extend 设为 1。UP 和 DOWN 使用当前光标的横坐标，在上一视觉行的末像素或下一行的首像素命中。相邻行的纵向区间应连续。CARET 和 SELECTION 输出相对排版原点的矩形。在双向或换行边界，affinity 取 0 选首个位置，取 1 选最后一个位置。选区反向也可以，容量不足时只写前几个矩形，返回完整数量。
5. 输入法预编辑用 PREEDIT 更新独立缓冲，候选期由输入法处理导航。几何查询对应已提交的文档。把同一批次的周边删除字节数 before、after 和候选文本一起放进一次 COMMIT。模块用一次历史 BEGIN 和 END 包围该事务，选区替换和周边删除一起撤销。分两次 COMMIT 会产生两次独立编辑。预编辑、无变化和失败的事务都不增加撤销条目。UNDO 恢复文本、光标、选区方向和滚动位置，并使旧版本的粘贴失效。

## 复测

[独立客户端](../tests/multiedit/form.c)在 100%、125%、150%、175% 和 200% 五档布局中测试中英混排、组合重音、ZWJ emoji、希伯来文、空行和视觉行导航。它把跨行反向选区及左右相邻文字替换为“双语”两个字，再用一次撤销恢复原文与反向选区。另有误删半个 UTF-8 字符、容量不足、失效粘贴及重做分支检查。

[可选 Pango 客户端](../tests/multiedit/shaped.c)通过 `pangogeometry` 适配器读取真实 PangoLayout 的换行、字素和 RTL 边界，在五档字号下实际执行跨行拖选、候选提交和撤销。它不向基础配置引入 Pango。两个程序都是测试宿主，分发库由汇编生成。

```sh
python3 tests/multiedit/check.py
python3 tests/multiedit/check.py --sysroots build/sysroots --pango
```

第一条命令只测本机。第二条要求[交叉测试环境](../tests/arch/README.md)和本机 pangocairo 开发文件。2026-12-09 的 Linux 结果如下。测试比较功能开启与已经选择全部依赖的基线，均使用紧凑共享库。两组均没有额外的动态库依赖。关闭功能后归档中没有 multiedit.o，动态符号表中没有 aui_multi_edit。

| 目标 | 依赖基线 B | 启用后 B | 增量 B | 客户端 |
|---|---:|---:|---:|---|
| x86-64 | 6,360 | 7,128 | 768 | 本机静态、动态和可选 Pango |
| ARM64 | 5,712 | 6,456 | 744 | QEMU 静态、动态 |
| RV64 | 5,328 | 5,904 | 576 | QEMU 静态、动态 |

ARM64 和 RV64 真机仍待验证。表中没有计入应用的文本缓冲、历史槽、排版单元及外部语言运行时。

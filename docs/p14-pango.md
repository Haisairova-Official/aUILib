# P14 从 Pango 布局取得字素边界

Linux 应用可以像 [tea-shaped.json](../profiles/tea-shaped.json) 一样在 `platforms` 中选择 `pangogeometry`。它只读取调用方已经用于绘制的 `PangoLayout`。已有排版引擎的应用仍可自行填充 `AuiTextCell`，单独启用 `field` 或 `textGeometry` 不会引入 Pango。

## 接入

[接口](../include/aui_pango_geometry.h)接收布局、调用方数组、数组容量和行高。先用 `AUI_FIELD_DISPLAY` 取得含预编辑的文本，设置布局的字体、缩放和文本，再取字素边界。示意代码中的 `view` 已关联绘制文本与选区缓冲。

```c
pango_layout_set_single_paragraph_mode(layout, TRUE);
pango_layout_set_text(layout, view.text, view.bytes);
int n = aui_pango_geometry(layout, cells, capacity, field.inner.h);
if (n > 0 && n <= capacity) {
    view.cells = cells;
    view.count = n;
    AuiFieldEvent event = {.kind = AUI_FIELD_LAYOUT};
    if (aui_field(&field, &event, &view) == AUI_FIELD_OK) {
        /* view.caret is the IME anchor in surface pixels.
           view.rects holds up to view.capacity clipped selection rectangles. */
    }
}
```

- 单行输入传入 1 至 16,384 像素的固定行高。若布局实际跨行，调用返回 `-1`。多行传入 0，沿用 Pango 的整行纵向范围，避免混用字体时同一行的字素被排到不同高度。
- `cells=NULL, capacity=0` 可先查询需要多少格。容量不足时返回所需格数，缓冲可能已部分写入，扩容后应重试。空行保留一格零宽光标位置。段落间的 CR、LF 和 CRLF 不占绘制格。
- 每格记录两个 UTF-8 字节偏移，RTL 字素的左右边界可倒序。输出先按行再按横坐标排列。遇到软换行或双向交界，`AUI_GEOM_CARET` 的第二个参数选择同一偏移的首次或末次视觉位置。
- 多行可直接用 `aui_text_geometry` 查询点击位置、选区和光标。用已经换好行的布局时跳过二次软换行。文本或排版参数改变后要重新取格。请传入完整布局，省略号和裁掉尾段的布局不在本接口范围内。

[适配器](../src/platform/pangogeometry.S)复用三架构的汇编调用约定。它通过 Pango 公开的光标停靠标记划分字素，用行迭代器处理换行和空行，独立舍入左右边界。排序调用 libc 的 `qsort`，比较函数也由汇编实现。返回前释放迭代器，不保存字体、布局、文本或全局状态。静态链接时在归档后加 `-lpango-1.0 -lc`，宿主创建或绘制布局所需的 PangoCairo 等库另计。

## 验收

```sh
python3 tests/pango/check.py
python3 tests/pango/check.py --sysroots /path/to/linux-sysroots
```

第一条测本机，第二条在 x86-64 主机增加 ARM64 和 RV64 的 Linux 交叉构建与 QEMU 用户态执行。需要 Clang、LLD、LLVM 工具、PangoCairo 开发文件和目标 sysroot。测试用 `fc-match` 选取 Noto Sans、Noto Sans Hebrew、Noto Sans CJK SC 和 Noto Color Emoji，建立临时 Fontconfig 根并检查混排样本无缺字。字体由测试机提供，不打入库。

| Linux 架构 | Pango | 已有 field 和 pangotext 时新增 | 仅有 field 时新增 |
| --- | --- | ---: | ---: |
| x86-64 本机 | 1.59.0 | 1,880 B | 2,216 B |
| ARM64 QEMU | 1.56.3 | 1,856 B | 2,256 B |
| RV64 QEMU | 1.56.3 | 1,736 B | 2,120 B |

数字来自相同工具链下两次 `lib --compact` 生成的完整 ELF 字节差。已有 Pango 绘制支持时，三种架构的增量都低于 2 KiB。从独立输入框首次引入 Pango 和 libc 时，新增 ELF 动态依赖与符号信息，三种架构均超过 2 KiB。适配器自身的固定数据、BSS 和窗口状态增量都为零。关闭后，独立输入框没有 Pango 符号或动态依赖。

静态库与共享库共六组执行均通过。每组覆盖 100%、125%、150%、175%、200% 五档字体缩放，中英与希伯来文混排、组合重音、ZWJ emoji、空行、CRLF、软换行、点击命中和双向光标。测试将分离选区对照 Pango 的 `get_x_ranges`，将预编辑候选锚点对照 `get_cursor_pos`。这里验证的是布局和传给输入法的坐标，候选窗口的实际显示位置还由合成器与输入法决定。ARM64 与 RV64 仍待真机验证。

# 按需编译

x86-64 库的实现来自 `src/*.S` 和按需选择的 `src/platform/*.S`。其他架构使用 [指定目标的汇编源](architectures.md)。核心库不依赖系统图形库。平台适配器直接调用对应系统 API，见[编译与调用](platforms.md)。Python 用于构建、清单校验和测试。示例和测试不链接到发布库。

## 从小配置开始

只用按钮时，在应用的 auimanifest.json 中写入以下内容。

```json
{"version":1,"modules":{"button":true}}
```

```sh
python3 build.py lib --manifest profiles/button.json --output build/button
python3 build.py static --manifest profiles/form.json --output build/form
python3 build.py lib --full --output build/full
```

`modules` 是白名单。缺少的依赖会自动加入，显式设为 false 的依赖会触发报错。没有选择平台时的空白名单、未知键、重复键、非布尔开关均会报错。v1 清单完全省略 modules 时采用全量兼容模式。v2 省略 modules 时只添加所选扩展和平台的必需依赖。项目根清单只选择 Material Studio 需要的功能，不提供全部 API。应用若调用未选功能，链接时会报未定义符号。多个配置请分别传入 --output。

Linux 可加 `--compact` 使用 LLD 减少 ELF 对齐开销。静态链接时在应用对象后写 `build/form/libaui.a -Wl,--gc-sections`，链接器会进一步丢弃未调用的独立函数。归档文件自身包含符号和重定位信息，不能用 .a 文件大小判断最终应用增量。共享库需要保留选中模块的导出。体积比较应固定编译器、链接器和参数，分别看文件大小与 `size -A` 的 .text。

## 模块表

| 模块 | 能力 |
| --- | --- |
| raster、blur、glass | 圆角栅格化、模糊、毛玻璃。glass 依赖前两者 |
| button、switch、slider | DPI 版控件绘制和事件。switch 单独引入 crossfade |
| checkbox、radio | 复选框、连续单选组，使用 AuiControl 的 0/1 值 |
| input、paint、legacy | 基础按钮输入、绘制、旧版 96 DPI 包装函数 |
| animate、crossfade、matte | 独立的缓动、混合和透明通道重建 |
| imeEdit | 将输入法的周边删除和提交原子应用到 AuiEdit，依赖 edit |
| bitmap | 使用应用传入的单色位图字形 |
| edit、editPaint、multiline | UTF-8 编辑、输入框绘制、多行插入和上下行导航 |
| scroll、scrollPaint、hscroll、viewport | 垂直滚动状态、垂直绘制、横向捕获和绘制、定高列表可见行 |
| box、grid、align | 横纵布局、等分网格、叠放时的逐轴对齐和拉伸 |
| frame、caption、captionIcon、hit | 拖动与八向缩放命中、标题按钮几何、关闭/最大化/最小化图标、逆序命中 |
| focus、route | 64 位焦点掩码、节点树事件分发。route 可独立处理超过 64 个节点 |
| progress、step | 千分比进度绘制、饱和整数步进 |
| select、popup | 选中/预选/提交/取消状态、浮层避边和上下翻转 |
| manifest、theme | 只读窗口策略和配色表，互不依赖 |

具体依赖和导出见 [tools/modules.py](../tools/modules.py)。[控件接口](../include/aui_widgets.h)、[编辑和滚动](../include/aui_edit.h)、[事件路由](../include/aui_route.h) 的注释列出单位、索引和调用约定。

## 使用边界

- `aui_box` 先分配最小尺寸，再按权重分配剩余像素。容器过小时返回 0 并保留原输出。用多个嵌套的 box 组合行列。
- `aui_dispatch` 使用从 1 开始的节点编号，父节点在前。按下捕获，释放或失焦清理，回调返回 0 时沿父链冒泡。宿主负责将原生事件转换成 AuiMessage。
- `aui_select` 是最多 64 项的菜单、下拉框或标签切换状态。弹窗内容、文字、键盘映射和绘制由应用提供。viewport 只计算可见范围，不保存行数据。
- multiline 接受 LF 与制表符，按码点定位。排版、窗口与输入协议可由宿主处理，Linux 也可选择 [Wayland 和文字模块](native.md)。
- `theme` 通过清单顶层的 theme 对象设置，需同时启用 modules.theme。base 可选 dark、light 或 contrast。可覆盖 accent、hover、pressed、track、thumb、focus，格式为 #RRGGBB。只有所选的六个颜色被写入库。示例见 [profiles/form.json](../profiles/form.json)。

## 核查

```sh
python3 build.py all --smoke --probe
python3 tests/modules.py
python3 tests/static.py
python3 tests/asm_only.py
python3 tests/wayland/check.py
```

第一项使用隔离的全量库跑控件测试，发布库仍按应用清单编译。后三种构建核查分别检查逐模块导出、静态裁剪和实际汇编输入。汇编审计需要 Linux、GCC、strace 和 GNU binutils。Wayland 测试依赖见[调试指南](guide.md)。

位图文字模块 `bitmap` 导出 `aui_bitmap_text`。窗口和键盘、字体、体积报告详见[原生模块](native.md)。

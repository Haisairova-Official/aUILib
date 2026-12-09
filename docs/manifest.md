# 应用清单和输入控件

应用根目录的 `auimanifest.json` 在编译时生效。配置示例见[默认清单](../auimanifest.json)。在应用目录运行 `python3 /path/to/aUILib/build.py lib` 时，脚本优先使用当前目录的清单，找不到时使用 aUILib 自带的默认值。也可以通过 `--manifest path/to/auimanifest.json` 指定清单，相对路径以调用目录为准。

| 字段 | 默认值 | 宿主行为 |
| --- | --- | --- |
| platforms | 库默认不选 | [平台适配器](platforms.md)，可选 wayland、x11、win32 以及[原生适配器](native.md) |
| version | 1 | 整数 1 或 2 |
| handoffWindowControls | false | false 由应用绘制标题栏并处理命中，true 交给系统或窗口后端 |
| openWindow | true | 无参数时启动 GUI，false 采用命令行入口 |
| initialLayout | "system" | system 跟随桌面，floating 请求浮动，tiled 请求平铺 |
| transparent | true | 请求透明表面和可用的原生模糊 |

版本 1 的清单省略 modules 时选择全部 38 个原有核心模块。版本 2 的 modules 和 extensions 是两份布尔白名单。省略时对应集合为空，至少要选一个功能或平台，依赖会自动加入。两个版本的 `--full` 都只扩展原核心。版本 2 禁止把显式关闭的选项作为依赖加入。扩展必须通过版本 2 显式选择，不会进入旧应用。完整清单示例见 [all-extensions.json](../profiles/all-extensions.json)。

下例只选择饱和整数步进。使用 `--target-triple` 在编译时选择架构，详见[跨架构构建](architectures.md)。

```json
{"version":2,"modules":{"step":true},"extensions":{}}
```

重复字段、未知字段、类型错误和非法枚举会中止构建。清单只接受数据，不包含命令或源代码。

选用窗口策略接口时在 modules 中启用 manifest。根目录清单是演示程序配置，Material Studio 不需要读取该接口。详见[模块表](modules.md)。

## 接入

Python 构建工具将经过校验的整数写到生成目录。汇编文件 `src/manifest.S` 将其放入只读段，`aui_manifest()` 返回静态只读指针。运行时不读 JSON。使用自有构建系统时，运行以下命令并将生成文件作为编译 `manifest.S` 的依赖。

```sh
python3 vendor/tools/manifest.py auimanifest.json build/auimanifest.inc
gcc -c -include build/auimanifest.inc vendor/src/manifest.S -o build/manifest.o
```

每份二进制库只有一份清单。多个应用需要不同配置时，请分别链接各自的汇编对象，或随应用分发各自构建的私有动态库。不要让不同清单的构建同时写同一个输出目录。

窗口由宿主创建。宿主读取 `const AuiManifest *cfg = aui_manifest();`，在建窗前处理 `open_window`、`handoff_window_controls` 和 `transparent`，映射窗口后再处理 `initial_layout`。TeaGFX 已接入四项策略，Material Studio 保留自身的演示逻辑。niri 可能不提供系统标题栏，建议保留自绘按钮。

## 单行输入框和滚动条

使用 [aui_edit.h](../include/aui_edit.h)。`aui_edit_init` 绑定调用方持有的缓冲区，容量包含 NUL。向 `aui_edit_insert` 传入输入法提交的 UTF-8 或剪贴板文本，失败时原文和选区不变。键盘事件交给 `aui_edit_key`，鼠标命中经宿主排字引擎换算为字节偏移后交给 `aui_edit_move`。左右移动和删除按 Unicode 码点处理，不合并组合字符。光标和选区像素位置由宿主测量，调用 `aui_edit_reveal` 和 `aui_edit_paint` 后在内框裁剪区绘制文字。

将 AuiScroll 清零，调用 `aui_scroll_range` 设置内容大小与一页大小。滚轮和翻页交给 `aui_scroll_by`，轨道按下、捕获后的移动和释放交给 `aui_scroll_pointer`。绘制时调用 `aui_scroll_paint`。内容单位可以是行或像素，轨道始终用物理像素。

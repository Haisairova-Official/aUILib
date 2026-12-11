# 原生 Wayland 窗口与文字

Linux x86-64 下可在不引入 SDL、GTK 或 Qt 的情况下打开窗口。库实现全部为 GAS 汇编，示例应用使用 C。系统 Wayland、XKB、Pango/Cairo 仍是外部库。新窗口接口使用独立的 Wayland 连接，每个窗口由一个线程管理。

## 构建和运行

准备 Python 3.9+、GCC、GNU binutils、LLD，以及 wayland-client、xkbcommon、Pango、Cairo 和 GObject 开发库。在源码根目录执行以下命令。

```sh
python3 build.py lib --manifest profiles/native.json --compact --output build/native
gcc -Os -Iinclude examples/native.c -Lbuild/native -laui -Wl,-rpath,'$ORIGIN' -o build/native/example
build/native/example
```

使用 SDK 预编译版可直接执行以下命令。

```sh
gcc -Os -Iinclude examples/native.c -Llib/native -laui -Wl,-rpath,'$ORIGIN/lib/native' -o example
./example
```

点击按钮或按空格计数，按 Esc 或点击右上角关闭。使用 `--smoke` 连续提交八帧后退出。平铺时由合成器决定窗口大小。示例自行绘制标题区，应用自行落实清单的窗口策略。

## 裁剪

| 选择 | 功能 | 直接链接 |
|---|---|---|
| modules.bitmap | 应用传入单色字形，按字节索引 | 无 |
| platforms 中的 wlwindow | xdg-shell、双缓冲、指针、滚轮、分数缩放 | wayland-client、libc |
| wlkeyboard | 键盘符号和 Unicode，自动选择 wlwindow | xkbcommon |
| wayland | 背景模糊协议，也可由自有窗口调用 | wayland-client |
| pangotext | UTF-8 单行测量、裁剪、对齐和省略 | pangocairo、pango、gobject、cairo |

只需窗口和栅格时用 `profiles/window.json`。只需位图字形时用 `profiles/bitmap.json`。不选文字模块时无需字体库。位图接口最多每行 32 位，低位在左，调用方保证数组长度至少为 count × height。按原值写入预乘 ARGB，背景位不变。此路径不执行 Unicode 整形。

## 调用约定

见 [头文件](../include/aui_native.h) 与 [示例](../examples/native.c)。创建时宽高为逻辑单位。scale 的 120 表示 100%。首次收到 RESIZE 后调用 begin，读取实际像素尺寸并绘制整帧，随后调用 present。begin 返回 0 时等待 READY 或首次 RESIZE，负值表示失败。begin 与 present 之间不要派发事件。提交后像素归合成器使用。present 和 action 返回 1 表示请求已提交或排队，合成器可以忽略请求。

poll 每次最多返回一个事件，可能仅处理协议消息而返回 0。BUTTON 的 code 为 Linux 按钮号，value 为按下状态。WHEEL 的 code 为轴，value 为 24.8 定点数。KEY 的 code 为 XKB keysym，unicode 为码点，modifiers 是当前键盘布局的原始掩码。RESET 表示队列溢出，清除捕获与按键状态。移动或缩放须在按下时发起，边缘值采用 xdg_toplevel.resize_edge。结束时调用 destroy。

无分数缩放协议时使用 1 倍缓冲。当前使用第一个 seat，保留一个备用 seat 的全局 ID。当前 seat 移除后切换并发送 RESET。多 seat 同时输入和无障碍桥接暂未实现。

## 文字输入

`wlime` 只依赖原生窗口与载荷管理，不要求 XKB 或 Pango。编辑器模块 `imeEdit` 自动选择 `edit`，可独立用于其他宿主。示例为方便显示预编辑和处理普通按键，也选择了 Pango 与 XKB。

```sh
python3 build.py lib --manifest profiles/input.json --compact --output build/input
gcc -Os -Iinclude -include build/input/auimanifest.inc examples/input.c -Lbuild/input -laui -Wl,-rpath,'$ORIGIN' -o build/input/example
build/input/example
```

应用设置 `AuiImeState` 后调用 `aui_ime_focus`。每个编辑框使用不同的正整数 id。正文、锚点、光标或候选框定位改变时更新状态。坐标为缓冲区像素，库负责转为 surface 逻辑坐标。普通按键、鼠标移动光标或粘贴导致外部变化时在 flags 添加 AUI_IME_EXTERNAL，提交输入法自身的变化时不加。窗口离焦时清除预编辑，重新进入时恢复编辑框状态。结束编辑传 NULL。返回 0 表示协议不可用，应用仍可处理普通键盘事件。密码框设置 AUI_IME_PASSWORD 后不保留或传送周边正文。普通输入最多传送 4000 个 UTF-8 字节，选区超过上限时省略上下文。

每个 AUI_WIN_IME 对应一批更新。调用 `aui_window_payload` 获得 `AuiImeBatch`，紧接着是提交串和预编辑串，各带结尾 NUL。所有偏移与长度按字节计，长度不含 NUL。只在 id 匹配时处理。先清掉旧预编辑，存在正文变更时调用 `aui_edit_apply_ime` 一次，再更新周边正文和预编辑显示。空批只清预编辑，不删除选区。负的预编辑光标表示隐藏。按键与预编辑不能重复写入。示例的 --trace 会打印正文，只对测试数据使用。

## 事件载荷和剪贴板

窗口拥有事件载荷。下一次调用同一窗口的 poll 或销毁窗口会使上次的指针失效。需要跨调用保存时立即复制。队列溢出发送 RESET，应用清除捕获、预编辑和待处理操作。

`wlclipboard` 自动选择窗口、事件载荷和数据传输。仅需剪贴板可选 `profiles/clipboard.json`，不会引入 XKB。用本 seat 最近一次真实按下的 serial 调用 `aui_clipboard_set`。库保存 UTF-8 快照，传 NULL 清空，传空串则提供长度为零的文本。AUI_WIN_SELECTION.value 表示是否有可读的文本。丢失焦点后接收方 offer 失效，已复制的源仍可向其他客户端提供数据。应用须继续派发窗口事件。

调用 `aui_clipboard_request` 请求粘贴。返回 1 表示已排队，0 表示无可用文本或协议，负值表示错误。AUI_WIN_PASTE.value 为 1 才能按载荷长度取正文。长度不含结尾 NUL。AUI_WIN_SENT 仅表明一次 FD 写入结束，不代表其他应用已粘贴。单次上限为 1 MiB，接收端拒绝内嵌 NUL 和非法 UTF-8，五秒超时。每窗口最多七笔同时传输，同一时间只允许一笔粘贴。失败时保留编辑器原状态。

在上方输入示例中，将清单改为 `profiles/input-clipboard.json` 即可使用 Ctrl+C、Ctrl+X 和 Ctrl+V。编译示例时保留 -include。剪贴板返回前切换输入框、发生编辑或进入预编辑时，示例丢弃过期结果。

## 双向拖放

单独使用 `profiles/drag.json` 可构建窗口、栅格和拖放。选择 `profiles/input-drag.json` 可运行含输入法、剪贴板和拖动柄的示例。用鼠标按住输入框旁的拖动柄，向其他支持的窗口拖出选区或字段内容。

调用 `aui_drag_target(w, AUI_DRAG_TEXT | AUI_DRAG_URI)` 为后续进入窗口的拖动启用接收，传 0 关闭。支持的方向均为 COPY。ENTER 和 MOTION 的 code 为可用格式掩码，value 是本次选中的单个格式或 0，优先选择 URI，其次为 UTF-8 文本和 text/plain。DROP 使用放下时的像素坐标，code 为选中格式，value 为 1 时才能读取完整载荷。URI 列表保持原始字节。应用应自行校验路径、协议和访问权限，示例仅展示内容。传输复用剪贴板相同的上限、超时和载荷生命周期。

拖出时用按下事件的 serial 调用 `aui_drag_start`，传一个格式和有效文本。序号必须对应仍按住的指针，且不能重复发起。FINISHED 和 CANCELLED 表示源的最终状态。低于 v3 的数据设备没有完成通知，后续新的按下操作能替换旧源。应用不能把松键、拖动结束或普通 SENT 事件当作对方已处理数据的证明。

## 按键重复与四项联用

选择 `wlrepeat` 自动编译 `wlkeyboard` 和 `wlwindow`。键盘按下、释放、重复分别是 KEY.value 1、0、2。重复的 serial 为 0，不用于复制或拖出。应用只应让连续编辑命令处理重复，不能反复激活按钮或提交预编辑。仅在可用的键盘版本至少为 v4 且系统启用重复时启动计时。使用单调毫秒时钟，最大每秒 1000 次，卡顿时跳过已错过的重复。

`profiles/input-full.json` 选择四项功能和展示所需的编辑、绘制及文字模块。输入法需要合成器支持 text-input-v3 及实际运行的输入法。示例的普通输入框只接受单行文本，不自动打开 URI。需要完整的 Linux 核心、Wayland 和 X11 特效时使用 SDK 的 lib/complete。X11 模块只提供现有特效接口，这四项输入功能运行在 Wayland 上。

## 体积和验证

每次生成动态或静态库都会在旁边生成同名 .json。文件大小取自实际产物，对象分项来自链接前的 size，多个模块共用同一对象时合并列出。window_state_bytes 是固定窗口状态，不含动态帧、文字、传输及系统库分配。needed 只列直接依赖，静态库列 link_flags。

所有动态库的发布硬上限为 **100,000 字节**，常规链接和紧凑链接均强制检查。紧凑配置另保留纯核心 16 KiB、选配平台 64 KiB 的较小门槛；常规链接超过这些较小目标会警告，但超过 100,000 字节一律失败。`--budget 16384` 可进一步收紧上限，不能放宽到 102,400 字节。静态归档是开发中间文件，默认不套用动态库预算，可另设 `--budget`。

Material Studio 按程序与随附动态库的合计检查，表单与 Aulc 按最终单文件检查。超限候选文件不会替换已有同名发布文件。自建应用可用 `python3 tools/budget.py app libaui.so` 检查分发总量。当前测量与回归命令见[稳定性验收](stability.md)。

```sh
python3 tests/input_abi.py
python3 tests/input_build.py --require-all
python3 tests/input/check.py
python3 tests/input/ime_python.py
python3 tests/input_wait.py --asan
python3 tests/input/transfer.py --asan
python3 tests/input/repeat_clock.py --asan
python3 tests/input/example.py --live
python3 tests/native.py
python3 tests/native.py --live
python3 tests/asm_only.py
python3 tests/modules.py
```

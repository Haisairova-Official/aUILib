# aUILib 下一阶段计划 · 多架构与原生界面

2026-12-09　｜　承接 P0–P4　｜　**P5–P11 本地验收通过，真机与 Apple SDK 待验**

**第一项交付已完成。** 通过正式构建让同一份只选 `step` 的清单，分别生成 Linux x86-64、ARM64 和 RISC-V 64 的库。每份库只含一个架构的一个函数。用它先验证构建、调用约定和裁剪，再迁移绘制与编辑。移动端先打通 Android ARM64 和 iOS ARM64 各自的一块画布，再接触控、软键盘和无障碍。

| 顺序 | 交付物 | 通过标准摘要 |
|---|---|---|
| P5 | 按架构和功能选源码 | 同一清单生成三种 Linux 库，未选模块无增量 |
| P6 | ARM64、RV64 核心 | 38 个模块、43 个导出、零系统依赖，逐像素对照 |
| P7 | 共用事件、触控与编辑接口 | 同一操作轨迹得到一致的文本、选区和焦点 |
| P8 | Wayland、Android、iOS 三个独立后端 | 逐平台验证窗口、中文输入与生命周期 |
| P9 | 编辑器、自适应表单、菜单和虚拟列表 | 10 万行列表按可见区取数 |
| P10 | 系统对话框、授权与无障碍 | 目录选择可取消，读屏器可以完成表单 |
| P11 | 集成与发布 | 解包复建、体积、运行记录、平台支持矩阵 |

## 1　立项时与 GTK 4 和 Qt 6 的差距

下列对照表与起点数字保留立项时状态。当前覆盖范围和分发体积见[稳定性验收](stability.md)，移动端见[平台验收](native-targets.md)和[应用增量](mobile-cost.md)。

桌面以 GTK 4 和 Qt Widgets 为参照，移动端看 Qt 的 Android、iOS 部署能力。判断标准是应用接入一个常见功能后，还需要自己写多少窗口、输入和状态管理代码。没有用不同功能范围的安装包做体积或性能排名。

| 优先级 | aUILib 已有 | 宿主现在仍要做的工作 | 参照能力 |
|---|---|---|---|
| 最高 | x86-64 汇编、C ABI、7 种语言示例 | 为每种 CPU 和系统选择正确的实现、工具链和包。Win32/X11 只有部分特效接口，完整原生输入集中在 Linux Wayland | [Qt 支持平台](https://doc.qt.io/qt-6/supported-platforms.html) · [GTK 后端](https://docs.gtk.org/gtk4/building.html) |
| 最高 | 原生 Wayland、预编辑、剪贴板、拖放、按键重复 | 把按键和原始修饰键映射到控件，协调后台任务、快捷键和输入焦点。每个窗口各有一条连接，缺少同连接父子窗与统一等待 | [GLib 主循环](https://docs.gtk.org/glib/main-loop.html) · [Qt 文件描述符通知](https://doc.qt.io/qt-6/qsocketnotifier.html) |
| 高 | UTF-8 字节偏移、按码点编辑、LF 多行、Pango 单行测绘 | 自行命中光标、处理字素簇、双向文本、软换行、撤销和过期粘贴。示例仍按前缀测宽 | [GtkTextView](https://docs.gtk.org/gtk4/class.TextView.html) · [QTextLayout](https://doc.qt.io/qt-6/qtextlayout.html) |
| 高 | box、等分 grid、align、事件树、焦点及选择状态 | 处理自然尺寸、窄窗换行、菜单键盘行为、弹层关闭和焦点恢复。`popup` 只计算位置，`select` 最多 64 项，`route` 无此 64 项限制 | [GtkLayoutManager](https://docs.gtk.org/gtk4/class.LayoutManager.html) · [QLayout](https://doc.qt.io/qt-6/qlayout.html) · [QAction](https://doc.qt.io/qt-6/qaction.html) |
| 高 | 定高可见范围、滚动条、进度条 | 维护行标识、增删后的滚动锚点、选择和日志跟随。尚无可直接复用的数据视图 | [GTK 列表](https://docs.gtk.org/gtk4/section-list-widget.html) · [Qt 模型与视图](https://doc.qt.io/qt-6/model-view-programming.html) |
| 高 | 标题按钮图形与命中、编译期窗口策略 | 协商服务端装饰，处理 niri 上的自绘回退，处理异步目录选择和父窗口关联 | [GtkFileDialog](https://docs.gtk.org/gtk4/class.FileDialog.html) · [QFileDialog](https://doc.qt.io/qt-6/qfiledialog.html) |
| 高 | Tab 导航、焦点颜色、对比配色 | 向读屏器提供名称、角色、值、操作和状态变化。仅绘制像素无法传递这些信息 | [GTK 无障碍](https://docs.gtk.org/gtk4/section-accessibility.html) · [Qt 无障碍](https://doc.qt.io/qt-6/accessible.html) |
| 后续 | CPU 栅格、双缓冲、整帧重绘、六色主题 | 帧调度、局部重绘、图标资源、运行时主题和翻译。缺少表格、树、富文本及设计工具 | [Qt Widgets](https://doc.qt.io/qt-6/qtwidgets-index.html) · [GTK 组件目录](https://docs.gtk.org/gtk4/) |

### Android 和 iOS 的实际情况

| 项目 | Android | iOS / iPadOS |
|---|---|---|
| Qt | Qt 5.2 时已宣布生产级支持，Qt 6 有设备调试与打包流程 | 同期支持。Qt 6 提供结合 Xcode 的构建、测试和部署流程。[Qt 5.2 公告](https://www.qt.io/blog/2013/10/23/qt-5-2-beta-available) · [当前移动开发文档](https://doc.qt.io/qt-6/mobiledevelopment.html) |
| GTK | GTK 4.18 引入时标为实验性。当前构建选项包含 `android-backend`。[GTK 开发日志](https://blogs.gnome.org/gtk/2025/02/01/whats-new-in-gtk-winter-2025-edition/) | 官方 [GDK 后端清单](https://docs.gtk.org/gtk4/building.html)列了 macOS，未列 iOS。未找到同级官方 UIKit 后端，无法据此排除社区试验 |
| aUILib | 单函数可生成 ARM64 ELF 目标文件。尚无可运行的 Android 窗口、输入后端或 APK | 单函数可生成设备和模拟器各自的 ARM64 Mach-O 目标文件。尚未用 Apple SDK 链接、签名或运行 |

## 2　立项时的构建基准

Linux x86-64，GCC 16.2.1 配合 LLD 23.1.5 和 `--compact`。数字是未压缩的 libaui.so，不含应用、系统库、字体和像素缓冲。四个已收录 SDK 的配置与 SDK 逐字节一致。

| 配置 | 文件大小 | 每窗口固定状态 | 直接动态依赖数 |
|---|---:|---:|---:|
| raster | 2,984 B | 无 | 0 |
| button | 3,688 B | 无 | 0 |
| core，38 个核心模块 | 15,000 B | 无 | 0 |
| window | 17,584 B | 4,464 B | 2 |
| input-full，四项输入与示例所需模块 | 37,648 B | 6,024 B | 7 |
| complete，全部当前核心与 Linux 适配器 | 53,824 B | 6,024 B | 9 |

**核心只余 1,384 B。** 目前 `tools/modules.py` 遇到省略 modules 的旧清单会选择所有核心模块。`tools/platforms.py` 的依赖解析只沿单条父链走。新控件直接加进旧默认集合，会让所有旧应用一起变大。

**移植量**　目前有 24 份核心和 12 份平台汇编源文件。构建脚本限制主机架构，`src/abi.inc` 写死 x86-64 寄存器和栈帧，`src/raster.S` 使用 SSE2，`src/platform/wltransfer.inc` 还包含 Linux x86-64 系统调用。Rust、LuaJIT 和 C# 等绑定也有 x64 限制。要逐层移植。

**已做的独立试验**　原 x86-64 与新写的 AArch64、RV64GC 汇编 `aui_step` 分别通过 2,401 组边界值与 10,000 组确定性随机输入。x86-64 本机运行，另两项在 QEMU 用户态运行。静态库实际调用，动态库仅核对架构、唯一导出和零依赖。移动目标只查对象格式与符号。试验未接入主库，正式阶段的验收项保持未勾选。

## 3　架构、操作系统、功能分别选择

| 首批目标 | 实现与 ABI | 必须分开验证的内容 |
|---|---|---|
| Linux x86-64 | 原有 SysV 与 SSE2 | 旧清单、导出、哈希和大小作为回归基准 |
| Linux ARM64 | 小端 AArch64、[AAPCS64](https://github.com/ARM-software/abi-aa/blob/main/aapcs64/aapcs64.rst) | 先验证整数与标量绘制，NEON 优化单独选，检查栈对齐和保留寄存器 |
| Linux RISC-V 64 | 小端 RV64GC、[LP64D](https://riscv-non-isa.github.io/riscv-elf-psabi-doc/) | 基础版本无需 V 扩展，逐项检查符号扩展、内存对齐和重定位。RVV 留作独立优化 |
| Android ARM64 | [arm64-v8a](https://developer.android.com/ndk/guides/abis)、NDK、ELF | Android 系统库、生命周期、触控与 JNI。Linux RV64 移植不构成 Android RISC-V 支持 |
| iOS ARM64 | [Apple ARM64 ABI](https://developer.apple.com/documentation/xcode/writing-arm64-code-for-apple-platforms)、Mach-O | 设备和模拟器分别构建。保留 x18，验证栈参数、符号前缀与系统调用界面，使用 Apple SDK 链接 |

先做 64 位小端。ARMv7 与 RV32 留给单独的 32 位移植，届时重新计算指针、回调、结构体、对齐和所有绑定布局。Win64 继续跑原有交叉链接检查，Windows ARM64、macOS 和完整 X11 后端另列。

- 公开头文件、事件含义、清单和测试向量共用。指令、ABI 宏和系统调用按目标拆分。数据常量与协议描述可共用汇编 include。每个目标只编入一种实现，禁止把多套架构塞进同一份库。
- 库和随库交付的适配器只允许手写汇编。构建工具可读 JSON、生成常量和绑定声明。C 等语言限独立宿主和测试。禁止用 C 回退、将编译器生成的 C 汇编冒充手写实现，或偷偷把适配逻辑移到宿主。
- 原生系统服务按需调用。可选文字、Wayland、Portal、JNI、UIKit 等依赖只进入所选目标。禁止引入 GTK、Qt 或 SDL 作为 aUILib 的实现。单独报告系统依赖、包增量与堆内存。
- 以下开关、模块名和配置名均为提案。建议增加 `--target-triple`、`--sysroot`，沿用现有 `lib` 和 `static` 子命令。以构建目标决定系统和架构，明确区分编译主机与运行目标。缺少实现时报告目标、模块和依赖路径，直接失败。

## 4　实施顺序与通过条件

每一阶段先交付最小可运行示例和失败用例，再检查功能、ABI、裁剪和体积。阶段记录分为通过、失败、未验证。共用阶段通过后，各平台可独立验收。每个平台只依据本平台的结果打勾。

### P5　先交付一个能跨架构裁剪的模块

- [x] **P5.1** 固化上表六个配置的输入清单、编译器版本、导出、依赖和固定状态。将试验的 `step` 接入正式构建。对三个 Linux 目标各生成 .a 和 .so，检查架构、归档成员、唯一公开符号 `aui_step`，用 C ABI 运行同一批 12,401 组测试。动态加载也须实测。
- [x] **P5.2** 统一核心、扩展和平台依赖图，检测循环、显式禁用的依赖、重复项、目标不支持及输出目录串包。清单 v1 和 `--full` 保持现有 38 个核心的含义。拟用 v2 的 `extensions` 白名单单独选新控件，空白名单不带扩展。另建显式全扩展配置。
- [x] **P5.3** 核对静态库、动态库、Makefile 的对象清单一致。审计实际汇编输入、链接映射、导出、系统依赖和协议字符串。保留旧四项输入的 16 组静态与动态组合。新功能至少覆盖单选、全关、成对、全开和依赖冲突。
- [x] **验收**　同工具链下，旧六个配置关闭新增项时不得增加字节数、依赖或固定状态。无关目标对象为零。故意选择尚未移植的模块必须失败，不能返回空实现。

**P5 验收记录**　2026-12-09。六个 x86-64 旧配置增量均为 0 B。三目标静态与动态客户端各跑 12,401 组，共 74,406 组通过。依赖图 8/8、旧输入开关 16/16 静动态配对、实际汇编来源和链接映射审计均通过。v2 暂无注册扩展，用测试注册表覆盖 8 组开关，9 份空扩展构建与旧版逐字节一致。混用目录、目标缺失、并发写、超预算和错误对象均被拒绝。ARM64 和 RV64 使用 QEMU 与目标 glibc。复测命令见 docs/architectures.md。

### P6　移植无系统依赖的核心

- [x] **P6.1** 从 `step → align → box/grid → scroll/viewport → edit/imeEdit → route` 依次迁移。用结构体偏移、寄存器哨兵、栈参数和回调往返测试检查 ABI。保留 AuiEdit 与 AuiWindowEvent 的 32 B 布局。
- [x] **P6.2** 迁移 raster、bitmap、paint、blur、glass 与其余模块。先验证标量版本。用奇数宽、非紧凑 stride、透明边界、最大半径、错位起点和缓冲哨兵测逐像素一致性。向量版另测尾部和越界，默认 RV64 不发出 RVV 指令。
- [x] **P6.3** 核对 38 个模块、43 个核心导出、零动态依赖。用相同测试向量验证 7 种绑定的生成逻辑和平台判断。各目标先跑 C ABI 和至少一种可用的非 C 绑定。没有运行时的组合逐格标未验证。
- [x] **验收**　三个目标分别通过核心行为、静态裁剪、动态加载、跨架构像素比较和绑定示例哈希 `e46c560f`。ARM64 与 RV64 各保留一份真机记录后才标真机通过。QEMU 时间不用于性能排名。

**P6 软件验收记录**　三目标的 38 个核心模块、43 个导出、静态裁剪、动态调用和寄存器哨兵通过。三架构共 114 组单选配置全部通过。控件、布局、编辑、路由和像素向量逐字节一致，C、C++、Python 三目标示例均输出 e46c560f。其余四种绑定已在 x86-64 验证，另外两架构未验证，详见 docs/architectures.md。按用户确认，ARM64 和 RV64 的真机项单独保留待验，当前继续 P7。

**架构验证状态**　x86-64 本机通过，AArch64 和 RV64GC 在 QEMU 用户态通过。两者均无真机记录，不作为设备性能结论。

### P7　让不同系统共用事件和编辑行为

- [x] **P7.1** 增加独立的动作映射与焦点控制。复用 `route`，新事件用独立扩展结构承载，旧事件编号和载荷有效期保持不变。快捷键、菜单和按钮可调用同一动作。测试 128 节点、隐藏父树、焦点切换、丢失捕获和 RESET。
- [x] **P7.2** 按需选择触控、滚动手势、长按和惯性。每个触点有稳定 ID。测试双指交叉、取消、滑动中抬手、系统接管、旋转和后台恢复。一次轻触只触发一次按钮，滚动不能误点，未选触控时不分配触点表。
- [x] **P7.3** 定义文字测量、坐标命中、视觉光标和选区矩形的一组接口。内部保留 UTF-8 字节偏移，按平台接口转换 UTF-16 单元、码点和字素边界。把预编辑、提交、删除和选择变更作为可验证的事务。准备独立的名称、角色、值和动作数据，供后续读屏桥接。
- [x] **验收**　向同一份双输入框测试注入鼠标、触摸和键盘轨迹，逐项比对焦点、正文、选区和触发次数。覆盖中文、组合音标、家庭 emoji、阿拉伯文混排、选区替换及过期粘贴。密码模式不向输入法上下文、日志或语义快照传送明文。

**P7 验收记录**　10 个可选扩展完成，三架构共 171 组静动态配对构建和依赖冲突测试通过。双框轨迹、20,000 次触控、128 节点、过期粘贴、密码快照和选区通过。Pango 对照曾发现双向交界命中邻格，已修复并回归。完整交互配置分别为 8,504 B、7,568 B、6,888 B。六个旧配置增量仍为 0 B。Win64 只做交叉链接。字素断点由排版引擎提供，见 docs/interaction.md。

### P8　平台分别接入，同一张测试表

各平台先运行“一块画布、一个按钮、一个中文输入框”的最小应用，再扩大模块范围。每个平台单独记录可链接、能启动、输入可用、真机通过四项结果。平台之间共享 P7 的测试数据。

#### P8-L　Linux Wayland

- [x] ARM64 和 RV64 按平台分别迁移窗口、键盘、文字、IME、数据传输和重复键。逐一复核 syscall、信号屏蔽、FD 生命周期和协议参数，重跑原 11 项私有协议测试和 16 组构建组合。真实桌面复测 175% 缩放、Rime 选词、拖放与并发粘贴。
- [x] 新增可选的统一等待和后台唤醒，接入宿主 FD 与定时器。旧单窗口创建路径保持可用。先让三个独立窗口同时等待，再提供同连接父子窗和原生弹窗。交错关闭 100 轮后 FD 回基线。空闲且无定时任务时阻塞等待，重复键和传输期间不饿死后台通知。
- [x] 按 [Wayland 装饰协议](https://wayland.app/protocols/xdg-decoration-unstable-v1) 协商服务端装饰。选择自动回退时，缺少协议或收到客户端装饰模式就启用自绘按钮。明确强制交给宿主的旧策略。niri 与提供服务端装饰的环境各测一次，确保只出现一套控件，最大化和恢复状态同步。

#### P8-A　Android ARM64

- [x] 先用 NDK 的 [NativeActivity](https://developer.android.com/ndk/reference/group/native-activity) 与 [ANativeWindow](https://developer.android.com/ndk/reference/group/a-native-window) 接画布、触控、返回键和生命周期。原生库只打包选定 ABI。验证旋转、窗口重建、后台切换、像素格式、行跨度和 [16 KB 页面兼容](https://developer.android.com/guide/practices/page-sizes)。
- [x] 软键盘单独验收。用汇编调用 JNI，验证 [InputConnection](https://developer.android.com/reference/android/view/inputmethod/InputConnection) 的预编辑、选区、提交、删除和光标定位。先验证系统现有文本服务能否满足需求。若必须自带 JVM 类或代理，记录具体缺口，宿主接入示例与纯汇编库分开，后者的完整输入项保持未通过。
- [ ] **验收**　在模拟器和 ARM64 真机分别运行 APK。中文候选只提交一次，长按选区与复制粘贴可用，键盘弹出后光标可见。连续 50 次切后台和重建表面不保留失效窗口或 JNI 引用。未选输入法的画布包不含输入法桥接代码。

#### P8-I　iOS / iPadOS ARM64

- [ ] 在 macOS 和 Xcode 上分别构建设备与模拟器静态库，按需封装 XCFramework。通过汇编调用 Objective-C Runtime 和 UIKit。首个示例验证 UIView 画布、主线程回调、多点触控、安全区、旋转与前后台切换。
- [ ] 用 [UITextInput](https://developer.apple.com/documentation/uikit/uitextinput) 验证 marked text、选区、候选框定位和提交。只有普通字符插入和退格时，中文输入仍列未完成。测试系统返回手势抢占、键盘遮挡及外接键盘。
- [ ] **验收**　模拟器和签名真机各跑一轮，留存系统版本、链接映射、崩溃记录检查和输入轨迹。设备库和模拟器库不能混用。只有 Mach-O 对象文件时不得标记 iOS 可运行。

**P8 本地验收记录**　Linux 三架构通过 175% 缩放、Rime、拖放、并发粘贴、按键重复和两类多窗各 100 轮。Android 用 Waydroid 13 做早期验证，正式输入版在 API 35 的 16 KiB 页模拟器上通过中文选词、长按复制粘贴，API 30 完成 50 轮带软键盘的后台重建。Apple 双切片通过 Mach-O 与模拟导入检查。按用户决定，ARM64、RV64 真机、Android 手机、Xcode、iOS 模拟器和签名设备验证单列待验。详见 docs/native-targets.md。

### P9　把常用表单做成可复用的控件

- [x] **编辑框**　`field` 处理点击、拖选、预编辑、横滚和焦点。复用同一份排版结果计算命中、光标、选区与 IME 位置。Linux 可选 [Pango Layout](https://docs.gtk.org/Pango/class.Layout.html)。历史记录和软换行分别选择。每次 IME 提交只产生一步撤销，取消不产生历史，历史容量由调用方限制。
- [x] **自适应布局与菜单**　增加最小尺寸、自然尺寸、伸缩、边距和折行。复用 `popup` 与 `select` 做可交互的菜单和下拉框。测长中文标签、窄窗以及 100%、125%、175%、200% 缩放。方向键跳过禁用项，Esc、点外部和失焦均能正确关闭，恢复原焦点。
- [x] **虚拟列表**　先做定高日志。调用方持有数据，以稳定 ID 维持选择和滚动锚点。10 万行仅请求可见行加上下各两行，滚动无逐行全表扫描。尾部跟随、向上阅读、删头和批量追加各有独立断言。变高表格和树另排。
- [x] **验收**　同一份表单逻辑用于桌面与移动端。用双路径框、选目录、开始按钮、进度和日志做样例。应用侧移除逐字符前缀测宽、手写快捷键、列表可见行计算及固定间隔轮询。关闭菜单、历史或列表时对应代码与状态消失。

**P9 本地验收记录**　六个控件扩展分别按需构建，三架构 414 组静动态配对通过。桌面 Rime 双框和 Android 15 模拟器中文输入、菜单、进度及日志通过。示例目录为演示数据，未改动提取业务。详见 docs/forms.md。

### P10　系统服务与无障碍按需接入

- [x] Linux 的 [FileChooser](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.FileChooser.html) 和 [OpenURI](https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.OpenURI.html) 分开选择。处理[父窗口标识](https://flatpak.github.io/xdg-desktop-portal/docs/window-identifiers.html)、取消、服务缺失、中文 URI、窗口销毁和迟到结果。未选 Portal 的应用不新增 D-Bus 依赖。
- [x] Android 与 iOS 选择文件时保留系统返回的 URI 或授权对象，禁止假定能取得普通路径。桌面拖放继续只传数据，文件打开、授权与业务校验归应用。
- [x] 将 P7 的语义数据分别接到 Linux AT-SPI、Android [AccessibilityNodeProvider](https://developer.android.com/reference/android/view/accessibility/AccessibilityNodeProvider) 和 iOS [UIAccessibilityElement](https://developer.apple.com/documentation/uikit/uiaccessibilityelement)。选中一个平台不能引入另两个平台的桥接实现。
- [ ] **验收**　分别用 Orca、TalkBack、VoiceOver 完成聚焦、编辑、激活按钮和读取进度。对照角色、名称、值、焦点通知次数和密码保护。可自动化的接口测试与真机读屏记录分别归档。

**P10 本地验收记录**　Linux 三架构通过 Portal、父窗口和 AT-SPI 测试，x86-64 上 Orca 生成中文播报文本。Android 15 模拟器实测目录授权、重建与 TalkBack 触屏操作，Apple 两切片做了交叉汇编与模拟导入测试。实体设备、音频输出和 VoiceOver 待验。详见 docs/services.md。

### P11　集成、体积和发布

- [x] 先用独立的 TeaGFX 风格示例验证桌面工作流。复用现有 `test_ui.c` 的行为用例，检查两条中文路径、拖入目录、后台唤醒、进度、日志和失败恢复。保留现有 SDL3 宿主和提取核心，单独评估替换，不改写业务数据。
- [x] x86-64 保留紧凑配置的无平台核心 ≤ 16 KiB、常用原生配置 ≤ 64 KiB。2026-12-11 起，全核心加 Linux 适配器及显式全扩展配置统一以 ≤ 100,000 字节为硬上限，见[稳定性验收](stability.md)。不得修改旧配置冒充全量。新架构在 P5 固定工具链和页对齐，分别报告是否达到同一目标，超标逐模块定位。
- [x] 本地发布报告列出各目标的文件、.text、只读数据、固定状态、直接依赖和静态链接增量。Android 对照同一空壳的签名包，Apple 单列未解析导入模型。Linux x86-64、Android 模拟器分别记录机器、系统、启动、空闲调度、堆、缓冲与滚动。计入宿主桥接成本，不以 QEMU 或裸库体积推断速度排名。
- [ ] 各目标原生运行测量仍待补全。需补 ARM64、RV64、Android 真机，Windows 本机及 Apple SDK 环境的峰值堆、缓冲、启动、空闲、滚动数据，以及 Apple 同空壳真实应用增量。
- [x] **发布条件**　逐目标解包复建，核查 ABI、静态裁剪、动态导出和实际汇编输入。发布矩阵逐格注明仅汇编、已链接、模拟通过、真机通过或未覆盖。无真机记录的目标保留预览标识，未通过项不勾选。

**P11 本地验收记录**　Linux 三架构的独立只读预览通过中文路径、拖放、后台唤醒、进度、日志、失败恢复和无写入检查。x86-64 原生，ARM64、RV64 使用 QEMU。x86-64 单文件为 76,608 B，从全量归档只用 step 增加 176 B。Android 同壳表单 APK 增长 28,672 B。7 个目标 40 个配置逐目标解包复建，40 个静态库和 34 个动态库的哈希均一致。详见 [P11 发布记录](release.md)。

## 5　第一轮明确推迟的工作

保留 CPU 绘制和小型应用优先级。后续按实测瓶颈安排帧回调及双缓冲脏区、复杂表格和树、富文本、主题资源、翻译、GPU 与设计工具。局部重绘必须在交替缓冲、窗口缩放和遮挡恢复后与全帧逐像素一致。当前 `READY` 表示缓冲可复用，不能直接当作帧时钟。

**当前入口**　[稳定性验收与复建命令](stability.md)及[P12–P18 计划](roadmap.md)。未完成的设备验证单独保留。P0–P4 的历史数据保留在 docs/plan.md。

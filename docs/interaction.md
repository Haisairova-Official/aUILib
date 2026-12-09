# 可选交互模块

使用 v2 清单中的 extensions 白名单。例如这个应用只需要长按和文本事务，自动加入 touch、textIndex、imeEdit、edit。它无需使用滚动、惯性、界面主题或平台窗口。

```json
{"version":2,"extensions":{"longPress":true,"transaction":true}}
```

使用 `python3 build.py lib --compact --manifest profiles/interaction.json --output build/interaction` 编译完整的交互配置。只编译核心和扩展时，三个 Linux 目标均无系统动态依赖。每次调用都由应用提供状态，多个窗口可分别管理。

| 选项 | 作用与约定 |
|---|---|
| actions | 按优先级查找按键、按钮或菜单绑定，结果是统一动作 ID。重复键不能携带系统输入授权 serial |
| focusRoute | 复用 route，限制焦点范围。捕获丢失清指针，RESET 还要清焦点。原生修饰键由后端标准化 |
| touch | 每个触点由调用方提供 32 B 状态。UP 返回 TAP 时才执行点击。用 CANCEL_ALL 处理系统接管、旋转和后台切换 |
| gestureScroll | 只消费 DRAG 和 END 的像素增量，水平和垂直轴分开管理 |
| longPress | 按接触 ID 发送 TIMER，触发长按后抬起不会产生 TAP |
| inertia | 每轴 20 B，应用在 mode 为 2 时继续请求时钟，传空事件计算该帧步长 |
| textIndex | 校验 UTF-8、UTF-16、码点和字素索引。排版引擎传入完整字素断点，不能切分代理对或组合字素 |
| transaction | 每个编辑框有独立 ID、版本和预编辑缓冲。异步粘贴携带请求时的 ID 与版本，过期则丢弃。离焦或绕开事务直接编辑前调用 CANCEL |
| textGeometry | 从视觉顺序的字素格计算大小、命中、光标和多段选区。每格左右边分别保存 UTF-8 偏移。双向交界优先使用指针所在格的边界 |
| semantics | 生成浅拷贝快照。受保护字段隐去值、选区和数值。name 必须是公开标签。日志只读脱敏快照，原始编辑状态由应用自己保护 |

头文件见 [actions](../include/aui_actions.h)、[touch](../include/aui_touch.h)、[transaction](../include/aui_transaction.h)、[geometry](../include/aui_geometry.h)。所有输入和输出缓冲均由调用方持有。接口不安装系统监听器，不持有用户文字。提交与预编辑使用 UTF-8 字节偏移。

## 验证

[双输入框示例测试](../tests/interaction/replay.c)分别回放鼠标、触控和键盘，核对焦点、选区、动作次数与迟到粘贴。另有[真实 Pango 排版对照](../tests/interaction/shaping.c)。分词和整形由宿主或平台文字适配器提供，交互库本身不依赖 Pango。

按[跨架构测试说明](../tests/arch/README.md)准备 sysroot，在项目根目录执行以下命令。

```sh
python3 tests/interaction/check.py --sysroots build/sysroots-core
python3 tests/interaction/matrix.py
python3 tests/arch_win64.py
```

前两项分别检查三种架构上的静态和动态调用、单选和两两组合、全关和全开、禁用依赖与强制全归档链接。Win64 只交叉检查 PE、COFF、导出与导入。

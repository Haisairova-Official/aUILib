# P14 预览表单的读屏配置

本文保留 P14 的交互验收。下表为当时的体积，读屏版的 101,624 字节超过现行 100,000 字节上限；当前优化后的体积与复测见[稳定性验收](stability.md)。

在仓库根目录运行以下命令。普通版沿用 `profiles/tea-preview.json`。需要读屏时选择 [tea-accessible.json](../profiles/tea-accessible.json)，额外链接系统 GIO。两份可执行文件都可以单独复制到满足其系统依赖的机器。

```sh
sh examples/form/linux.sh build/tea-reader profiles/tea-accessible.json
build/tea-reader/example
```

按 Tab 在源目录、输出目录、选择源目录、选择输出目录和预览之间前进，Shift+Tab 反向移动。按钮聚焦时有深色轮廓，按空格或回车激活。在输入框按 F4 打开目录菜单，用上下键移动，回车确定，Esc 取消。路径可直接输入。目录读取失败时，焦点回到对应字段，读屏器可取得错误原因。修正后按回车重新预览。

## 实测与边界

本机 x86-64 的同批构建如下。字节数是已链接、已剥离的应用文件大小。窗口字节数只计算 Wayland 固定状态，不含 GLib、读屏桥、字体、像素缓冲和应用模型的动态内存。

| 配置 | 可执行文件 | 固定窗口状态 | 新增的直接依赖 |
|---|---:|---:|---|
| tea-preview | 76,808 B | 6,088 B | 无 |
| tea-accessible | 101,624 B | 6,088 B | libgio-2.0.so.0 |

普通版的静态库中没有 `atspi.o`、`atspiwait.o` 和 `semantics.o`，最终 ELF 不含 AT-SPI 接口标记。读屏版多 24,816 B。Linux x86-64、ARM64 和 RV64 的 [atspiwait](../include/aui_atspi.h) 入口全部使用汇编。后两者在 QEMU 下验证了真实私有总线连接、借用 GLib 上下文、描述符唤醒及关闭，完整 Orca 交互只在 x86-64 上运行。

[示例宿主](../examples/form/reader.h)将实际控件映射到 11 个稳定节点，包含输入框、按钮、进度、最新状态和菜单。窗口线程跨等待持有桥的私有 GMainContext，查询其描述符和超时交给 `aui_wait`，下一轮非阻塞派发。只有描述符数量超出剩余等待槽时才退回 20 ms 限时等待。无桌面总线时仍可操作表单。桥在初次布局尝试连接，连接失败或中途断开后，需要重启应用才能重新连接。

### 复测

需要 Xvfb、niri、XTest、xauth、D-Bus、AT-SPI 2 的总线服务、注册表及开发包，以及 Orca 51。使用系统安装的 Orca 时省略 `--prefix`。只测本机时省略 `--sysroots`。输出目录必须尚未创建。

```sh
python3 -B tests/atspi/form.py --xvfb "$XVFB" --prefix "$ORCA_USR" \
    --sysroots "$SYSROOTS" --output "$OUT"
```

脚本为测试创建私有 X 服务器、niri 合成器、临时 HOME、会话总线和辅助功能总线。所有表单输入都通过私有 XTest 键盘事件进入 niri，再由 Wayland 交给应用。测试读取 Orca 51.2 生成的合成前文本，并按进程号核验读屏器对真实表单发出的 Text、Action 和 Value 请求。进度通知范围设为全部应用。语音合成、扬声器和盲文硬件未参与验证。

- 通过 F4 菜单选择示例中文路径，核对 Orca 读出的“源目录 entry /示例/茶绘素材”。另核对两个选择按钮和预览按钮的名称。此处未操作外部系统文件选择器。
- 通过键盘输入不存在的相对目录，确认 Orca 播报“源目录。无法读取源目录，请重新选择 entry missing”。改为测试目录后再次回车，核对 100% 进度和成功状态，源文件保持原内容，输出目录保持为空。
- 键盘流程结束后，再直接调用真实表单的 AT-SPI 接口，验证焦点切换、中文和 emoji 文本替换、插入及删除。以 `summary.log`、`preview.log`、`wire.log`、`orca-debug.log` 保留证据。
- 预览表单没有密码框。[独立密码用例](../tests/atspi/check.py)通过同一汇编桥验证受保护字段不公布文本、字符数或选区，对直接读取和编辑请求也拒绝访问。结果保存在 `protected.log`。

调试跟踪会记录测试目录和编辑内容。只在无敏感数据的测试会话中使用 `--trace`。

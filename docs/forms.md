# 可选表单控件

六个独立的 v2 扩展均为手写汇编。库不分配历史区、数据行和排版缓存。完整演示选择 profiles/form.json；裁剪例见 profiles/form-lean.json。P7 的 interaction.json 和旧版默认行为保持原样。

| 选择项 | 函数 | 输入与生命周期 |
|---|---|---|
| field | aui_field | 调用方初始化 AuiEdit 和 AuiComposition。DISPLAY 生成上屏字符串，整段排版一次，LAYOUT、按下、拖动、选区与候选框共用同一批 AuiTextCell。文本改变后重新排版 |
| history | aui_history | 每个非密码框一份。用容量加一份已初始化的 AuiEdit 快照包围一次编辑。BEGIN 和 END 之间可包含完整的输入法批次，正文没变不消耗历史。撤销和重做恢复选区与横滚并推进版本 |
| softWrap | aui_soft_wrap | 输入已有字素格、断行机会和行高。保留字节边界，原地更新位置。复杂文字换行后的双向重排仍由排版引擎负责 |
| flex | aui_flex | 以实际像素提供最小、自然、伸展权重和四边边距。可换行。空间不够时保留上次结果，宿主应停止旧区域命中 |
| menu | aui_menu | 复用 popup 和 select，最多 64 项。打开时记录焦点，提交、Esc、失焦和点外部恢复。仅处理完整点击 |
| virtualList | aui_virtual_list | 指定连续起始 ID，或提供递增非零 ID 数组。只取 [first,last)，包括上下各两行。连续 ID 为常数时间，稀疏 ID 用二分查找 |

## 运行示例

```sh
sh examples/form/linux.sh
build/form/example
sh tests/input/lab/start --form --second
python3 tests/form/check.py --sysroots build/roots
python3 tests/interaction/matrix.py
python3 examples/android/package.py --form --sdk "$ANDROID_SDK_ROOT" --output build/mobile --key build/debug.jks
```

Linux 用 Pango 和 Cairo 排版绘制整段文本。F4 打开当前路径菜单，Tab 换框，Enter 开始预览。Android 的 androidlabel 通过 JNI 用系统字体绘制。点击路径打开原生编辑框。两个平台使用相同的 examples/form/form.c 应用逻辑。示例使用可编辑路径和内置示例目录，预览不读写文件。系统文件授权在 P10 单独处理。Linux 的窗口按钮按装饰协商结果显示。

Android 的 libaui.a 只含汇编。演示 APK 还含 C 应用宿主，与 P8 的全汇编演示分别标注。每条路径含结尾零字节最多 1,024 字节；日志保留最近 256 行。演示未启用密码历史。应用应主动清除敏感的历史内存。

## 2026-12-09 本地结果

| Linux 目标 | form 动态库 | form-lean 动态库 |
|---|---:|---:|
| x86-64 | 13,640 B | 10,496 B |
| AArch64 | 11,728 B | 8,968 B |
| RV64GC | 10,696 B | 8,192 B |

三架构 414 组动态和静态构建配对通过。共享表单的宿主状态从 56,656 B 减至 4,768 B，包含文本、历史和日志缓冲，未计系统窗口及字体。测试含 10 万行列表、2 万次稀疏 ID 滚动、1 万次撤销历史提交、1 万组换行、1.2 万组自适应布局和 2 万个菜单事件。六个旧配置各增加 0 B。

x86-64 的嵌套 niri 在 175% 下用 Rime 选词并取消第二框。API 35 的 16 KiB 页模拟器使用 Fcitx5 提交“你好”，触摸菜单选输出目录，再点击开始获得 100% 进度和日志。ARM64 和 RV64 Linux 用 QEMU，Android 采用 ARM64 翻译。Win64 仅交叉链接及部分指令测试。真机项仍待验。

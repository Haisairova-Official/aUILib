# P13 在 Rust、Python 和 C# 中运行同一表单

这三个示例和 [C、C++ 示例](p13-native.md) 都用 [form.json](../profiles/form.json)。两行各有一个输入框和一个浏览按钮。程序计算四个控件的矩形，再从十万行日志中求可见范围和预取范围。测试只调用布局和虚拟列表，不开窗口。所有语言都应输出同一行。

```text
2 10 20 212 32 230 20 80 32 10 60 212 32 230 60 80 32 10 1 11 3 9 -45
```

首个数是行数，随后每四个数表示一个矩形的 x、y、宽和高。最后六个数表示预取 10 行，范围为 [1, 11)，其中 [3, 9) 可见，第一条预取行的纵坐标为 −45。

## 复建和检查

在 Linux x86-64 的仓库根目录运行以下命令。需要 Rust、Python 3、Mono 的 mcs 和运行时，以及 nm、readelf 和 strip。若已有解包后的 SDK，跳过生成步骤。

```sh
sdk="$PWD/build/form SDK"
python3 tools/sdk.py --manifest profiles/form.json --output "$sdk"
python3 tests/sdk/languages/check.py "$sdk" --json build/form-languages.json
```

若使用本地解包的 Mono，追加 `--mono-prefix /path/to/mono/usr`。脚本通过 `--config` 传入同一包的 `etc/mono/config`，让 Mono 定位自己的 System.Native。系统安装的 Mono 使用默认配置。

[检查脚本](../tests/sdk/languages/check.py)先把 SDK 和三个示例复制到有空格的临时路径。构建完成后将应用移到别处，删除临时开发目录。应用从空目录启动，父进程传入空环境，不设 LD_LIBRARY_PATH、AUILIB_PATH、PYTHONPATH 或 MONO_PATH。检查脚本在输出后读取进程的 `/proc/PID/maps`，对比实际映射文件的绝对路径，再分别删除 Python 和 Mono 的私有库，要求它们以非零状态退出且没有表单输出。

## 随应用分发哪些文件

- [Rust](../tests/sdk/languages/form.rs) 随应用交付一个 ELF。编译 SDK 的 Rust 库时指定 `-L "native=$sdk/lib" -l static=aui`，生成 rlib，再用 `--extern auilib=libauilib.rlib` 编译应用。示例使用 `opt-level=z`、`panic=abort` 和链接时优化。剥离符号前确认只有 `aui_flex`、`aui_virtual_list` 两个公开的 aUILib 定义，动态段没有 libaui 依赖、RPATH 或 RUNPATH。Rust 标准库代码已计入 ELF，仍需目标系统的基本共享库。
- [Python](../tests/sdk/languages/form.py) 将 `form.py`、`libaui.so` 和 `auilib/{__init__.py,raw.py}` 放在同一应用目录中。执行 `python3 -I -S -B /path/to/form.py`。脚本用自身文件路径定位包并向 `raw.load` 传递库的绝对路径。主机须有兼容架构的 CPython 和 ctypes。
- [C#](../tests/sdk/languages/Form.cs) 用 `mcs -unsafe -optimize+ -out:Form.exe "$sdk/bindings/csharp/Aui.cs" Form.cs` 将绑定和示例编入同一程序集。将 `libaui.so` 放在 `Form.exe` 旁边，执行 `mono /path/to/Form.exe`。示例先检查文件是否存在，随后由 Mono 在程序集目录中解析 `DllImport("aui")`。这里验证的是 Mono，其他 .NET 宿主需另测。

## 本机成本

2026-12-09，Arch Linux x86-64。每种方式新启三个进程，从创建进程前计时到读完第一行输出，在进程等待标准输入时读取 `smaps_rollup` 的 Pss，分别取中位数。系统同时有构建任务，未清除页缓存。此数据用于估计完整示例的宿主开销，不能代表窗口首帧或汇编调用耗时。

| 示例 | 应用与绑定 B | 私有 so B | 合计 B | 输出耗时 ms | PSS KiB |
|---|---:|---:|---:|---:|---:|
| Rust 1.100.1 | 293,656 | 已嵌入 | 293,656 | 1.215 | 343 |
| CPython 3.14.10 | 33,052 | 13,640 | 46,692 | 71.055 | 8,564 |
| Mono 6.12.0.0 | 26,624 | 13,640 | 40,264 | 65.042 | 19,718 |

字节数按应用运行所需的未压缩文件求和，未计系统库、许可文件和外部语言运行时。Python 和 Mono 的 PSS 已包含各自的宿主。若用户没有对应运行时，它们还会产生额外的安装或打包成本。表内没有将这些条件视为零成本。

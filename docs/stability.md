# 稳定性验收 · 2026-12-11

本轮以 `f46932c` 为基线，补 Windows 本机运行、恢复 **100,000 字节**发布硬上限，并修正当前文档入口。P11–P15 的历史数据保留在各阶段记录中。

## 当前体积

均为未压缩文件，不含系统库、字体、SDK 和测试工具。Linux 使用 WSL Arch Linux 的 GCC 16.2.1、LLD 22.1.8；Windows 使用本机 MinGW-w64 GCC 11.4.0。

| x86-64 配置 | 字节数 | 计量范围 |
| --- | ---: | --- |
| Windows Material Studio | 72,192 | DLL 8,192 + EXE 64,000 |
| Windows 全核心、全部扩展、Win32 | 27,648 | DLL，不含应用 |
| Linux Material Studio，常规链接 | 82,944 | 库 13,728 + 程序 69,216 |
| Linux Material Studio，紧凑链接 | 78,112 | 库 12,992 + 程序 65,120 |
| Linux 全量，紧凑链接 | 99,848 | 38 个核心模块、18 个扩展、21 个公开适配器及其内部依赖 |
| Linux 目录预览 `tea-preview` | 75,616 | 单文件，含 C 宿主 |
| Linux 帧通知预览 `tea-frame` | 77,376 | 单文件，含 C 宿主 |
| Linux 读屏预览 `tea-accessible` | 98,832 | 单文件，含 C 宿主与读屏桥 |
| Linux Aulc `full` | 49,512 | 单文件，含计算模型 |

Linux 全量库在同一工具链下从 100,888 B 降到 99,848 B。只压缩 x86-64 AT-SPI 的等价指令并合并只读字符串，113 个公开定义及 11 个直接依赖均保持一致。ARM64、RV64 的预处理汇编未变。全量只剩 **152 字节余量**，后续仍需逐次检查，不能按此表推算其他工具链的结果。

表单 C 宿主加入 `-fno-asynchronous-unwind-tables`，不再生成异步回溯表。需要这类调试信息时应移除此选项，并重新检查最终文件体积。

## 发布检查

- 动态库无论常规还是紧凑链接，都不能超过 100,000 字节。`--budget` 可收紧限制，不能放宽。16 KiB 核心与 64 KiB 常用紧凑配置的较小门槛继续保留。
- Material Studio 按程序与随附库合计。库、清单、程序及测试输出先暂存，检查通过后再发布；超限或运行检查失败时保留原有发布文件。
- 表单、Aulc 和 Android APK 的最终文件也检查体积。Android 库、map 与 APK 均在校验通过后发布；本轮仅检查 Android 脚本语法，未重做 Android 构建或设备验收。
- 静态归档属于开发中间文件，默认不受发布文件限制，可用 `--budget` 单独检查。最终应用仍需计入它实际链接的代码。

预算回归在 Windows 和 Linux 通过，覆盖恰好 100,000 B、100,001 B、较小预算、超大参数、普通与紧凑链接，以及失败后的整组文件保留。另测将库增至 90,000 B 导致程序合计超限，确认旧库和旧程序都不被替换。

## 运行覆盖

[Windows 本机记录](windows-validation.md)覆盖实际发布 EXE 的中文路径启动、200% DPI、窗口缩放、最大化与还原、键盘切换、DWM Acrylic、捕获取消和资源回收。DWM API 接受 Acrylic，但本轮未重新做视觉取帧、跨显示器移动或 Snap 弹窗测试。

Windows 与 Linux 各运行 12 个现有 C 用例的静态、动态版本，共 48 次，结果一致。覆盖多行编辑、五档缩放、输入法事务撤销、100,000 次随机损伤帧、表单重放、输入框、布局、历史、菜单、换行及虚拟列表。这是平台无关控制器与扩展验收；P16 的 Windows 原生表单、输入法、拖放和无障碍后端仍待完成。

Linux 常规和紧凑 Material Studio 均完成绘制 smoke，常规配置完成核心回归。Aulc 计算模型通过，程序员模式完成 16,000 次往返检查。step 与 form SDK 完成打包、校验和、重定位及 C/C++ 消费者运行；step 静态与动态 ABI 各通过 12,401 个用例。

AT-SPI 使用私有总线核对优化前后：每版三轮文本、选区、角色、密码保护、按钮与事件断言通过，50 次开关后的描述符均为 9 → 9，断连可唤醒。服务端保留 `fatal-warnings`。本机 libatspi 2.60.6 的客户端会因尚未实现的 `Cache.GetItems` 发出警告，原版也如此；默认严格测试在两版均未通过。附加对照仅将第三方客户端改为 `fatal-criticals`，两版各留下三条相同的缓存警告，没有其他警告或错误。此结果不等于完整缓存兼容，Orca 本轮未重跑。

回退验收已提供显式 `--allow-missing-cache` 选项，并在最终版本通过。它保留警告输出，只接受精确的缺失缓存诊断；其他诊断或非零退出码仍失败，默认严格行为不变。准备 D-Bus、AT-SPI 服务、注册表和开发包后，可运行 `python3 tests/atspi/check.py --rounds 3 --allow-missing-cache`。

本轮也未重新认证七目标冻结矩阵、ARM64/RV64 真机、Hyprland 或 KDE。原有记录的适用范围不因这次本机测试扩大。

## 复跑

原生 Windows 准备 MinGW-w64 与 Python。

```powershell
python tests/windows/check.py --output build/windows-validation
python tests/budget.py --demo
```

Linux 准备 GCC、Python、LLD、pkg-config，以及 Wayland、X11、xkbcommon、Pango/Cairo、GIO 的开发文件。原生扩展测试不需要图形桌面。

```sh
python3 tests/native_extensions.py --output build/native-validation
python3 tests/budget.py --demo
python3 build.py all --smoke --output build/linux-validation
python3 build.py demo --compact --smoke --output build/linux-compact
sh examples/form/linux.sh build/preview profiles/tea-preview.json
sh examples/form/linux.sh build/frame profiles/tea-frame.json
sh examples/form/linux.sh build/reader profiles/tea-accessible.json
sh samples/Aulc/build.sh build/aulc full
```

全量配置由已有的全部模块清单与全部 Linux 适配器清单合并，不修改旧配方。

```sh
python3 - <<'PY'
import json
from pathlib import Path
root = Path('build/full-validation')
root.mkdir(parents=True, exist_ok=True)
cfg = json.loads(Path('profiles/all-extensions.json').read_text())
cfg['platforms'] = json.loads(Path('profiles/all-linux.json').read_text())['platforms']
(root / 'full.json').write_text(json.dumps(cfg))
PY
python3 build.py lib --compact --manifest build/full-validation/full.json --output build/full-validation/lib
```

自建应用可用 `python3 tools/budget.py app libaui.so` 检查随附文件总量。系统依赖仍需单独核对，100,000 字节表示应用文件大小，不代表内存占用或缺失系统包的安装成本。

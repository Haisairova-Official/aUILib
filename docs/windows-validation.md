# Windows 本机验收

2026-12-11，在 Windows build 26340.10147（26H2）、x86-64、200% 显示缩放下运行。工具链为 MinGW-w64 GCC 11.4.0 和 Python 3.11.6。

本次验证现有 Material Studio、汇编 Win32 背景适配器，以及平台无关的表单控制器和扩展。P16 计划中的 Windows 表单窗口、原生输入法、拖放和无障碍后端尚未完成；控制器测试通过不代表这些后端已实现。

| 文件 | 未压缩字节数 |
| --- | ---: |
| aui.dll，Material Studio 配置 | 8,192 |
| MaterialStudio.exe | 64,000 |
| 合计 | 72,192 |

合计低于 100,000 字节。系统 DLL、字体和测试程序不计入应用文件体积。DLL 实际导入 ADVAPI32、dwmapi 和 USER32，窗口宿主还使用系统 GDI 与 Shell API。

## 已运行的检查

- `build.py all --smoke --probe` 通过栅格、模糊、DPI、控件、UTF-8 编辑、输入法编辑事务、事件路由、布局和动画测试，随后执行实际演示程序的绘制与 DWM 探测。
- 直接复用现有 C 用例，分别链接静态库和 DLL，共 12 个用例、24 次运行，输出一致：`multiedit/form`、`damage/frames`，form 的 replay、field、flex、history、menu、softwrap、virtual，以及 form-lean 的 replay、field、flex。覆盖五档缩放与跨行输入法撤销、十万随机帧、万次历史提交和布局、十万行虚拟列表。另在 Linux 本机用 GCC 与 LLD 跑过同样 24 次，输出与 Windows 一致；这不是跨架构审计。
- 测试创建独立的 Win32 桌面，不切换用户当前桌面。将发布 EXE 和 DLL 复制到带中文与空格的临时目录，启动真实进程，找到它创建的窗口，再正常关闭并核对退出码。
- 以真实 192 DPI 创建窗口，画布和客户区均为 1760 × 1120。核对八向缩放与标题栏拖动命中、最大化、还原、最小化、关闭、双击标题栏，以及按钮拖离、失焦和丢失捕获后的取消操作。最大化后的 2880 × 1704 客户区匹配当前显示器工作区。
- 发送 144、120 和 192 DPI 的 `WM_DPICHANGED`，检查建议尺寸、DIB 大小与字体缓存。另做两轮各 42 次真实尺寸变化。第二轮结束的 GDI 对象数未继续增长。
- 直接调用发布 DLL 中的汇编适配器。其透明度与高对比度判断与独立 C 查询结果一致。DWM 接受 Acrylic，读回 `DWMWA_SYSTEMBACKDROP_TYPE` 为 3，关闭后为 1，再次打开成功。桌面模式缓冲符合预乘 Alpha，场景回退的缓冲完全不透明。
- 通过窗口过程发送 Tab 和空格切换桌面毛玻璃，检查状态变化。动画完成后计时器停止。非法画布尺寸和超出像素上限的请求保留原有 DIB。

隔离桌面没有参与当前显示器的视觉取帧，因此本次没有重新测量桌面模糊半径或观感。Windows 贴靠弹窗、实际跨显示器移动、远程桌面和高对比度设置切换也未覆盖。DPI 消息测试不等同于多显示器实测。

## 复跑

在原生 x86-64 Windows 环境准备 MinGW-w64 和 Python，从项目根目录运行。

```powershell
python tests/windows/check.py --output build/windows-validation
```

脚本重新构建发布配置和测试程序，把完整输出写入 `native.log`，在 `report.json` 中记录系统、工具链、文件大小、SHA-256、DWM 是否可用及键盘切换结果。`native_extensions` 记录上述 12 个用例；编译与运行日志另存于 `extensions/native.log`。当前系统关闭透明效果或不支持 Acrylic 时，日志会说明 DWM 测试跳过，桌面模式键盘切换也不执行。测试不改注册表或桌面设置。

只复跑平台无关扩展时，可在 Windows 或 Linux 运行 `python tests/native_extensions.py --output build/native-extensions`。使用本机 GCC，Linux 还需要 LLD；不启动图形窗口。

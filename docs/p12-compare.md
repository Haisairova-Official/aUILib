# P12 双路径预览对照

2026-12-09。在 Arch Linux x86-64 的私有 Xvfb 和 niri 175% 会话中，四个应用执行同一条只读路径。把两个含空格的中文相对目录名逐个粘贴到输入框，Tab 切换，按回车启动后台目录预览。逐项比对 80 个文件名和空输出目录，发送三次向上滚轮，保留滚动前后的窗口截图，再通过窗口管理器关闭。应用请求 680 × 560，niri 平铺为 341 × 425 逻辑像素。

aUILib 使用 [P11 的原始预览](https://github.com/Haisairova-Official/aUILib/blob/cfd9aaf255a41d725992dc97abbb3659814f8382/docs/release.md) 并打开跟踪。GTK 和 Qt 共用 C 目录读取夹具，各自用 GTask 和 QThread 在后台执行。Electron 使用沙箱渲染进程和主进程异步目录读取。三份独立对照程序保存在 tests/portability/compare，均未编入 aUILib。四者都具备目录选择、双输入、进度条、日志和最多 128 项的预览。测量走剪贴板路径，未驱动各系统选择器。日志控件、指示进度的粒度、装饰、渲染管线和输入框光标闪烁各自沿用宿主行为。完整的拖放、输入法和读屏功能不做横向排名。

## 分发

| 方案 | 应用本身 B | 本机另需获取的框架 | 已有条件 |
|---|---:|---|---|
| aUILib 静态嵌入 | 76,608 | 0 B | Wayland、xkbcommon、Pango、Cairo、GLib 等已存在 |
| GTK 4.24.2 | 12,432 | 0 B | 系统 GTK 4 和依赖已存在 |
| Qt Widgets 6.12.1 | 25,432 | 0 B | 系统 Qt 6 和 Wayland 插件已存在 |
| Electron 45.6.2 | 3,363 | 124,039,516 B 官方 ZIP | 运行目录解压后文件共 287,351,205 B，系统依赖另计 |

前三行是剥离符号的 ELF，最后一行只计应用的五个源码文件。Electron 使用[官方 Linux x64 预编译包](https://github.com/electron/electron/releases/expanded_assets/v45.6.2)，保留全部区域资源、默认示例包与许可证。未重新压缩、签名或裁剪。仅为该基准主机计量，不能假定其他机器已安装 GTK、Qt 或支持这些应用所需的 ABI。P12 的较旧 glibc 构建和干净镜像试跑单独计量。

## 同机运行样本

| 方案 | 映射中位数 ms | 五次范围 ms | 进程数 | PSS KiB | 空闲 5 秒 CPU 时钟增量 ms | 同期调度次数 |
|---|---:|---:|---:|---:|---:|---:|
| aUILib | 178.397 | 77.065–267.903 | 1 | 9,762 | 0 | 0 |
| GTK | 284.740 | 250.921–552.601 | 1 | 56,595 | 360 | 342 |
| Qt Widgets | 130.184 | 65.923–171.377 | 1 | 20,796 | 10 | 73 |
| Electron | 1148.579 | 854.067–1633.724 | 10 | 286,522 | 120 | 418 |

首次映射耗时从创建新进程前计至 niri 报告相应 PID 的窗口，约每 4 ms 查询一次，另含查询进程本身的开销。每款先预热一次，随后在五轮中轮换启动次序，取五次新进程的中位数。未清页缓存，系统同时在执行其他构建工作。这一时间不代表首帧上屏或可交互时间，不能与 P11 的首次 Wayland 提交时间混用。

空闲和 PSS 来自额外一轮完成 80 项预览和滚动的进程。滚动结束后等待约一秒，按 /proc 的每线程 children 递归收集当时仍存活的进程。用 smaps_rollup 的 Pss 求和，不含合成器、测试工具、外部服务和已经脱离该树的进程。空闲 CPU 为两端均存在的进程的用户、内核时钟增量，时钟粒度 10 ms。调度次数为两端均存在的线程的 schedstat 差值，未计中途消失的线程。GTK 有一个线程仅在单端出现。零增量只适用于此采样窗口。GTK 在私有总线找不到读屏服务，并跳过了一个 Vulkan 层。Electron 打印了 Wayland 下 Vulkan 兼容警告。所有应用均在同一私有桌面环境运行并正常退出。

## 复测

使用 GCC、G++ 16.2.1、LLD 23.1.5、GTK 4.10 以上开发头、Qt 6 Widgets、Qt Wayland、niri、Xvfb、xauth、XTest、grim、wl-clipboard、dbus-daemon 和 Python。Qt 客户端另加 -fPIC，匹配此处 Qt 的导出符号。准备好空目录并将 OUT 设为绝对路径。下面命令在 aUILib 根目录执行。要复现表中应用尺寸，请使用基准版本的 TeaGFX 预览。

```sh
sh examples/form/linux.sh "$OUT/tea" profiles/tea-preview.json
sh tests/portability/compare/build.sh "$OUT"
curl -fL https://github.com/electron/electron/releases/download/v45.6.2/electron-v45.6.2-linux-x64.zip -o "$OUT/electron.zip"
printf '%s  %s\n' 4beccc1630912fadb849df005f950a19c521d2f4bac5be0627e3c70d665d0203 "$OUT/electron.zip" | sha256sum -c - && unzip -q "$OUT/electron.zip" -d "$OUT/electron"
python3 -B tests/portability/compare/measure.py --aui "$OUT/tea/example" --build "$OUT" --electron "$OUT/electron" --xvfb "$(command -v Xvfb)" --output "$OUT/results"
```

如无需测 Electron，可省略下载、解压和 --electron 参数。结果目录必须尚不存在。summary.json 保留各次耗时、可执行文件哈希和测量结果，工作流子目录还保留两张截图、进程计数和日志。没有将第三方框架二进制打包入库。

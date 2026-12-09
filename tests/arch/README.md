# 跨架构调用测试

在 Linux x86-64 的 aUILib 源码根目录执行。需要 GCC、本机 glibc 开发及静态库、Clang、LLD、llvm-ar、llvm-nm、llvm-readelf、QEMU 用户态的 qemu-aarch64 和 qemu-riscv64。已验证 LLVM 23.1.5 与 QEMU 11.1.4。

## 准备 sysroot

已有可用的交叉运行环境时，直接把下方的 build/sysroots 换成公共父目录。该目录下应有 aarch64-linux-gnu、riscv64-linux-gnu 两个目标，各自包含 /lib 下的动态加载器、glibc、C 头文件、crt 对象、静态 libc 和 libgcc。

也可运行以下命令准备一份隔离的测试环境。脚本通过 curl 下载 Debian 13 的 arm64 和 riscv64 软件包，按 packages.json 验证 SHA-256，再用 dpkg-deb 解压到新目录。无需 root，不运行安装脚本。不会将运行库打包进 aUILib。

```sh
python3 tests/arch/sysroots.py build/sysroots
```

包版本取自 2026-11-21 的 trixie 索引。软件仓库移除旧包后，可从 Debian 归档获取 packages.json 中的同名文件，用 `--packages /path/to/debs` 指定离线目录，或自行提供其他兼容的 sysroot。

## 运行

```sh
python3 tests/arch_step.py --sysroots build/sysroots
```

也可设置环境变量 AUI_SYSROOTS。此测试不自动下载任何文件。测试使用 build.py 和 profiles/step.json 构建 .a 及 .so，检查 ELF 机器类型、归档成员、全局导出和动态依赖。每个目标独立编译两个 C 测试客户端。静态客户端直接链接归档。动态客户端只在运行时以绝对路径执行 dlopen、dlsym 和 dlclose。

每次执行 7⁴ 组边界组合和 10,000 组固定种子的伪随机输入，检查饱和运算、返回值和相邻内存哨兵。C 客户端独立于发布库。ARM64 与 RV64 通过各自的用户态模拟器和目标系统动态加载器运行，真机验收另计。

## 完整核心

选一个新目录，加入目标架构的 C++ 与 Python 客户端。测试动态库时使用目标系统自身的 glibc、libffi、Python 和 C++ 标准库。以上文件仅用于测试。

```sh
python3 tests/arch/sysroots.py build/sysroots-core --clients
python3 tests/arch_core.py --sysroots build/sysroots-core
python3 tests/arch_modules.py
```

arch_core.py 比较所有架构的原始控件和像素数据，以及编辑和路由的原始轨迹。汇编调用探针会在实际调用之前注入寄存器哨兵，并故意调用一个会破坏寄存器的测试函数作负对照。单模块验证使用三种架构共 114 种配置。

在目标设备上运行 `python3 tests/arch_core.py --native` 可只测试本机。请同时记录设备型号、uname -m、CPU 信息、系统和工具链版本。本机模式不作跨架构比较，模拟环境的本机模式也不能证明真机性能。

## P8 Wayland

```sh
python3 tests/arch/sysroots.py build/roots --wayland
python3 tests/input/arch.py --sysroots build/roots --matrix
python3 tests/input/arch.py --sysroots build/roots --combined
```

此选项补齐目标端的 Wayland、键盘、Pango 和字体依赖。主机工具和隔离桌面要求见 tests/input/lab/README.md。核心测试仍可使用较小的默认 sysroot。

## P10 系统服务

```sh
python3 tests/arch/sysroots.py build/roots10 --wayland --portal
python3 tests/portal/check.py --sysroots build/roots10 --xvfb /path/to/Xvfb
python3 tests/atspi/check.py --sysroots build/roots10
```

--portal 只为测试目标增加 libsystemd.so.0 和 libcap.so.2。若 QEMU 用户态在查询 SO_PEERGROUPS 时反复报 ERANGE 且没有更新长度，可在上述 portal 检查中加 --qemu-peer-fallback。此选项只在受测的 QEMU 客户端预载一个测试桩，让该可选查询返回 ENOPROTOOPT。未选此选项时不使用测试桩，产物和宿主端库不链接该文件。

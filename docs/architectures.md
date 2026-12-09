# 选择 Linux CPU 架构

在源码根目录下运行。以下命令只编入 `aui_step`，分别生成三个独立目录。x86-64 默认用 GCC，交叉构建优先用目标前缀的 GCC，找不到则用 Clang、LLD 和 LLVM 工具。可用 CC、AR、NM、SIZE 指定工具可执行文件。

```sh
for triple in x86_64-linux-gnu aarch64-linux-gnu riscv64-linux-gnu
do
    python3 build.py lib --compact --manifest profiles/step.json \
        --target-triple "$triple" --output "build/step/$triple"
    python3 build.py static --manifest profiles/step.json \
        --target-triple "$triple" --output "build/step/$triple"
done
```

同一份 JSON 只描述应用要用的功能。默认按本机构建。Linux ARM64 采用小端 ARMv8-A，RISC-V 采用小端 RV64GC、LP64D，不需要 V 扩展。传入 `--sysroot <目录>` 时编译器和链接器使用指定目录。测试端运行时的 libc 独立于核心库。不同目标必须使用不同输出目录，构建器在编译前检查目录标记，并核对每个对象的真实架构。未移植模块在生成头文件之前失败，错误包含依赖路径。交叉构建只支持 lib 和 static，测试程序另由目标设备或 QEMU 运行。

x86-64 源文件保留在原目录，其余目标从 `src/arch/<cpu>/` 下选择对应源文件。不会自动回退到其他架构。动态库输出同名 .map 链接映射，静态库可用 `llvm-ar t` 查看成员。每份库旁的 .json 记录目标、已选模块、对象贡献、固定内存和依赖。链接映射及诊断报告无需随应用分发。

使用自己的 Makefile 时，生成指定架构的输入清单，路径相对于 src。编译命令也要使用同一个目标和 ABI。

```sh
python3 tools/manifest.py --target-triple riscv64-linux-gnu profiles/step.json \
    build/step/auimanifest.inc --make build/step/selection.mk
```

## 验证

按[隔离运行环境说明](../tests/arch/README.md)准备交叉 sysroot。以下命令在 x86-64 Linux 运行。体积对照固定 GCC、GNU as 和 LLD 版本，版本不符时测试会明确拒绝认证。

```sh
python3 tests/arch_baseline.py
python3 tests/selection_graph.py
python3 tests/arch_output.py
python3 tests/arch_audit.py
python3 tests/arch_step.py --sysroots build/sysroots
python3 tests/input_build.py --require-all
python3 tests/asm_only.py
```

`arch_step.py` 分别使用静态库和运行时动态加载器。每次运行测试 12,401 组边界及随机输入，三个目标共 74,406 组。QEMU 的结果只证明用户态功能，不能据此声称已在目标设备或移动系统上运行。

## P6 核心构建结果

将上方构建命令加上 `--full`，可得到全部 38 个核心模块，含 43 个公开导出。三者均不依赖外部动态库。x86-64 用 GCC 16.2.1，其他架构用 Clang 23.1.5，紧凑构建均用 LLD 23.1.5。三者的 ABI、静态裁剪、控件轨迹和逐像素比较已经通过，另外两种 CPU 的真机验证保留待验。完整操作见[测试说明](../tests/arch/README.md)。

| Linux 目标 | 紧凑动态库 | C、C++、Python | Rust、LuaJIT、Java、C# |
|---|---:|---|---|
| x86_64-linux-gnu | 15,000 B | 本机通过 | 本机通过 |
| aarch64-linux-gnu | 11,968 B | QEMU 通过 | 四项均未验证 |
| riscv64-linux-gnu | 11,080 B | QEMU 通过 | 四项均未验证 |

每个目标的示例结果为 `e46c560f`。不同架构的文件大小不代表其运行速度。完整桌面输入还需要单独移植平台适配器。

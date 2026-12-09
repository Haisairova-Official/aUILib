# P13 从清单生成 Linux SDK

在仓库根目录执行。输出目录可以不存在或为空。命令只在指定目录生成文件，不需要全局安装 aUILib。

```sh
python3 tools/sdk.py --manifest profiles/form.json --output "build/form SDK" --jobs 4
(cd "build/form SDK" && sha256sum -c SHA256SUMS)
python3 tools/sdk.py --manifest samples/Aulc/auimanifest.json --output build/calc-sdk
```

- [C 与 C++](p13-native.md) 可选 CMake 的 aUILib::aui 或 pkg-config 的 auilib。两者都指定静态归档。--no-cmake 和 --no-pkg-config 可以分别省略接入文件。
- [Rust、Python 与 C#](p13-languages.md) 使用相同的表单布局和十万行列表数据。Rust 静态链接。Python 与 C# 只随应用带对应绑定和私有共享库，解释器或托管运行时单列。
- SDK 还提供目标头文件、包内原始清单、生成的 auimanifest.inc、链接参数、校验值和 LICENSE。发布时静态应用只取最终的可执行文件。打包 SDK 的字节不能算到用户端的 UI 成本。
- 默认编译当前 Linux 架构。交叉构建用 --target-triple aarch64-linux-gnu 或 riscv64-linux-gnu 并传入 --sysroot。测试过这两个目标的 form-linux 包生成，五语言运行测试使用 x86-64。

## 如何解释增量

selection.json 的 requested 保留显式请求顺序，reasons 记录首条依赖路径。例如 Aulc 声明 wlrepeat 后，构建器补入 wlkeyboard 和 wlwindow。static_link 是可以在 SDK 根目录传给链接器的参数数组。bytes 为整个配置的实测值，needed 来自共享库的动态段。

increments 依次重建每个请求的累积配置，给出归档、紧凑共享库和每个窗口固定状态的字节差。第一项包含文件头等初始成本，共用依赖计给最先引入它的请求，改变顺序可改变分摊。--no-deltas 可跳过中间构建。最终程序还受实际调用、节回收、对齐和宿主影响，应另看链接后的文件。

本机 Aulc 清单得到静态归档 47,370 B、紧凑共享库 27,624 B、每个窗口固定状态 4,560 B。按 static_link 数组重新链接 Aulc 为 39,504 B，无 libaui.so 动态导入。

## 验收

```sh
python3 -B tests/sdk/package.py --all-hosts
python3 -B tests/sdk/optout.py --output build/optout
```

第一条复建两次并校验全部文件，在空目录解包后运行五种语言的消费者。另用 Aulc 验证关闭两种接入文件仍可静态链接。使用解包的 Mono 时可加 --mono-prefix 指向其 usr 目录。仅检查 SDK 本身时可省略 --all-hosts。

第二条在同一输出目录先开启再关闭功能，用干净构建核对归档、共享库、生成的清单、报告、符号、依赖和固定窗口状态。已有共享依赖由仍需要它的功能保留。例如在只开窗的配置中关闭拖放可省 1,384 B 状态，在已有剪贴板的 form-linux 中只省 64 B。

# P12 真合成器兼容记录

P12 冻结的程序在下面两种组合上**有条件可用**。两边都能显示中文、提交一次“你好”、拖入目录并关闭。连接输入法后，空的输入法响应会反复出现，异步粘贴收到空结果。涉及粘贴的工作流在修复和复测前不能算通过。

| 客户端运行根 | Arch 主机上的隔离合成器与输入法 | 单次采样中 650 ms 内的空响应数 | 粘贴“路径/🙂” |
|---|---|---:|---|
| Debian 12.15 | GNOME Shell 51.2、Mutter Devkit 51.2、IBus 1.5.35、ibus-rime 1.6.1 | 193 | 空 |
| Debian 13.8 | KWin 6.8.4 虚拟输出、Fcitx5 shorin 5.1.22.r5.g4146a2a7、fcitx5-rime 5.1.17 | 1,363 | 空 |

两次运行的 x86-64 ELF 均为 78,152 字节，SHA-256 为 `eb807bbb2dee045d24c388d32ae20f8282e523fc342072bd57c389ec35447249`。客户端挂入 Noto Sans CJK、只读测试目录和私有 Wayland 套接字，无网络或桌面总线。上表只覆盖[客户端运行根](p12-roots.md)与对应合成器组合。没有启动 Debian 完整登录会话、Plasma Shell 或在线 Portal 服务。独立的 [niri 验收](p12.md)另有记录。

两份原始跟踪均有以下事件。空响应计数只作故障复现参考，受调度影响。按 F4、回车后仍可手填，拖放时 URI 解码得到带空格的中文源目录。客户端正常退出，源文件和空输出目录保持原样。测试直接检查完整绝对路径，摘录中省略私有测试目录前缀。

```text
IME id=1 commit=[你好] preedit=[]
KEY id=2 state=1 sym=ffc1
KEY id=3 state=1 sym=ff0d
KEY id=2 state=1 sym=62
IME id=2 commit=[] preedit=[]
DROP id=1 x=80 y=98 […/茶绘 素材]
PASTE id=2 []
FINAL 1=[…/茶绘 素材] 2=[]
```

## 复测

在 aUILib 根目录执行。使用[镜像复建](p12-roots.md)生成的 ROOTS，XVFB 指向 Xvfb 可执行文件。OUT 选用短的绝对路径，各次测试子目录需要尚未创建。测试工具需 Python、Pillow、cc、Wayland 与 xkbcommon 开发文件、wayland-info、bubblewrap、xauth、D-Bus 及 Rime 简体拼音词库。宿主使用软件渲染。

GNOME 需要 ImageMagick、XTest、PipeWire、WirePlumber 及与 GNOME 51 匹配的 Arch 系统依赖。此次主机已有 GJS 1.90.2、PipeWire 1.6.12 和 WirePlumber 0.5.19。将[清单](../tests/portability/desktop-gnome.sha256)列出的 Arch 包放在 PKGS，使用空目录 PREFIX。仅在测试进程的挂载命名空间中叠加这些文件。KWin 使用自身的虚拟输入协议和 Spectacle 6.8.4 取帧。

```sh
set -eu
lock="$PWD/tests/portability/desktop-gnome.sha256"
(cd "$PKGS" && sha256sum -c "$lock")
mkdir -p "$PREFIX"
while read -r hash file; do
    bsdtar -C "$PREFIX" -xf "$PKGS/$file" usr
done < "$lock"

for desktop in gnome plasma; do
    python3 -B tests/portability/desktop.py "$desktop" \
        --root "$ROOTS/$desktop" --program "$ROOTS/build/example" \
        --fonts "$ROOTS/fonts" --xvfb "$XVFB" --gnome-prefix "$PREFIX" \
        --out "$OUT/$desktop"
done
```

默认执行兼容性采样，已知的空粘贴与反馈循环保留在 `result.json`。另存 `client.log`、初始窗口、候选、手填、拖放来源和最终帧。回归验收时为每个命令加 `--strict`，要求粘贴内容和最终字段均正确，且 650 ms 空闲期最多一次空响应。测试驱动和作为拖放来源的 C 测试程序均不链接到被分发的应用。

## P14 回归结果

使用 profiles/tea-shaped.json 重建 Debian 12 兼容应用，在上述两个组合中加 --strict 复跑。两次使用相同的 79,160 B ELF。GNOME 和 KWin 均只提交一次“你好”，能在缺 Portal 时手填路径、拖入中文目录、粘贴“路径/🙂”并正常关闭。两边空闲 650 ms 内都没有收到空响应。原因是表单将空的预编辑确认当成编辑，增加版本号并再次发送上下文。现在无变更的确认不再触发写回和重绘。这里的修复不解决 P12 基线本身缺少中文字体的问题。

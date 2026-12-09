# P12 单文件分发的客户端镜像

从同一份 x86-64 ELF 启动程序。构建根使用 Debian 12.15 的 glibc 2.36 和 GCC 12 启动对象，编译应用的 Clang 与 LLD 为 23.1.5。程序本身引用的最高 GLIBC 符号版本为 2.34，最低实测环境为 2.36。运行根不含开发头文件、SDK 或全局 aUILib。P11 的原始构建参数和发布基线保持不变。

## 覆盖范围

测试将客户端可访问的运行库、字体、键盘和区域数据隔离。合成器、输入法、事件注入、截图与测试进程位于客户端根以外。客户端运行根只包含所选桌面包清单中的运行时子集，不能作为整套系统启动。GNOME、Plasma 和 niri 名称指预装基线，实际合成器需看相应的交互运行记录。不能据此推断所有官方安装镜像、主题插件或桌面服务的表现。

| 客户端基线 | 预装清单 | 实际装入客户端根 | 本次载入库数 | 缺少强制库的包下载 | 额外安装完整中文字体包时的单包下载 |
|---|---|---|---:|---:|---:|
| Debian 12.15 GNOME | [875 包](../tests/portability/roots-gnome.txt)，GNOME Shell 43.9 | 51 个运行包，含 DejaVu | 41 | 0 B | 56,547,048 B |
| Debian 13.8 Plasma | [944 包](../tests/portability/roots-plasma.txt)，Plasma 6.3.6 | 47 个运行包，含 DejaVu | 40 | 0 B | 56,674,044 B |
| Arch 精简 niri | [175 包](../tests/portability/roots-niri.txt)，niri-shorin-fork-git 26.04 | 从 32 个包提取的客户端文件，含 Liberation | 40 | 0 B | 197,917,504 B |

库数包括直接和传递依赖，来自各根内部的动态加载器，不含解释器、可选 dlopen 和独立系统进程。应用为 78,152 B，直接依赖 8 项，除 ELF 以外随附应用文件 0 B。SHA-256 为 `eb807bbb2dee045d24c388d32ae20f8282e523fc342072bd57c389ec35447249`。提取运行根的开发机下载量与用户额外下载量分开计算。

**中文显示有条件。** 三种最小预装清单都未含 Noto CJK。无中文字体时只验证启动和输入数据，不能保证汉字可读。另一次测试将 19,484,784 B 的 NotoSansCJK-Regular.ttc 只读挂载至 /usr/share/fonts/aui-cjk。两个 Debian 发行包和本机 Arch 字体文件的 SHA-256 均为 `b76b0433203017ca80401b2ee0dd69350349871c4b19d504c34dbdd80541690a`。上表最后一列取自各发行版压缩包元数据，不包括推荐包，且不是随应用分发的体积。已有相应字体和输入服务的中文桌面无需再装这份字体。另见[输入法与词库的安装成本估算](p12-ime.md)。桌面服务的配置与启用条件单独说明。

## 包来源及可复建边界

[锁定清单](../tests/portability/roots-lock.json)记录客户端的包名、文件、压缩字节、哈希和 Arch 文件树校验值。运行时脚本拒绝版本漂移，不通过包管理器安装或执行维护脚本。

- Debian 取 main/binary-amd64/Packages.xz。bookworm 使用 2026-07-11 的 InRelease，trixie 使用 2026-11-21 的 InRelease。分别以 Debian 12 和 13 的发行归档密钥验证各自的签名及索引哈希。上游滚动更新导致旧文件移除时，需传入保存的 .deb 包缓存。
- GNOME 从 task-gnome-desktop 与 libpam-systemd 开始。Plasma 从 task-kde-desktop、kwin-wayland、libpam-systemd 开始。递归使用 Depends 和 Pre-Depends，不安装 Recommends。备选项优先已选包，其次依次查找可用包及虚拟提供者。该清单用于证明预装成员关系，并不替代 apt 的完整系统依赖求解。实际解包采用 Wayland、xkbcommon、Pango/Cairo、GLib、系统库、键盘数据和 DejaVu 的运行时闭包，每个成员必须同时出现在相应桌面预装清单中。
- Arch 使用 2026-12-09 的本机 pacman 数据库，取 pactree -ul niri-shorin-fork-git 的必需依赖和显式的 ttf-liberation，解析成实际包名与版本。仅复制载入的 so、加载器、fontconfig 默认规则、区域、字体和键盘数据。复建需要相同 Arch 快照或保留这些文件的只读副本。直接使用另一台滚动更新的 Arch 可能因校验不符而失败。

## 复跑

需要 Python、dpkg-deb、curl、Clang、LLD、bubblewrap 与项目本机汇编工具。在仓库根目录执行下列命令。ROOTS 指向一个新目录，ARCH_ROOT 指向锁定的 Arch 快照根，CACHE 指向只用作下载缓存的目录。

```sh
python3 tests/portability/roots.py "$ROOTS" --cache "$CACHE" --arch-source "$ARCH_ROOT"
sh tests/portability/roots-build.sh "$ROOTS/sysroot" "$ROOTS/build"
python3 tests/portability/check.py --roots "$ROOTS" --loader-only --output "$OUT"
```

不具备相应 Arch 快照时，省略 --arch-source，最后一步分别加 --only gnome 和 --only plasma。首次缓存完成后可给 roots.py 加 --offline，用另一个空目录复建。已复查新旧运行根的挂载内容，兼容 ELF 逐字节一致，三套加载器的依赖核查和强制库缺失反例都通过。

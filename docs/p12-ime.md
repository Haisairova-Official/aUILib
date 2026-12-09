# P12 中文输入组件的额外下载量

[三种预装基线](p12-roots.md)都能加载兼容 ELF，但都没有完整的 Rime 简体拼音方案。下表估算用户希望新增这种系统输入服务时需要下载的包。已有可用中文输入法的桌面无需为 aUILib 另装 Rime，已有能显示中文的字体也无需再装 Noto。

| 基线和方案 | 缺少的包数 | 输入法及必要依赖 B | 其中 Rime 方案与数据 B | 另选完整 Noto CJK 包 B | 两者合计 B |
|---|---:|---:|---:|---:|---:|
| [Debian 12 GNOME](../tests/portability/ime-gnome.txt)，IBus Rime | 19 | 19,462,280 | 5,528,136 | 56,547,048 | 76,009,328 |
| [Debian 13 Plasma](../tests/portability/ime-plasma.txt)，Fcitx5 Rime | 29 | 18,480,676 | 6,179,100 | 56,674,044 | 75,154,720 |
| [Arch niri](../tests/portability/ime-niri.txt)，Fcitx5 Rime | 29 | 51,088,663 | 24,693,517 | 197,917,504 | 249,006,167 |

单位为包索引中的压缩字节，假设无本地缓存。方案数据已包括在输入法总计中，按 librime-data 和 rime- 开头的包汇总。Arch 的 librime-data 还拉入注音、仓颉、地球拼音等多个方案，故其数据成本更高。三组都显式加入 pinyin_simp。合计没有计入应用本身或独立下载额外字体之外的系统更新。

## 估算方法

- Debian 以 [锁定的两个 Packages.xz 索引](../tests/portability/roots-lock.json)为准。GNOME 选择 ibus-rime 和 rime-data-pinyin-simp。Plasma 选择 fcitx5、fcitx5-rime 和 rime-data-pinyin-simp。沿用预装基线的 Depends 与 Pre-Depends 解析方式。优先复用已选的备选包，再按顺序选可用包或虚拟提供者。扣除已预装的包，按包名去重并合计 Size。
- Arch 采用 2026-12-09 本机 pacman 的 core 和 extra 同步索引，选择 fcitx5、fcitx5-rime 和 rime-pinyin-simp，递归处理必需依赖与提供者。以 niri 基线已具备的包为起点，扣除后合计 CSIZE。core.db 的 SHA-256 为 `e15eec8f84a68c0d223a64e64492b0746b1b1ec38576c35f8693f7cf69c555fd`，extra.db 为 `b9506b97ebdd434f7e086d253fcffa47a461698a7d95be6724b74a56840d0f00`。
- 只读取现有包索引，不安装输入法或下载词库。估算排除推荐包、安装器、版本升级、词库构建产物及其他应用的 GTK 和 Qt 输入插件。实际包管理器的替代包、版本约束和地区默认值可能改变结果。此处仅估算系统软件成本，实际输入测试使用测试会话提供的输入法服务。

各清单按包记录版本、压缩字节数、SHA-256 和存档文件名。在仓库根目录复查总数和数据子集可运行

```sh
for file in tests/portability/ime-*.txt; do
    awk '!/^#/ { n++; all += $3; if ($1 ~ /^rime-/ || $1 == "librime-data") data += $3 }
         END { print FILENAME, n, all, data }' "$file"
done
```

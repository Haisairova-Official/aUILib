# P15 Wayland 帧通知和局部损伤

在清单的 `platforms` 中选择 `wlframe` 会自动带入 `wlwindow`。接口见 [aui_frame.h](../include/aui_frame.h)，示例清单见 [tea-frame.json](../profiles/tea-frame.json)。[双缓冲损伤历史](p15-damage.md)可以独立选用。

## 三个不同的时刻

| 时刻 | 含义 | 应用处理 |
| --- | --- | --- |
| `aui_window_begin` 返回 1 | 已取得可写缓冲 | 用 `aui_window_slot` 取得编号 0 或 1，再修补该槽 |
| `AUI_WIN_FRAME`，值 21 | 合成器通知可以安排下一帧 | 清除等待回调的标志，有变更时再尝试 begin |
| `AUI_WIN_READY`，值 9 | 两个槽都被占用、begin 返回 0 后，至少一个槽被释放 | 重试之前因缺少缓冲而延迟的绘制 |

一次回调不保证缓冲已释放。收到 READY 也不能据此推断合成器已经发出新帧通知。两个槽都空闲时交替选用，只有一个可写时使用该槽。`aui_window_slot` 在成功 begin 到 present 之间有效，其他时候返回 `-1`。

第一次绘制无需等待 FRAME。取得缓冲并绘制后，调用 `aui_window_frame(window, change)`，再调用 `aui_window_present(window)`。前者成功返回 1，每次只请求一次回调。应用可在等待期间合并更多变更。收到 FRAME 后如果没有变更，不再请求帧，继续等待输入。窗口被遮挡时合成器可以推迟回调。事件的 `code` 是合成器给出的 32 位毫秒值，允许回绕，不应当作绝对时间。

传给 `aui_window_frame` 的 `change` 是相邻两次提交之间的可见变化，以缓冲像素为单位。修补复用的旧槽还可能需要绘制此前积累的变化。传入更大的修补矩形也安全，但会多报损伤。首次绘制、尺寸变化或内容失效时，传 `NULL` 表示整窗损伤，并完整重绘失效的槽。

- 矩形必须宽高为正，完全位于当前缓冲内。没有可写槽、矩形无效、已有未完成请求或通知尚未取出时返回 0。请求失败不会放弃当前缓冲。可以修正后重试，或直接 present 走整窗损伤路径。
- 合成器支持 `wl_compositor` v4 或更高时，客户端绑定 v4，使用 `wl_surface.damage_buffer` 原样传递局部像素矩形。在旧版协议上绑定 v1 并用逻辑窗口尺寸提交整窗损伤。未请求回调的普通 present 保持整窗损伤。
- 一次请求只产生一条 FRAME。队列饱和时保留完成时间，在 RESET 之前补发被丢弃的通知。销毁窗口时释放未完成的回调代理，不等下一帧。

## 私有合成器回归

```sh
python3 tests/frame/check.py
python3 tests/frame/check.py --sysroots /path/to/linux-sysroots
```

需要 Wayland 客户端和服务端开发文件、wayland-protocols、wayland-scanner、编译器与 LLVM 工具。第二条命令在 x86-64 主机增加 ARM64 和 RV64 的 Clang 交叉构建和 QEMU 用户态执行。带输入模块的用例还需要目标系统的 xkbcommon。

[测试](../tests/frame/check.py)使用私有 socketpair 连接真实 libwayland 客户端和测试服务端。服务端提供 96 × 64 逻辑窗口、150% 缩放和 144 × 96 缓冲，校验右下角的 34 × 22 像素损伤未被误当成逻辑坐标。脚本分别延迟回调和释放，核对槽顺序 `0, 1, 1, 0, 1, 0`。它还测试重复请求、整数溢出、时间戳回绕、队列满之前和之后的回调，以及关闭时仍有在途回调的情况。静态测试用链接器跟踪本地代理销毁次数。

| Linux 架构 | 仅 wlwindow 和 raster | 启用 wlframe 后 | 共享库增量 | 每窗口增量 |
| --- | ---: | ---: | ---: | ---: |
| x86-64 本机 | 17,584 B | 18,480 B | 896 B | 8 B |
| ARM64 QEMU | 16,208 B | 17,040 B | 832 B | 8 B |
| RV64 QEMU | 15,632 B | 16,352 B | 720 B | 8 B |

以上为 [window.json](../profiles/window.json) 在相同工具链下的 `lib --compact` 文件大小。每窗新增一个代理指针，其他标志与时间使用两个槽中原有的对齐空隙。动态依赖仍为 libwayland-client 和 libc。各架构都跑了静态库与共享库的两档合成器版本，以及启用 `wlrepeat` 和 `wlime` 后的等待与事件清理路径，共 15 组通过。ARM64 和 RV64 的真机结果待验。

关闭模块时，沿用 P14 清单复建了三架构的 `window`、`tea-shaped` 和 x86-64 的 `all-linux`。七组静态库与共享库共 14 个文件均与变更前逐字节一致。旧 `all-linux` 清单含 x86-64 的 X11 适配器，未将它计入另两种架构。

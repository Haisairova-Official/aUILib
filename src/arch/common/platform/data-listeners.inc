/* LP64 Wayland data-device v1..3. Only the selected MIME types and
 * callbacks enter the object. The listener data belongs to each proxy. */
.section .rodata
.Lutf: .asciz "text/plain;charset=utf-8"
.Lplain: .asciz "text/plain"
#ifdef AUI_PLATFORM_WLDND
.Luri: .asciz "text/uri-list"
#endif
.section .data.rel.ro,"aw"
.balign 8
.Ldevice:
    .quad .Loffer
#ifdef AUI_PLATFORM_WLDND
    .quad aui_drag_enter,aui_drag_leave,aui_drag_motion,aui_drag_drop
#else
    .quad .LignoreEnter,.Lnoop,.Lnoop,.Lnoop
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    .quad aui_clip_selection
#else
    .quad .LignoreSelection
#endif
.LofferListener:
    .quad .Lmime
#ifdef AUI_PLATFORM_WLDND
    .quad .Lactions,.Laction
#else
    .quad .Lnoop,.Lnoop
#endif
.LsourceListener:
    .quad .Lnoop,.Lsend,.Lcancel
#ifdef AUI_PLATFORM_WLDND
    .quad aui_drag_performed,aui_drag_finished,aui_drag_action
#else
    .quad .Lnoop,.Lnoop,.Lnoop
#endif
.text

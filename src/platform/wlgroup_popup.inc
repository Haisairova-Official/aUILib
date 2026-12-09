/* xdg-shell v1. Kept outside wlwindow so group-only builds omit this table. */
.section .data.rel.ro,"aw"
.balign 8
.globl aui_group_positioner, aui_group_popup
.hidden aui_group_positioner, aui_group_popup
aui_group_positioner:
    .quad .Lpositioner_name
    .long 1, 7
    .quad .Lpositioner_requests
    .long 0, 0
    .quad 0
.Lpositioner_requests:
    .quad .Ldestroy_name, .Lempty, 0
    .quad .Lset_size, .Lii, .Lscalar
    .quad .Lset_rect, .Liiii, .Lscalar
    .quad .Lset_anchor, .Lu, .Lscalar
    .quad .Lset_gravity, .Lu, .Lscalar
    .quad .Lset_constraint, .Lu, .Lscalar
    .quad .Lset_offset, .Lii, .Lscalar
aui_group_popup:
    .quad .Lpopup_name
    .long 1, 2
    .quad .Lpopup_requests
    .long 2, 0
    .quad .Lpopup_events
.Lpopup_requests:
    .quad .Ldestroy_name, .Lempty, 0
    .quad .Lgrab, .Lou, .Lseat_type
.Lpopup_events:
    .quad .Lconfigure_name, .Liiii, .Lscalar
    .quad .Ldone_name, .Lempty, 0
.Lseat_type: .quad wl_seat_interface
.Lscalar: .quad 0, 0, 0, 0
.Lpopup_listener: .quad .Lpopup_configure, .Lpopup_done
.section .rodata
.Lpositioner_name: .asciz "xdg_positioner"
.Lpopup_name: .asciz "xdg_popup"
.Ldestroy_name: .asciz "destroy"
.Lset_size: .asciz "set_size"
.Lset_rect: .asciz "set_anchor_rect"
.Lset_anchor: .asciz "set_anchor"
.Lset_gravity: .asciz "set_gravity"
.Lset_constraint: .asciz "set_constraint_adjustment"
.Lset_offset: .asciz "set_offset"
.Lgrab: .asciz "grab"
.Lconfigure_name: .asciz "configure"
.Ldone_name: .asciz "popup_done"
.Lu: .asciz "u"
.Lou: .asciz "ou"
.Liiii: .ascii "ii"
.Lii: .ascii "ii"
.Lempty: .byte 0
.text
.hidden aui_group_create

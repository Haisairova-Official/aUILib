/* s0 is listener data. Keep a biased copy in s1 so optional window fields
 * beyond the event ring fit a 12-bit signed load/store displacement. */
#include "../abi.inc"
#include "../../../platform/wlstate.inc"
#define FIELD(name) name-4096(s1)
.macro data_save
    addi sp, sp, -128
    sd ra, 48(sp)
    sd s0, 56(sp)
    sd s1, 64(sp)
    sd s2, 72(sp)
    sd s3, 80(sp)
    sd s4, 88(sp)
    sd s5, 96(sp)
    sd s6, 104(sp)
    sd s7, 112(sp)
    mv s0, a0
    li s1, 4096
    add s1, s1, a0
.endm
.macro data_done
    ld ra, 48(sp)
    ld s0, 56(sp)
    ld s1, 64(sp)
    ld s2, 72(sp)
    ld s3, 80(sp)
    ld s4, 88(sp)
    ld s5, 96(sp)
    ld s6, 104(sp)
    ld s7, 112(sp)
    addi sp, sp, 128
    ret
.endm
.macro data_got name
.Ldata_got\@:
    auipc a2, %got_pcrel_hi(\name)
    ld a2, %pcrel_lo(.Ldata_got\@)(a2)
.endm
.macro data_req op,new=0,drop=0
    li a1, \op
.if !\new
    li a2, 0
    li a3, 1
.endif
    li a4, \drop
    mv a5, sp
    call wl_proxy_marshal_array_flags
.endm
.macro data_listen table,data=s0
    lla a1, \table
    mv a2, \data
    call wl_proxy_add_listener
.endm
.text

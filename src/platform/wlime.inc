/* Wayland v1 wire metadata from wayland-protocols XML. */
.section .data.rel.ro,"aw"
.balign 8
.Lzwp_text_input_v3: .quad .Lstr0
 .long 1, 8
 .quad .Lzwp_text_input_v3request
 .long 6, 0
 .quad .Lzwp_text_input_v3event
.Lzwp_text_input_v3request:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr3, .Lstr2, 0 /* enable */
 .quad .Lstr4, .Lstr2, 0 /* disable */
 .quad .Lstr5, .Lstr6, .Lzwp_text_input_v3requestset_surrounding_text /* set_surrounding_text */
 .quad .Lstr7, .Lstr8, .Lzwp_text_input_v3requestset_text_change_cause /* set_text_change_cause */
 .quad .Lstr9, .Lstr10, .Lzwp_text_input_v3requestset_content_type /* set_content_type */
 .quad .Lstr11, .Lstr12, .Lzwp_text_input_v3requestset_cursor_rectangle /* set_cursor_rectangle */
 .quad .Lstr13, .Lstr2, 0 /* commit */
.Lzwp_text_input_v3requestset_surrounding_text: .quad 0, 0, 0
.Lzwp_text_input_v3requestset_text_change_cause: .quad 0
.Lzwp_text_input_v3requestset_content_type: .quad 0, 0
.Lzwp_text_input_v3requestset_cursor_rectangle: .quad 0, 0, 0, 0
.Lzwp_text_input_v3event:
 .quad .Lstr14, .Lstr15, .Lzwp_text_input_v3evententer /* enter */
 .quad .Lstr16, .Lstr15, .Lzwp_text_input_v3eventleave /* leave */
 .quad .Lstr17, .Lstr18, .Lzwp_text_input_v3eventpreedit_string /* preedit_string */
 .quad .Lstr19, .Lstr20, .Lzwp_text_input_v3eventcommit_string /* commit_string */
 .quad .Lstr21, .Lstr10, .Lzwp_text_input_v3eventdelete_surrounding_text /* delete_surrounding_text */
 .quad .Lstr22, .Lstr8, .Lzwp_text_input_v3eventdone /* done */
.Lzwp_text_input_v3evententer: .quad wl_surface_interface
.Lzwp_text_input_v3eventleave: .quad wl_surface_interface
.Lzwp_text_input_v3eventpreedit_string: .quad 0, 0, 0
.Lzwp_text_input_v3eventcommit_string: .quad 0
.Lzwp_text_input_v3eventdelete_surrounding_text: .quad 0, 0
.Lzwp_text_input_v3eventdone: .quad 0
.Lzwp_text_input_manager_v3: .quad .Lstr23
 .long 1, 2
 .quad .Lzwp_text_input_manager_v3request
 .long 0, 0
 .quad .Lzwp_text_input_manager_v3event
.Lzwp_text_input_manager_v3request:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr24, .Lstr25, .Lzwp_text_input_manager_v3requestget_text_input /* get_text_input */
.Lzwp_text_input_manager_v3requestget_text_input: .quad .Lzwp_text_input_v3, wl_seat_interface
.Lzwp_text_input_manager_v3event:
.section .rodata
.Lstr0: .asciz "zwp_text_input_v3"
.Lstr1: .asciz "destroy"
.Lstr2: .asciz ""
.Lstr3: .asciz "enable"
.Lstr4: .asciz "disable"
.Lstr5: .asciz "set_surrounding_text"
.Lstr6: .asciz "sii"
.Lstr7: .asciz "set_text_change_cause"
.Lstr8: .asciz "u"
.Lstr9: .asciz "set_content_type"
.Lstr10: .asciz "uu"
.Lstr11: .asciz "set_cursor_rectangle"
.Lstr12: .asciz "iiii"
.Lstr13: .asciz "commit"
.Lstr14: .asciz "enter"
.Lstr15: .asciz "o"
.Lstr16: .asciz "leave"
.Lstr17: .asciz "preedit_string"
.Lstr18: .asciz "?sii"
.Lstr19: .asciz "commit_string"
.Lstr20: .asciz "?s"
.Lstr21: .asciz "delete_surrounding_text"
.Lstr22: .asciz "done"
.Lstr23: .asciz "zwp_text_input_manager_v3"
.Lstr24: .asciz "get_text_input"
.Lstr25: .asciz "no"

/* Wayland v1 wire metadata from wayland-protocols XML. */
.section .data.rel.ro,"aw"
.balign 8
.Lxdg_wm_base: .quad .Lstr0
 .long 1, 4
 .quad .Lxdg_wm_baserequest
 .long 1, 0
 .quad .Lxdg_wm_baseevent
.Lxdg_wm_baserequest:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr3, .Lstr4, .Lxdg_wm_baserequestcreate_positioner /* create_positioner */
 .quad .Lstr5, .Lstr6, .Lxdg_wm_baserequestget_xdg_surface /* get_xdg_surface */
 .quad .Lstr7, .Lstr8, .Lxdg_wm_baserequestpong /* pong */
.Lxdg_wm_baserequestcreate_positioner:
#ifdef AUI_PLATFORM_WLPOPUP
 .quad aui_group_positioner
#else
 .quad 0
#endif
.Lxdg_wm_baserequestget_xdg_surface: .quad .Lxdg_surface, wl_surface_interface
.Lxdg_wm_baserequestpong: .quad 0
.Lxdg_wm_baseevent:
 .quad .Lstr9, .Lstr8, .Lxdg_wm_baseeventping /* ping */
.Lxdg_wm_baseeventping: .quad 0
.Lxdg_surface: .quad .Lstr10
 .long 1, 5
 .quad .Lxdg_surfacerequest
 .long 1, 0
 .quad .Lxdg_surfaceevent
.Lxdg_surfacerequest:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr11, .Lstr4, .Lxdg_surfacerequestget_toplevel /* get_toplevel */
 .quad .Lstr12, .Lstr13, .Lxdg_surfacerequestget_popup /* get_popup */
 .quad .Lstr14, .Lstr15, .Lxdg_surfacerequestset_window_geometry /* set_window_geometry */
 .quad .Lstr16, .Lstr8, .Lxdg_surfacerequestack_configure /* ack_configure */
.Lxdg_surfacerequestget_toplevel: .quad .Lxdg_toplevel
.Lxdg_surfacerequestget_popup:
#ifdef AUI_PLATFORM_WLPOPUP
 .quad aui_group_popup, .Lxdg_surface, aui_group_positioner
#else
 .quad 0, .Lxdg_surface, 0
#endif
.Lxdg_surfacerequestset_window_geometry: .quad 0, 0, 0, 0
.Lxdg_surfacerequestack_configure: .quad 0
.Lxdg_surfaceevent:
 .quad .Lstr17, .Lstr8, .Lxdg_surfaceeventconfigure /* configure */
.Lxdg_surfaceeventconfigure: .quad 0
.Lxdg_toplevel: .quad .Lstr18
 .long 1, 14
 .quad .Lxdg_toplevelrequest
 .long 2, 0
 .quad .Lxdg_toplevelevent
.Lxdg_toplevelrequest:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr19, .Lstr20, .Lxdg_toplevelrequestset_parent /* set_parent */
 .quad .Lstr21, .Lstr22, .Lxdg_toplevelrequestset_title /* set_title */
 .quad .Lstr23, .Lstr22, .Lxdg_toplevelrequestset_app_id /* set_app_id */
 .quad .Lstr24, .Lstr25, .Lxdg_toplevelrequestshow_window_menu /* show_window_menu */
 .quad .Lstr26, .Lstr27, .Lxdg_toplevelrequestmove /* move */
 .quad .Lstr28, .Lstr29, .Lxdg_toplevelrequestresize /* resize */
 .quad .Lstr30, .Lstr31, .Lxdg_toplevelrequestset_max_size /* set_max_size */
 .quad .Lstr32, .Lstr31, .Lxdg_toplevelrequestset_min_size /* set_min_size */
 .quad .Lstr33, .Lstr2, 0 /* set_maximized */
 .quad .Lstr34, .Lstr2, 0 /* unset_maximized */
 .quad .Lstr35, .Lstr20, .Lxdg_toplevelrequestset_fullscreen /* set_fullscreen */
 .quad .Lstr36, .Lstr2, 0 /* unset_fullscreen */
 .quad .Lstr37, .Lstr2, 0 /* set_minimized */
.Lxdg_toplevelrequestset_parent: .quad .Lxdg_toplevel
.Lxdg_toplevelrequestset_title: .quad 0
.Lxdg_toplevelrequestset_app_id: .quad 0
.Lxdg_toplevelrequestshow_window_menu: .quad wl_seat_interface, 0, 0, 0
.Lxdg_toplevelrequestmove: .quad wl_seat_interface, 0
.Lxdg_toplevelrequestresize: .quad wl_seat_interface, 0, 0
.Lxdg_toplevelrequestset_max_size: .quad 0, 0
.Lxdg_toplevelrequestset_min_size: .quad 0, 0
.Lxdg_toplevelrequestset_fullscreen: .quad wl_output_interface
.Lxdg_toplevelevent:
 .quad .Lstr17, .Lstr38, .Lxdg_topleveleventconfigure /* configure */
 .quad .Lstr39, .Lstr2, 0 /* close */
.Lxdg_topleveleventconfigure: .quad 0, 0, 0
.Lwp_viewporter: .quad .Lstr40
 .long 1, 2
 .quad .Lwp_viewporterrequest
 .long 0, 0
 .quad .Lwp_viewporterevent
.Lwp_viewporterrequest:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr41, .Lstr6, .Lwp_viewporterrequestget_viewport /* get_viewport */
.Lwp_viewporterrequestget_viewport: .quad .Lwp_viewport, wl_surface_interface
.Lwp_viewporterevent:
.Lwp_viewport: .quad .Lstr42
 .long 1, 3
 .quad .Lwp_viewportrequest
 .long 0, 0
 .quad .Lwp_viewportevent
.Lwp_viewportrequest:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr43, .Lstr44, .Lwp_viewportrequestset_source /* set_source */
 .quad .Lstr45, .Lstr31, .Lwp_viewportrequestset_destination /* set_destination */
.Lwp_viewportrequestset_source: .quad 0, 0, 0, 0
.Lwp_viewportrequestset_destination: .quad 0, 0
.Lwp_viewportevent:
.Lwp_fractional_scale_manager_v1: .quad .Lstr46
 .long 1, 2
 .quad .Lwp_fractional_scale_manager_v1request
 .long 0, 0
 .quad .Lwp_fractional_scale_manager_v1event
.Lwp_fractional_scale_manager_v1request:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr47, .Lstr6, .Lwp_fractional_scale_manager_v1requestget_fractional_scale /* get_fractional_scale */
.Lwp_fractional_scale_manager_v1requestget_fractional_scale: .quad .Lwp_fractional_scale_v1, wl_surface_interface
.Lwp_fractional_scale_manager_v1event:
.Lwp_fractional_scale_v1: .quad .Lstr48
 .long 1, 1
 .quad .Lwp_fractional_scale_v1request
 .long 1, 0
 .quad .Lwp_fractional_scale_v1event
.Lwp_fractional_scale_v1request:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
.Lwp_fractional_scale_v1event:
 .quad .Lstr49, .Lstr8, .Lwp_fractional_scale_v1eventpreferred_scale /* preferred_scale */
.Lwp_fractional_scale_v1eventpreferred_scale: .quad 0
.Lwp_cursor_shape_manager_v1: .quad .Lstr50
 .long 1, 3
 .quad .Lwp_cursor_shape_manager_v1request
 .long 0, 0
 .quad .Lwp_cursor_shape_manager_v1event
.Lwp_cursor_shape_manager_v1request:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr51, .Lstr6, .Lwp_cursor_shape_manager_v1requestget_pointer /* get_pointer */
 .quad .Lstr52, .Lstr6, .Lwp_cursor_shape_manager_v1requestget_tablet_tool_v2 /* get_tablet_tool_v2 */
.Lwp_cursor_shape_manager_v1requestget_pointer: .quad .Lwp_cursor_shape_device_v1, wl_pointer_interface
.Lwp_cursor_shape_manager_v1requestget_tablet_tool_v2: .quad .Lwp_cursor_shape_device_v1, 0
.Lwp_cursor_shape_manager_v1event:
.Lwp_cursor_shape_device_v1: .quad .Lstr53
 .long 1, 2
 .quad .Lwp_cursor_shape_device_v1request
 .long 0, 0
 .quad .Lwp_cursor_shape_device_v1event
.Lwp_cursor_shape_device_v1request:
 .quad .Lstr1, .Lstr2, 0 /* destroy */
 .quad .Lstr54, .Lstr55, .Lwp_cursor_shape_device_v1requestset_shape /* set_shape */
.Lwp_cursor_shape_device_v1requestset_shape: .quad 0, 0
.Lwp_cursor_shape_device_v1event:
.section .rodata
.Lstr0: .asciz "xdg_wm_base"
.Lstr1: .asciz "destroy"
.Lstr2: .asciz ""
.Lstr3: .asciz "create_positioner"
.Lstr4: .asciz "n"
.Lstr5: .asciz "get_xdg_surface"
.Lstr6: .asciz "no"
.Lstr7: .asciz "pong"
.Lstr8: .asciz "u"
.Lstr9: .asciz "ping"
.Lstr10: .asciz "xdg_surface"
.Lstr11: .asciz "get_toplevel"
.Lstr12: .asciz "get_popup"
.Lstr13: .asciz "n?oo"
.Lstr14: .asciz "set_window_geometry"
.Lstr15: .asciz "iiii"
.Lstr16: .asciz "ack_configure"
.Lstr17: .asciz "configure"
.Lstr18: .asciz "xdg_toplevel"
.Lstr19: .asciz "set_parent"
.Lstr20: .asciz "?o"
.Lstr21: .asciz "set_title"
.Lstr22: .asciz "s"
.Lstr23: .asciz "set_app_id"
.Lstr24: .asciz "show_window_menu"
.Lstr25: .asciz "ouii"
.Lstr26: .asciz "move"
.Lstr27: .asciz "ou"
.Lstr28: .asciz "resize"
.Lstr29: .asciz "ouu"
.Lstr30: .asciz "set_max_size"
.Lstr31: .asciz "ii"
.Lstr32: .asciz "set_min_size"
.Lstr33: .asciz "set_maximized"
.Lstr34: .asciz "unset_maximized"
.Lstr35: .asciz "set_fullscreen"
.Lstr36: .asciz "unset_fullscreen"
.Lstr37: .asciz "set_minimized"
.Lstr38: .asciz "iia"
.Lstr39: .asciz "close"
.Lstr40: .asciz "wp_viewporter"
.Lstr41: .asciz "get_viewport"
.Lstr42: .asciz "wp_viewport"
.Lstr43: .asciz "set_source"
.Lstr44: .asciz "ffff"
.Lstr45: .asciz "set_destination"
.Lstr46: .asciz "wp_fractional_scale_manager_v1"
.Lstr47: .asciz "get_fractional_scale"
.Lstr48: .asciz "wp_fractional_scale_v1"
.Lstr49: .asciz "preferred_scale"
.Lstr50: .asciz "wp_cursor_shape_manager_v1"
.Lstr51: .asciz "get_pointer"
.Lstr52: .asciz "get_tablet_tool_v2"
.Lstr53: .asciz "wp_cursor_shape_device_v1"
.Lstr54: .asciz "set_shape"
.Lstr55: .asciz "uu"

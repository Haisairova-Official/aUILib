#ifndef AUI_WLGROUP_H
#define AUI_WLGROUP_H
#include "aui_native.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Linux Wayland. Parent must have submitted a frame. All windows sharing
 * its connection belong to the same thread. Each handle has its own queue.
 * Dispatching any of them can make siblings ready. On parent destruction
 * children receive CLOSE and must still be destroyed by the caller. A
 * separate registry per handle isolates listeners. Wayland retains server
 * objects without a protocol destructor until the family disconnects. */
void *aui_window_child(void *parent, const char *title, const char *app_id,
                       int width, int height);
/* A borrowed handle. Returns NULL for independent windows and when the
 * parent has already been destroyed by the caller. */
void *aui_window_parent(void *window);
/* Non-grabbing xdg_popup. All coordinates and sizes here are surface-local
 * logical units. Keep the anchor inside the mapped parent. At most one
 * direct popup per parent, nested popups use the current popup as parent.
 * A compositor dismissal delivers CLOSE. Do not use toplevel actions here. */
void *aui_window_popup(void *parent, const AuiRect *anchor, int width, int height);
#ifdef __cplusplus
}
#endif
#endif

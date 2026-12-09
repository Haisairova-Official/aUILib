#ifndef AUILIB_X11_H
#define AUILIB_X11_H
/* Optional, assembly X11 adapter. Link with pkg-config --libs x11 xrender.
 * A blur request applies to the pixels BEHIND the client window. To reveal
 * those pixels, use an ARGB visual and present premultiplied ARGB with SOURCE.
 * The caller owns the Display, colormap, window and event loop. */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/extensions/Xrender.h>

#ifdef __cplusplus
extern "C" {
#endif
Visual *aui_x11_argb_visual(Display *d, int screen);
int aui_x11_composited(Display *d, int screen);
int aui_x11_blur_available(Display *d, int screen);
/* Zero width or height deletes the request. Flush before waiting. */
void aui_x11_set_blur(Display *d, Window win, int x, int y,
                      unsigned width, unsigned height);
#ifdef __cplusplus
}
#endif
#endif

#ifndef AUILIB_X11_H
#define AUILIB_X11_H
/* Optional, header-only X11 adapter. Link with pkg-config --libs x11 xrender.
 * A blur request applies to the pixels BEHIND the client window. To reveal
 * those pixels, use an ARGB visual and present premultiplied ARGB with SOURCE.
 * The caller owns the Display, colormap, window and event loop. */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/extensions/Xrender.h>
#include <stdio.h>

static inline Visual *aui_x11_argb_visual(Display *d, int screen)
{
    int ev, err, count = 0;
    if (!XRenderQueryExtension(d, &ev, &err)) return NULL;
    XVisualInfo match; /* Only the three fields in the mask are inspected. */
    match.screen = screen;
    match.depth = 32;
#ifdef __cplusplus
    match.c_class = TrueColor;
#else
    match.class = TrueColor;
#endif
    XVisualInfo *list = XGetVisualInfo(d, VisualScreenMask | VisualDepthMask |
                                      VisualClassMask, &match, &count);
    Visual *visual = NULL;
    for (int i = 0; i < count; ++i) {
        XRenderPictFormat *format = XRenderFindVisualFormat(d, list[i].visual);
        if (format && format->type == PictTypeDirect && format->direct.alphaMask == 255) {
            visual = list[i].visual;
            break;
        }
    }
    if (list) XFree(list);
    return visual;
}

static inline int aui_x11_composited(Display *d, int screen)
{
    char selection[48];
    snprintf(selection, sizeof selection, "_NET_WM_CM_S%d", screen);
    Atom atom = XInternAtom(d, selection, True);
    return atom != None && XGetSelectionOwner(d, atom) != None;
}

/* A root property, unlike an atom name, advertises an active KWin effect.
 * Visual compatibility must be checked separately before window creation. */
static inline int aui_x11_blur_available(Display *d, int screen)
{
    if (!aui_x11_composited(d, screen)) return 0;
    Atom atom = XInternAtom(d, "_KDE_NET_WM_BLUR_BEHIND_REGION", True);
    if (!atom) return 0;
    Atom type = None;
    int format;
    unsigned long n, remaining;
    unsigned char *value = NULL;
    int rc = XGetWindowProperty(d, RootWindow(d, screen), atom, 0, 0, False,
                                AnyPropertyType, &type, &format, &n, &remaining, &value);
    if (value) XFree(value);
    return rc == Success && type != None;
}

/* Window-local pixel coordinates. Zero width or height removes the request.
 * XChangeProperty expects native longs for format 32, including on LP64.
 * Like other Xlib requests this is asynchronous; XFlush before waiting. */
static inline void aui_x11_set_blur(Display *d, Window win, int x, int y,
                                    unsigned width, unsigned height)
{
    Atom atom = XInternAtom(d, "_KDE_NET_WM_BLUR_BEHIND_REGION", False);
    if (!width || !height) {
        XDeleteProperty(d, win, atom);
        return;
    }
    unsigned long region[4] = {(unsigned long)x, (unsigned long)y, width, height};
    XChangeProperty(d, win, atom, XA_CARDINAL, 32, PropModeReplace,
                    (const unsigned char *)region, 4);
}
#endif

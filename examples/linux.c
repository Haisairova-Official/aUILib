/* X11 host for the shared Material Studio example. Only the demo needs Cairo. */
#define _POSIX_C_SOURCE 200809L
#include "demo.h"
#include "aui_x11.h"
#include <ctype.h>
#include <stdlib.h>
#include <X11/Xresource.h>
#include <errno.h>
#include <poll.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <cairo/cairo.h>
#include <cairo/cairo-xlib.h>
#include <stdio.h>
#include <string.h>

static uint32_t *pixels;
static cairo_t *text_ctx;
static cairo_surface_t *frame;
static int width, height, dpi;

static int parse_dpi(const char *s)
{
    if (!s) return 0;
    char *end;
    double v = strtod(s, &end);
    while (isspace((unsigned char)*end)) ++end;
    return !*end && v >= 72 && v <= 384 ? (int)(v + .5) : 0;
}

/* XResourceManagerString is cached when XOpenDisplay runs. Read the live
 * property instead, including after a desktop font-scaling change. */
static int read_dpi(Display *d)
{
    int value = parse_dpi(getenv("AUI_DPI"));
    if (value) return value;
    unsigned char *data = NULL;
    Atom type;
    int format;
    unsigned long length, left;
    if (XGetWindowProperty(d, DefaultRootWindow(d), XA_RESOURCE_MANAGER, 0,
            262144, False, XA_STRING, &type, &format, &length, &left, &data) == Success
            && type == XA_STRING && format == 8 && length && !left && data) {
        XrmDatabase db = XrmGetStringDatabase((const char *)data);
        if (db) {
            char *kind;
            XrmValue entry;
            if (XrmGetResource(db, "Xft.dpi", "Xft.Dpi", &kind, &entry))
                value = parse_dpi(entry.addr);
            XrmDestroyDatabase(db);
        }
    }
    if (data) XFree(data);
    return value ? value : 96;
}

static int scale(int v, int density) { return (v * density + 48) / 96; }

/* The WM continues to own placement and state. Only the decoration is ours. */
static int has_atoms(Display *d, Window w, Atom prop, Atom first, Atom second)
{
    Atom type;
    unsigned char *data = NULL;
    int format, found = 0;
    unsigned long n, left;
    if (XGetWindowProperty(d, w, prop, 0, 1024, False, XA_ATOM, &type, &format,
                           &n, &left, &data) == Success && type == XA_ATOM && format == 32)
        for (unsigned long i = 0; i < n; ++i) {
            Atom a = ((Atom *)data)[i];
            if (a == first) found |= 1;
            if (a == second) found |= 2;
        }
    if (data) XFree(data);
    return second ? found == 3 : found & 1;
}

static void wm_request(Display *d, Window win, Atom msg, long a, long b, long c, long e)
{
    XEvent ev = {.xclient = {.type = ClientMessage, .window = win, .message_type = msg,
                             .format = 32, .data.l = {a, b, c, 1, e}}};
    XSendEvent(d, DefaultRootWindow(d), False, SubstructureRedirectMask |
               SubstructureNotifyMask, &ev);
}

/* EWMH numbers clockwise from top left. Direction 8 moves the window. */
static int edge(int x, int y, int maximized)
{
    int m = scale(5, dpi);
    if (maximized || (unsigned)x >= (unsigned)width || (unsigned)y >= (unsigned)height)
        return -1;
    if (y < m) return x < m ? 0 : x >= width-m ? 2 : 1;
    if (y >= height-m) return x < m ? 6 : x >= width-m ? 4 : 5;
    return x < m ? 7 : x >= width-m ? 3 : -1;
}

static void edge_cursor(Display *d, Window win, int dir)
{
    static const unsigned shape[] = {XC_top_left_corner, XC_top_side, XC_top_right_corner,
        XC_right_side, XC_bottom_right_corner, XC_bottom_side, XC_bottom_left_corner, XC_left_side};
    static Cursor cursors[8];
    static int last = -1;
    if (dir == last) return;
    last = dir;
    if (dir >= 0 && !cursors[dir]) cursors[dir] = XCreateFontCursor(d, shape[dir]);
    XDefineCursor(d, win, dir < 0 ? None : cursors[dir]);
}

typedef struct { int dir, x, y, left, top, w, h; } Drag;

/* For older WMs without _NET_WM_MOVERESIZE, configure the managed window
 * relative to the original press, even when ConfigureNotify is coalesced. */
static void fallback_drag(Display *d, Window win, const Drag *g, int dx, int dy)
{
    int dir = g->dir, x = g->left, y = g->top, w = g->w, h = g->h;
    if (dir == 8) { XMoveWindow(d, win, x + dx, y + dy); return; }
    int left = dir == 0 || dir >= 6, top = dir <= 2;
    if (dir != 1 && dir != 5) w += left ? -dx : dx;
    if (dir != 3 && dir != 7) h += top ? -dy : dy;
    if (w < scale(DEMO_MIN_WIDTH, dpi)) w = scale(DEMO_MIN_WIDTH, dpi);
    if (h < scale(DEMO_MIN_HEIGHT, dpi)) h = scale(DEMO_MIN_HEIGHT, dpi);
    XMoveResizeWindow(d, win, x + (left ? g->w - w : 0), y + (top ? g->h - h : 0), w, h);
}

static void set_limits(Display *d, Window win, int density)
{
    /* Leaving PMaxSize unset keeps the WM's maximize action available. */
    XSizeHints hints = {.flags = PMinSize, .min_width = scale(DEMO_MIN_WIDTH, density),
                        .min_height = scale(DEMO_MIN_HEIGHT, density)};
    XSetWMNormalHints(d, win, &hints);
}

static int initial_size(int normal, int minimum, int space, int density)
{
    int pixels_wanted = scale(normal, density);
    int min_pixels = scale(minimum, density);
    if (space < min_pixels) space = min_pixels;
    return pixels_wanted < space ? pixels_wanted : space;
}

/* Prepare the image, font context and demo buffers before publishing any
 * new size. The previous frame remains valid on allocation failure. */
static int resize_frame(int w, int h, int density)
{
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384 || (int64_t)w * h > 33554432)
        return 0;
    cairo_surface_t *next = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *ctx = cairo_create(next);
    if (cairo_status(ctx) || cairo_image_surface_get_stride(next) != 4 * w ||
        !demo_resize(w, h, density)) {
        cairo_destroy(ctx);
        cairo_surface_destroy(next);
        return 0;
    }
    if (text_ctx) cairo_destroy(text_ctx);
    if (frame) cairo_surface_destroy(frame);
    frame = next;
    text_ctx = ctx;
    pixels = (uint32_t *)cairo_image_surface_get_data(next);
    width = w;
    height = h;
    dpi = density;
    return 1;
}

void x11_flush(void) { cairo_surface_flush(cairo_get_target(text_ctx)); }

void x11_text(int x, int top, int size, int weight, uint32_t rgb, const char *text)
{
    cairo_t *c = text_ctx;
    cairo_font_extents_t font;
    cairo_surface_mark_dirty(cairo_get_target(c));
    cairo_select_font_face(c, "sans-serif", CAIRO_FONT_SLANT_NORMAL,
                           weight >= 600 ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(c, size);
    cairo_font_extents(c, &font);
    cairo_set_source_rgb(c, (rgb >> 16 & 255) / 255.0,
                         (rgb >> 8 & 255) / 255.0, (rgb & 255) / 255.0);
    cairo_move_to(c, x, top + font.ascent);
    cairo_show_text(c, text);
    x11_flush();
}

static int key_code(XKeyEvent *event)
{
    switch (XLookupKeysym(event, 0)) {
    case XK_Tab: return (event->state & ShiftMask) ? -9 : 9;
    case XK_ISO_Left_Tab: return -9;
    case XK_KP_Enter:
    case XK_Return: return 13;
    case XK_space: return 32;
    case XK_Left: return 37;
    case XK_Right: return 39;
    case XK_Escape: return 27;
    default: return 0;
    }
}

static int render(cairo_t *out)
{
    cairo_surface_flush(frame);
    demo_render(pixels);
    cairo_surface_flush(frame);
    demo_finish(pixels);
    cairo_surface_mark_dirty(frame);
    /* OVER would blend against the previous frame, rapidly hiding the desktop. */
    cairo_save(out);
    cairo_set_operator(out, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_surface(out, frame, 0, 0);
    cairo_paint(out);
    cairo_restore(out);
    cairo_surface_flush(cairo_get_target(out));
    cairo_status_t error = cairo_status(text_ctx);
    if (!error) error = cairo_status(out);
    if (!error) error = cairo_surface_status(cairo_get_target(out));
    if (error) fprintf(stderr, "Cairo: %s\n", cairo_status_to_string(error));
    return error == CAIRO_STATUS_SUCCESS;
}

static int64_t now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static int available(Display *d, int screen, int force)
{
    /* For compositors with explicit user rules (e.g. picom), the operator
     * can opt in. The compositor is still required for per-pixel alpha. */
    return force ? aui_x11_composited(d, screen) : aui_x11_blur_available(d, screen);
}

int x11_main(int argc, char **argv)
{
    int smoke = 0, probe = 0, force = 0, local = 0;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--smoke")) smoke = 1;
        else if (!strcmp(argv[i], "--probe")) probe = 1;
        else if (!strcmp(argv[i], "--desktop")) force = 1;
        else if (!strcmp(argv[i], "--local")) local = 1;
        else return 2;
    }
    if (force && local) return 2;
    Display *d = XOpenDisplay(NULL);
    if (!d) {
        fputs("Cannot connect to X11. Check DISPLAY or start XWayland.\n", stderr);
        return 1;
    }
    int screen = DefaultScreen(d);
    Window root = RootWindow(d, screen);
    Visual *argb = local ? NULL : aui_x11_argb_visual(d, screen);
    int native = argb && available(d, screen, force);
    if (probe) {
        XCloseDisplay(d);
        return native ? 0 : 3;
    }
    if (force && !native)
        fputs("No X11 compositor or ARGB visual. Using the scene background.\n", stderr);

    /* A window's visual cannot change after creation. Keep an ARGB visual
     * even when KWin starts after this application, painting opaque until then. */
    XrmInitialize();
    int density = read_dpi(d);
    int w = initial_size(DEMO_WIDTH, DEMO_MIN_WIDTH, DisplayWidth(d, screen) - 32, density);
    int h = initial_size(DEMO_HEIGHT, DEMO_MIN_HEIGHT, DisplayHeight(d, screen) - 64, density);
    demo_init();
    if (!resize_frame(w, h, density)) {
        demo_dispose();
        fputs("Could not allocate the initial X11 frame.\n", stderr);
        XCloseDisplay(d);
        return 1;
    }
    Visual *visual = argb ? argb : DefaultVisual(d, screen);
    int depth = argb ? 32 : DefaultDepth(d, screen);
    Colormap cmap = XCreateColormap(d, root, visual, AllocNone);
    XSetWindowAttributes attrs = {.colormap = cmap, .background_pixel = 0, .border_pixel = 0};
    Window win = XCreateWindow(d, root, 0, 0, width, height, 0, depth, InputOutput, visual,
                               CWColormap | CWBackPixel | CWBorderPixel, &attrs);
    XClassHint cls = {.res_name = "auilib", .res_class = "aUILib"};
    XSetClassHint(d, win, &cls);
    XStoreName(d, win, "aUILib  /  Material Studio");
    set_limits(d, win, dpi);
    Atom close = XInternAtom(d, "WM_DELETE_WINDOW", False);
    Atom blur = XInternAtom(d, "_KDE_NET_WM_BLUR_BEHIND_REGION", False);
    Atom motif = XInternAtom(d, "_MOTIF_WM_HINTS", False);
    Atom state = XInternAtom(d, "_NET_WM_STATE", False);
    Atom horiz = XInternAtom(d, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    Atom vert = XInternAtom(d, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    Atom mover = XInternAtom(d, "_NET_WM_MOVERESIZE", False);
    Atom supported = XInternAtom(d, "_NET_SUPPORTED", False);
    unsigned long hints[] = {2, 0, 0, 0, 0}; /* MWM_HINTS_DECORATIONS */
    XChangeProperty(d, win, motif, motif, 32, PropModeReplace, (unsigned char *)hints, 5);
    int wm_drag = has_atoms(d, root, supported, mover, None);
    int maximized = 0, hot = 0, pressed = 0;
    Time last_click = 0;
    Drag drag = {.dir = -1};
    XSetWMProtocols(d, win, &close, 1);
    XSelectInput(d, win, ExposureMask | PointerMotionMask | ButtonPressMask |
                 ButtonReleaseMask | LeaveWindowMask | KeyPressMask | FocusChangeMask |
                 StructureNotifyMask | PropertyChangeMask);
    XSelectInput(d, root, PropertyChangeMask);
    Pixmap offscreen = smoke ? XCreatePixmap(d, root, width, height, depth) : None;
    cairo_surface_t *display = cairo_xlib_surface_create(d, smoke ? offscreen : win,
                                                         visual, width, height);
    cairo_t *out = cairo_create(display);
    demo_set_desktop(native, native);
    int applied = native && demo_desktop();
    if (applied) aui_x11_set_blur(d, win, 0, 0, width, height);
    int ok = 1, running = !smoke, down = 0, mapped = 0;
    if (smoke) {
        demo_tick(0);
        ok = render(out);
        XSync(d, False);
        if (ok && argb) {
            /* Read one pixel of our offscreen Pixmap, never the desktop.
             * Detect lost alpha on the actual Cairo -> X11 upload path. */
            int x = width / 8, y = height / 3;
            XImage *sample = XGetImage(d, offscreen, x, y, 1, 1, AllPlanes, ZPixmap);
            XRenderPictFormat *format = XRenderFindVisualFormat(d, visual);
            unsigned expected = pixels[y * width + x] >> 24;
            unsigned alpha = sample ? (XGetPixel(sample, 0, 0) >> format->direct.alpha) & 255 : 0;
            ok = sample && alpha == expected && (applied ? alpha < 255 : alpha == 255);
            if (sample) XDestroyImage(sample);
            if (!ok) fputs("X11 alpha transfer failed.\n", stderr);
        }
    } else {
        XMapWindow(d, win);
        XFlush(d);
    }

    /* Block in poll between input and animation deadlines. The low-frequency
     * owner check also covers compositor crashes without a root notification. */
    int dirty = 0, animate = 0;
    int64_t last = now_ms(), check = last + 1500;
    struct pollfd socket = {ConnectionNumber(d), POLLIN, 0};
    while (running && ok) {
        for (int i = 0; i < 64 && running && XPending(d); ++i) {
            XEvent e;
            XNextEvent(d, &e);
            /* Coalesce rapid drag updates, but apply the pending geometry
             * before dispatching mouse or key events in the new coordinates. */
            if ((w != width || h != height || density != dpi) &&
                (e.type == ButtonPress || e.type == ButtonRelease ||
                 e.type == MotionNotify || e.type == KeyPress)) {
                XPutBackEvent(d, &e);
                break;
            }
            switch (e.type) {
            case ClientMessage:
                if ((Atom)e.xclient.data.l[0] == close) running = 0;
                break;
            case MapNotify:
                mapped = dirty = 1;
                break;
            case UnmapNotify:
                mapped = 0;
                down = hot = pressed = 0;
                drag.dir = -1;
                demo_cancel();
                demo_caption(0, 0, maximized, 0, 0);
                break;
            case ConfigureNotify:
                w = e.xconfigure.width;
                h = e.xconfigure.height;
                break;
            case PropertyNotify:
                if (e.xproperty.atom == blur) check = 0;
                else if (e.xproperty.atom == XA_RESOURCE_MANAGER) density = read_dpi(d);
                else if (e.xproperty.atom == supported)
                    wm_drag = has_atoms(d, root, supported, mover, None);
                else if (e.xproperty.atom == state && e.xproperty.window == win) {
                    maximized = has_atoms(d, win, state, horiz, vert);
                    dirty |= demo_caption(hot, pressed, maximized, 0, 0);
                }
                break;
            case Expose:
                if (!e.xexpose.count) dirty = 1;
                break;
            case ButtonPress:
            case ButtonRelease:
                if (e.xbutton.button == Button1) {
                    XButtonEvent *b = &e.xbutton;
                    int dir = edge(b->x, b->y, maximized);
                    int hit = dir < 0 ? demo_caption_hit(b->x, b->y) : 0;
                    hot = hit > 0 ? hit : 0;
                    int toggle = 0;
                    if (e.type == ButtonPress) {
                        /* A successful WM grab consumes the preceding release. */
                        drag.dir = -1;
                        if (dir >= 0 || hit < 0) {
                            toggle = hit < 0 && last_click && b->time-last_click < 350 &&
                                abs(b->x_root-drag.x) <= scale(5, dpi) &&
                                abs(b->y_root-drag.y) <= scale(5, dpi);
                            last_click = hit < 0 && !toggle ? b->time : 0;
                            drag = (Drag){toggle ? -1 : dir < 0 ? 8 : dir, b->x_root, b->y_root,
                                          b->x_root-b->x, b->y_root-b->y, width, height};
                        } else {
                            last_click = 0;
                            pressed = hot;
                            if (!pressed) {
                                down = 1;
                                dirty |= demo_pointer(b->x, b->y, 1);
                            }
                        }
                    } else {
                        if (down) dirty |= demo_pointer(b->x, b->y, 0);
                        if (pressed && hot == pressed) {
                            if (hot == 1) running = 0;
                            if (hot == 2) toggle = 1;
                            if (hot == 3) XIconifyWindow(d, win, screen);
                        }
                        if (drag.dir == 11) wm_request(d, win, mover, 0, 0, 11, 1);
                        drag.dir = -1;
                        down = pressed = 0;
                    }
                    if (toggle) wm_request(d, win, state, !maximized, horiz, vert, 0);
                    dirty |= demo_caption(hot, pressed, maximized, 0, 0);
                }
                break;
            case MotionNotify: {
                XMotionEvent *m = &e.xmotion;
                if (!(m->state & Button1Mask)) drag.dir = -1;
                if (drag.dir >= 0) {
                    int dx = m->x_root-drag.x, dy = m->y_root-drag.y;
                    if (drag.dir == 11 || (last_click && abs(dx)+abs(dy) < scale(4, dpi))) break;
                    last_click = 0;
                    if (wm_drag) {
                        XUngrabPointer(d, CurrentTime);
                        wm_request(d, win, mover, drag.x, drag.y, drag.dir, 1);
                        drag.dir = 11; /* Cancel if release beats the WM's grab. */
                    } else if (!maximized) fallback_drag(d, win, &drag, dx, dy);
                    break;
                }
                int dir = edge(m->x, m->y, maximized);
                edge_cursor(d, win, down || pressed ? -1 : dir);
                int hit = dir < 0 && !down ? demo_caption_hit(m->x, m->y) : 0;
                hot = hit > 0 ? hit : 0;
                dirty |= demo_caption(hot, pressed, maximized, 0, 0);
                if (!pressed) dirty |= demo_pointer(m->x, m->y, down);
                break;
            }
            case FocusOut:
                down = hot = pressed = 0;
                drag.dir = -1;
                dirty |= demo_caption(0, 0, maximized, 0, 0);
                dirty |= demo_cancel();
                break;
            case LeaveNotify:
                hot = 0;
                dirty |= demo_caption(0, pressed, maximized, 0, 0);
                if (!down) dirty |= demo_pointer(-1, -1, 0);
                break;
            case KeyPress: {
                int key = key_code(&e.xkey);
                if (key == 27) running = 0;
                else if (key) dirty |= demo_key(key);
                break;
            }
            }
        }
        if (!running) break;
        if (w != width || h != height || dpi != density) {
            int min_w = scale(DEMO_MIN_WIDTH, density);
            int min_h = scale(DEMO_MIN_HEIGHT, density);
            int fit_w = w < min_w ? min_w : w;
            int fit_h = h < min_h ? min_h : h;
            int changed_dpi = dpi != density;
            if (resize_frame(fit_w, fit_h, density)) {
                if (changed_dpi) set_limits(d, win, dpi);
                cairo_xlib_surface_set_size(display, width, height);
                if (applied) aui_x11_set_blur(d, win, 0, 0, width, height);
                dirty = 1;
            } else {
                density = dpi;
                fputs("Could not resize X11 frame. Restoring the previous size.\n", stderr);
            }
            if (w != width || h != height) XResizeWindow(d, win, width, height);
            w = width;
            h = height;
        }
        int64_t now = now_ms();
        if (argb && now >= check) {
            int next = available(d, screen, force);
            if (next != native) {
                native = next;
                demo_set_desktop(native, native);
                dirty = 1;
            }
            check = now + 1500;
        }
        if (mapped && (dirty || (animate && now >= last + 16))) {
            unsigned elapsed = animate ? (unsigned)(now - last) : 0;
            last = now;
            animate = demo_tick(elapsed);
            int active = native && demo_desktop();
            if (active != applied) {
                aui_x11_set_blur(d, win, 0, 0, active ? width : 0, height);
                applied = active;
            }
            ok = render(out);
            XFlush(d);
            dirty = 0;
        }
        if (!ok || XPending(d)) continue;
        int64_t deadline = argb ? check : -1;
        if (animate && mapped && (deadline < 0 || last + 16 < deadline))
            deadline = last + 16;
        now = now_ms();
        int wait = deadline < 0 ? -1 : deadline <= now ? 0 : (int)(deadline - now);
        int rc = poll(&socket, 1, wait);
        if (rc < 0 && errno == EINTR) continue;
        if (rc < 0 || socket.revents & (POLLERR | POLLHUP | POLLNVAL)) ok = 0;
    }
    demo_dispose();
    cairo_destroy(text_ctx);
    text_ctx = NULL;
    cairo_destroy(out);
    cairo_surface_destroy(frame);
    frame = NULL;
    cairo_surface_destroy(display);
    if (offscreen) XFreePixmap(d, offscreen);
    if (applied) aui_x11_set_blur(d, win, 0, 0, 0, 0);
    XDestroyWindow(d, win);
    XFreeColormap(d, cmap);
    XCloseDisplay(d);
    return !ok;
}

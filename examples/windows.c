/* Win32 host for Material Studio. The UI draws into a top-down, unscaled DIB. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include "aui_win32.h"
#include <shellapi.h>
#include <stdio.h>
#include "demo.h"

static HDC surface;
static HBITMAP bitmap, previous_bitmap;
static BITMAPINFO info;
static uint32_t *pixels;
static int dirty = 1, pressed, tracking, failed;
static int caption_down, tracking_nc;
static struct { int size, weight; HFONT font; } fonts[32];
static int font_count, next_font;
static int ready, native_glass, animating;
static BOOL motion = TRUE;
static ULONGLONG last_frame;
static LARGE_INTEGER tick_rate;
static ULONGLONG frame_time(void) {
    LARGE_INTEGER stamp;
    if (tick_rate.QuadPart && QueryPerformanceCounter(&stamp))
        return (ULONGLONG)(stamp.QuadPart * (1000.0 / tick_rate.QuadPart));
    return GetTickCount64();
}
enum { FRAME_TIMER = 1 };

/* Resolve newer user32 functions at run time so local rendering still
 * starts on systems predating per-monitor V2 awareness. */
typedef BOOL (WINAPI *SetAwarenessFn)(HANDLE);
typedef UINT (WINAPI *WindowDpiFn)(HWND);
static WindowDpiFn window_dpi;
static int dpi = 96, bitmap_dpi;
static int canvas_w, canvas_h;
enum { MAX_SIDE = 16384, MAX_PIXELS = 33554432 };

static void init_dpi(void) {
    HMODULE user = GetModuleHandleW(L"user32.dll");
    union { FARPROC raw; SetAwarenessFn aware; WindowDpiFn query; } fn;
    fn.raw = GetProcAddress(user, "SetProcessDpiAwarenessContext");
    if (!fn.aware || (!fn.aware((HANDLE)(INT_PTR)-4) && !fn.aware((HANDLE)(INT_PTR)-3)))
        SetProcessDPIAware(); /* Per-monitor V2, then V1, then system-aware. */
    fn.raw = GetProcAddress(user, "GetDpiForWindow");
    window_dpi = fn.query;
    HDC screen = GetDC(NULL);
    if (screen) {
        int value = GetDeviceCaps(screen, LOGPIXELSX);
        if (value > 0) dpi = value;
        ReleaseDC(NULL, screen);
    }
}

static int init_surface(void) {
    QueryPerformanceFrequency(&tick_rate);
    surface = CreateCompatibleDC(NULL);
    return surface && SetBkMode(surface, TRANSPARENT);
}

static void clear_fonts(void) {
    for (int i = 0; i < font_count; ++i) DeleteObject(fonts[i].font);
    font_count = next_font = 0;
}

/* Commit the DIB and layout together, keeping the previous frame valid on
 * allocation failure. Never delete a bitmap still selected in the DC. */
static int resize_surface(int width, int height, int density) {
    if (width < 1 || height < 1 || width > MAX_SIDE || height > MAX_SIDE ||
        width > MAX_PIXELS / height || density <= 0) return 0;
    if (width == canvas_w && height == canvas_h && density == bitmap_dpi) return 1;
    BITMAPINFO next = {0};
    BITMAPINFOHEADER *h = &next.bmiHeader;
    h->biSize = sizeof *h;
    h->biWidth = width;
    h->biHeight = -height;
    h->biPlanes = 1;
    h->biBitCount = 32;
    h->biCompression = BI_RGB;
    h->biSizeImage = (DWORD)width * height * 4;
    void *bits = NULL;
    HBITMAP dib = CreateDIBSection(surface, &next, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!dib) return 0;
    host_flush();
    HBITMAP old = SelectObject(surface, dib);
    if (!old || !demo_resize(width, height, density)) {
        if (old) SelectObject(surface, old);
        DeleteObject(dib);
        return 0;
    }
    if (bitmap) DeleteObject(old);
    else previous_bitmap = old;
    if (density != bitmap_dpi) clear_fonts();
    bitmap = dib;
    pixels = bits;
    info = next;
    canvas_w = width;
    canvas_h = height;
    bitmap_dpi = density;
    dirty = 1;
    return 1;
}

static int resize_client(HWND window) {
    RECT rc;
    return GetClientRect(window, &rc) && resize_surface(rc.right, rc.bottom, dpi);
}

static void free_surface(void) {
    if (previous_bitmap) SelectObject(surface, previous_bitmap);
    if (surface) DeleteDC(surface);
    if (bitmap) DeleteObject(bitmap);
    clear_fonts();
}

void host_text(int x, int top, int size, int weight, uint32_t rgb, const char *text) {
    int i = 0;
    while (i < font_count && (fonts[i].size != size || fonts[i].weight != weight)) ++i;
    HFONT font = NULL;
    if (i < font_count) {
        font = fonts[i].font;
    } else {
        font = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        if (!font) { failed = 1; return; }
        /* Compact layouts can produce many physical sizes during a drag.
         * Evict the oldest entry rather than abandoning the cache at 32. */
        const int capacity = (int)(sizeof fonts / sizeof fonts[0]);
        if (i < capacity) ++font_count;
        else {
            i = next_font;
            next_font = (next_font + 1) % capacity;
            DeleteObject(fonts[i].font);
        }
        fonts[i].size = size;
        fonts[i].weight = weight;
        fonts[i].font = font;
    }
    HFONT old = SelectObject(surface, font);
    SetTextColor(surface, RGB(rgb >> 16, rgb >> 8, rgb));
    if (!old || !TextOutA(surface, x, top, text, lstrlenA(text))) failed = 1;
    if (old) SelectObject(surface, old);
}

void host_flush(void) {
    if (!GdiFlush()) failed = 1;
}

/* One clock per window. A new gesture after idle starts at t=0 so the
 * inactive interval is never charged against a new transition. */
static void stop_frames(HWND window) {
    if (animating) KillTimer(window, FRAME_TIMER);
    animating = 0;
}

static void configure_backdrop(HWND window, int initial) {
    int available = aui_win32_backdrop(window, TRUE);
    native_glass = available && initial;
    if (available && !initial) aui_win32_backdrop(window, FALSE);
    demo_set_desktop(available, native_glass);
    if (!SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &motion, 0))
        motion = TRUE;
}

static void render(HWND window) {
    if (!dirty) return;
    if (window && native_glass != demo_desktop()) {
        native_glass = demo_desktop();
        if (!aui_win32_backdrop(window, native_glass) && native_glass) {
            native_glass = 0;
            demo_set_desktop(0, 0);
        }
    }
    ULONGLONG now = frame_time();
    unsigned elapsed = animating ? (unsigned)(now - last_frame) : 0;
    last_frame = now;
    int again = demo_tick(elapsed);
    if (window && again && motion && !animating)
        animating = SetTimer(window, FRAME_TIMER, 15, NULL) != 0;
    if (again && (!motion || !animating)) {
        demo_tick(1000);
        again = 0;
    }
    if (!again) stop_frames(window);

    /* Complete any queued blit before CPU writes to the same DIB. Finish
     * after all GDI text so both foreground and glass retain their alpha. */
    host_flush();
    demo_render(pixels);
    host_flush();
    demo_finish(pixels);
    dirty = 0;
}

static int save_bitmap(const WCHAR *path) {
    BITMAPFILEHEADER header = {0};
    header.bfType = 0x4d42;
    header.bfOffBits = sizeof header + sizeof info.bmiHeader;
    header.bfSize = header.bfOffBits + info.bmiHeader.biSizeImage;
    /* GDI may zero the unused high byte when drawing glyphs. */
    for (int i = 0; i < canvas_w * canvas_h; ++i) pixels[i] |= 0xff000000u;
    FILE *out = _wfopen(path, L"wb");
    if (!out) return 0;
    int ok = fwrite(&header, sizeof header, 1, out) == 1 &&
             fwrite(&info.bmiHeader, sizeof info.bmiHeader, 1, out) == 1 &&
             fwrite(pixels, info.bmiHeader.biSizeImage, 1, out) == 1;
    return fclose(out) == 0 && ok;
}

static void refresh(HWND window, int changed) {
    if (!changed) return;
    dirty = 1;
    InvalidateRect(window, NULL, FALSE);
}

static void caption_state(HWND window, int hot) {
    if (hot < 0 || (caption_down && caption_down != hot)) hot = 0;
    refresh(window, demo_caption(hot, caption_down == hot ? hot : 0, IsZoomed(window), 0, 0));
}

static void cancel_press(HWND window) {
    int captured = pressed || caption_down;
    pressed = caption_down = 0;
    caption_state(window, 0);
    refresh(window, demo_cancel());
    if (captured && GetCapture() == window) ReleaseCapture();
}

/* Keep the native sizing loop, caption drag, system menu and Snap hit codes.
 * All coordinates here refer to the same physical pixels as the DIB. */
static int hit_test(HWND window, LPARAM lp) {
    POINT p = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
    ScreenToClient(window, &p);
    if (!IsZoomed(window)) {
        int b = MulDiv(5, dpi, 96);
        int left = p.x < b, right = p.x >= canvas_w - b;
        if (p.y < b) return left ? HTTOPLEFT : right ? HTTOPRIGHT : HTTOP;
        if (p.y >= canvas_h - b) return left ? HTBOTTOMLEFT : right ? HTBOTTOMRIGHT : HTBOTTOM;
        if (left || right) return left ? HTLEFT : HTRIGHT;
    }
    switch (demo_caption_hit(p.x, p.y)) {
    case -1: return HTCAPTION;
    case 1: return HTCLOSE;
    case 2: return HTMAXBUTTON;
    case 3: return HTMINBUTTON;
    default: return HTCLIENT;
    }
}

static int caption_button(WPARAM hit) {
    return hit == HTCLOSE ? 1 : hit == HTMAXBUTTON ? 2 : hit == HTMINBUTTON ? 3 : 0;
}

static void caption_release(HWND window, int hit) {
    int which = caption_down;
    caption_down = 0;
    caption_state(window, 0);
    if (GetCapture() == window) ReleaseCapture();
    if (which && which == hit) {
        WPARAM action = which == 1 ? SC_CLOSE : which == 3 ? SC_MINIMIZE :
                        IsZoomed(window) ? SC_RESTORE : SC_MAXIMIZE;
        SendMessageW(window, WM_SYSCOMMAND, action, 0);
    }
}

/* WM_GETMINMAXINFO limits each edge. WM_SIZING also constrains the
 * product when one side is dragged on a very large desktop. */
static void sizing_limits(MINMAXINFO *limits, WPARAM edge, RECT *drag) {
    if (limits) {
        limits->ptMinTrackSize.x = MulDiv(DEMO_MIN_WIDTH, dpi, 96);
        limits->ptMinTrackSize.y = MulDiv(DEMO_MIN_HEIGHT, dpi, 96);
        if (limits->ptMaxTrackSize.x > MAX_SIDE) limits->ptMaxTrackSize.x = MAX_SIDE;
        if (limits->ptMaxTrackSize.y > MAX_SIDE) limits->ptMaxTrackSize.y = MAX_SIDE;
        return;
    }
    int w = drag->right - drag->left, h = drag->bottom - drag->top;
    if (w < 1 || h < 1 || w <= MAX_PIXELS / h) return;
    if (edge == WMSZ_LEFT || edge == WMSZ_RIGHT) {
        int width = MAX_PIXELS / h;
        if (edge == WMSZ_LEFT) drag->left = drag->right - width;
        else drag->right = drag->left + width;
    } else {
        int height = MAX_PIXELS / w;
        if (edge == WMSZ_TOP || edge == WMSZ_TOPLEFT || edge == WMSZ_TOPRIGHT)
            drag->top = drag->bottom - height;
        else drag->bottom = drag->top + height;
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_NCCALCSIZE:
        /* A maximized WS_THICKFRAME extends beyond the monitor work area.
         * Exclude that overhang only when zoomed, including on secondary displays. */
        if (IsZoomed(window) && !IsIconic(window)) {
            RECT *r = (RECT *)lp, visible;
            MONITORINFO mi = {0};
            mi.cbSize = sizeof mi;
            if (GetMonitorInfoW(MonitorFromRect(r, MONITOR_DEFAULTTONEAREST), &mi) &&
                IntersectRect(&visible, r, &mi.rcWork)) *r = visible;
        }
        return 0;
    case WM_NCACTIVATE:
        return DefWindowProcW(window, msg, wp, -1);
    case WM_NCHITTEST:
        if (ready) return hit_test(window, lp);
        break;
    case WM_NCMOUSEMOVE:
        if (!tracking_nc) {
            TRACKMOUSEEVENT request = {sizeof request, TME_LEAVE | TME_NONCLIENT, window, 0};
            tracking_nc = TrackMouseEvent(&request);
        }
        caption_state(window, caption_button(wp));
        if (caption_button(wp)) return 0;
        break;
    case WM_NCMOUSELEAVE:
        tracking_nc = 0;
        if (!caption_down) caption_state(window, 0);
        break;
    case WM_NCLBUTTONDBLCLK:
    case WM_NCLBUTTONDOWN:
        if (caption_button(wp)) {
            SetFocus(window);
            SetCapture(window);
            caption_down = caption_button(wp);
            caption_state(window, caption_down);
            return 0;
        }
        break;
    case WM_NCLBUTTONUP:
        if (caption_down) {
            caption_release(window, caption_button(wp));
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_TIMER:
        if (wp == FRAME_TIMER && animating) refresh(window, 1);
        return 0;
    case WM_GETMINMAXINFO:
        sizing_limits((MINMAXINFO *)lp, 0, NULL);
        return 0;
    case WM_SIZING:
        sizing_limits(NULL, wp, (RECT *)lp);
        return TRUE;
    case WM_DPICHANGED: {
        const RECT *r = (const RECT *)lp;
        dpi = LOWORD(wp);
        SetWindowPos(window, NULL, r->left, r->top, r->right - r->left,
                     r->bottom - r->top, SWP_NOACTIVATE | SWP_NOZORDER);
        /* An unchanged client size can still have a different DPI. */
        if (ready && !IsIconic(window)) {
            resize_client(window);
            refresh(window, 1);
        }
        return 0;
    }
    case WM_SIZE:
        if (wp == SIZE_MINIMIZED) stop_frames(window);
        else if (ready) {
            resize_client(window);
            caption_state(window, 0);
            refresh(window, 1);
        }
        return 0;
    case WM_SETTINGCHANGE:
    case WM_DWMCOMPOSITIONCHANGED:
        if (ready) {
            configure_backdrop(window, demo_desktop());
            refresh(window, 1);
        }
        break;
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(window, &paint);
        if (ready && !IsIconic(window) && resize_client(window)) {
            render(window);
            if (!BitBlt(dc, 0, 0, canvas_w, canvas_h, surface, 0, 0, SRCCOPY))
                failed = 1;
        } else {
            stop_frames(window);
            FillRect(dc, &paint.rcPaint, GetSysColorBrush(COLOR_WINDOW));
            if (bitmap) BitBlt(dc, 0, 0, canvas_w, canvas_h, surface, 0, 0, SRCCOPY);
        }
        EndPaint(window, &paint);
        return 0;
    }
    case WM_MOUSEMOVE:
        if (caption_down) {
            caption_state(window, demo_caption_hit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)));
            return 0;
        }
        if (!tracking) {
            TRACKMOUSEEVENT request = { sizeof request, TME_LEAVE, window, 0 };
            tracking = TrackMouseEvent(&request);
        }
        refresh(window, demo_pointer(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), pressed));
        return 0;
    case WM_MOUSELEAVE:
        tracking = 0;
        if (!pressed) refresh(window, demo_pointer(-1, -1, 0));
        return 0;
    case WM_LBUTTONDBLCLK:
    case WM_LBUTTONDOWN:
        SetFocus(window);
        SetCapture(window);
        pressed = 1;
        refresh(window, demo_pointer(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 1));
        return 0;
    case WM_LBUTTONUP:
        if (caption_down) {
            caption_release(window, demo_caption_hit(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)));
        } else if (pressed) {
            pressed = 0;
            refresh(window, demo_pointer(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), 0));
            if (GetCapture() == window) ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (pressed || caption_down) cancel_press(window);
        break;
    case WM_KILLFOCUS:
    case WM_CANCELMODE:
        cancel_press(window);
        break;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) { DestroyWindow(window); return 0; }
        if (wp == VK_TAB || wp == VK_RETURN || wp == VK_SPACE ||
            wp == VK_LEFT || wp == VK_RIGHT) {
            int key = (int)wp;
            if (key == VK_TAB && GetKeyState(VK_SHIFT) < 0) key = -key;
            refresh(window, demo_key(key));
            return 0;
        }
        break;
    case WM_DESTROY:
        ready = 0;
        stop_frames(window);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, msg, wp, lp);
}

static int run_window(HINSTANCE instance, int show, int initial) {
    WNDCLASSW wc = {0};
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.lpszClassName = L"aUILib.MaterialStudio";
    if (!RegisterClassW(&wc)) return 1;
    DWORD style = WS_OVERLAPPEDWINDOW;
    RECT work;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0)) return 1;
    int w = MulDiv(DEMO_WIDTH, dpi, 96), h = MulDiv(DEMO_HEIGHT, dpi, 96);
    if (w > work.right - work.left) w = work.right - work.left;
    if (h > work.bottom - work.top) h = work.bottom - work.top;
    int x = work.left + (work.right - work.left - w) / 2;
    int y = work.top + (work.bottom - work.top - h) / 2;
    HWND window = CreateWindowExW(0, wc.lpszClassName, L"aUILib  /  Material Studio",
                                  style, x, y, w, h, NULL, NULL, instance, NULL);
    if (!window) return 1;
    UINT actual = window_dpi ? window_dpi(window) : 0;
    if (actual) dpi = (int)actual;
    if (!resize_client(window)) {
        DestroyWindow(window);
        return 1;
    }
    configure_backdrop(window, initial);
    ready = 1;
    ShowWindow(window, show);
    MSG msg;
    int status;
    while ((status = GetMessageW(&msg, NULL, 0, 0)) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return status < 0 || failed;
}

/* Probe the real composition API on a disposable, never-shown top-level
 * window. Acceptance does not guarantee visual effects under every policy. */
static int probe_backdrop(HINSTANCE instance) {
    HWND probe = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW,
                                  0, 0, 160, 100, NULL, NULL, instance, NULL);
    if (!probe) return 1;
    BOOL enabled = aui_win32_backdrop(probe, TRUE);
    DestroyWindow(probe);
    return enabled ? 0 : 3;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR args, int show) {
    (void)previous;
    (void)args;
    init_dpi();
    int argc, result = 1;
    WCHAR **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return 1;
    if (argc == 2 && !lstrcmpW(argv[1], L"--probe")) {
        LocalFree(argv);
        return probe_backdrop(instance);
    }
    if (init_surface()) {
        demo_init();
        int local = argc == 2 && !lstrcmpW(argv[1], L"--local");
        if (argc == 1 || local || (argc == 2 && !lstrcmpW(argv[1], L"--desktop"))) {
            result = run_window(instance, show, !local);
        } else if ((argc == 2 && !lstrcmpW(argv[1], L"--smoke")) ||
                   (argc == 3 && !lstrcmpW(argv[1], L"--snapshot"))) {
            if (resize_surface(DEMO_WIDTH, DEMO_HEIGHT, 96)) {
                demo_set_desktop(0, 0);
                render(NULL);
                result = failed || (argc == 3 && !save_bitmap(argv[2]));
            }
        } else {
            result = 2;
        }
    }
    demo_dispose();
    free_surface();
    LocalFree(argv);
    return result;
}

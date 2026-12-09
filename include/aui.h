#ifndef AUILIB_H
#define AUILIB_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Immutable per-build policy. The window host applies these preferences. */
enum { AUI_LAYOUT_SYSTEM, AUI_LAYOUT_FLOATING, AUI_LAYOUT_TILED };
typedef struct {
    int handoff_window_controls, open_window, initial_layout, transparent;
} AuiManifest;
const AuiManifest *aui_manifest(void);

/* Opaque 0xFFRRGGBB canvas, positive stride in pixels. Geometry in pixels.
 * Dimensions and coordinate magnitudes must not exceed 16384. */
typedef struct { uint32_t *pixels; int width, height, stride; } AuiSurface;
typedef struct { int x, y, w, h; } AuiRect;

/* Fixed-cell bitmap font. rows has count * height entries, bit 0 at left.
 * Byte-indexed glyphs, NUL terminated. Missing glyphs advance as blanks.
 * Foreground is copied as premultiplied ARGB. Returns cells visited. */
typedef struct {
    const uint32_t *rows;
    int width, height, first, count, advance;
    uint32_t argb;
} AuiBitmapFont;
int aui_bitmap_text(const AuiSurface *surface,const AuiRect *clip,
                    const char *text,const AuiBitmapFont *font);

void aui_round(const AuiSurface *surface, const AuiRect *rect, int radius, uint32_t argb);
/* One separable box pass, packed rows, edge replication. Scratch holds w*h
 * pixels, disjoint from pixels. Radius <= 0 skips, > 64 clamps to 64. */
void aui_blur(uint32_t *pixels, uint32_t *scratch, int width, int height, int radius);

/* Use two nonoverlapping w*h scratch buffers, distinct from the canvas.
 * The panel must fit entirely inside the surface. Returns 1 on success. */
int aui_glass(const AuiSurface *surface, const AuiRect *panel, int corner,
              int blur, uint32_t tint, uint32_t *layer, uint32_t *scratch);

enum { AUI_BUTTON = 1, AUI_SWITCH, AUI_SLIDER, AUI_CHECKBOX, AUI_RADIO };
enum { AUI_TAB = 9, AUI_BACKTAB = -9, AUI_ENTER = 13, AUI_SPACE = 32,
       AUI_LEFT = 37, AUI_RIGHT = 39 };
typedef struct { AuiRect bounds; int kind, value; } AuiControl;
/* Checkbox values are 0/1. Adjacent radio controls form one exclusive
 * group. Separate groups with another control or separate event arrays. */
/* Zero-initialize once. Indices are one-based. Zero means no target. */
typedef struct { int hot, active, focus, down; } AuiInput;
typedef struct { int x, y, down, key; } AuiEvent;
/* Pointer events use key=0. For key events the pointer fields are ignored.
 * Returns the one-based activated/changed index or 0. Slider range 0..100. */
int aui_event(AuiInput *input, AuiControl *controls, int count, const AuiEvent *event);

typedef struct { uint32_t accent, hover, pressed, track, thumb, focus; } AuiTheme;
/* Optional read-only build palette. Hosts can still pass a custom theme. */
const AuiTheme *aui_theme(void);
/* Paint one control. Text is drawn by the host after this call. */
void aui_paint(const AuiSurface *surface, const AuiControl *control,
               const AuiTheme *theme, int state);
/* Bounds and input are physical pixels. DPI only scales internal metrics
 * (thumb, inset, focus ring, corner radii). Legacy entry points use 96. */
void aui_paint_dpi(const AuiSurface*, const AuiControl*, const AuiTheme*, int state, int dpi);
int aui_event_dpi(AuiInput*, AuiControl*, int count, const AuiEvent*, int dpi);
/* With AUI_SWITCH_TWEEN pass a presentation copy of a switch whose value
 * is the 0..1000 knob position. Keep the logical control at 0 or 1. */
enum { AUI_HOT = 1, AUI_PRESSED = 2, AUI_FOCUSED = 4, AUI_SWITCH_TWEEN = 8 };

typedef struct { int value, start, target; unsigned elapsed; } AuiMotion;
/* Zero-init, or call with duration=0 to set the initial value. Smoothstep
 * in 0..1000. Returns 1 while more frames are needed. Retargeting starts
 * at the displayed value. Use a monotonic delta, not an absolute clock. */
int aui_animate(AuiMotion *motion, int target, unsigned delta_ms, unsigned duration_ms);
/* Packed ARGB pixels. Weight is the amount of source, clamped to 0..256. */
void aui_crossfade(uint32_t *dst, const uint32_t *src, int count, int weight);
/* Reconstruct a premultiplied layer from the same drawing made over
 * black and over white. Replaces the white pass. Ignores both alpha bytes.
 * All drawing must use identical colors/geometry on both opaque mattes. */
void aui_matte(uint32_t *white, const uint32_t *black, int count);

#ifdef __cplusplus
}
#endif
#endif
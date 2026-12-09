#ifndef AUI_DEMO_H
#define AUI_DEMO_H
#include <stdint.h>
#define DEMO_WIDTH 880
#define DEMO_HEIGHT 560
#define DEMO_MIN_WIDTH 400
#define DEMO_MIN_HEIGHT 460
/* Physical pixels, 96 DPI baseline. Failure leaves the old layout intact. */
int demo_resize(int width,int height,int dpi);
void demo_dispose(void);
/* Custom chrome spans the whole surface. Hit result is -1 for drag, 0 for
 * content, or 1..4 for close, restore/maximize, minimize and tile/float. */
int demo_caption_hit(int x,int y);
int demo_caption(int hot,int pressed,int maximized,int tiling,int failed);
void demo_fullscreen(int enabled);
void demo_init(void);
/* Set at startup and when compositor availability changes. */
void demo_set_desktop(int available, int initial);
int demo_desktop(void);
/* Advance motion from a monotonic host clock. Nonzero requests another frame. */
int demo_tick(unsigned elapsed_ms);
/* Call after host text has been flushed. Result is premultiplied ARGB. */
void demo_finish(uint32_t *pixels);
int demo_pointer(int x, int y, int down);
int demo_key(int key);
int demo_cancel(void);
void demo_render(uint32_t *pixels);
void host_flush(void);
void host_text(int x, int top, int size, int weight, uint32_t rgb, const char *text);
#endif
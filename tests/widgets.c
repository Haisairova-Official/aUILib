#include "aui_widgets.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
static void layouts(void) {
  AuiBox b = {{3, 7, 101, 30}, 3, 0};
  AuiSlot slots[] = {{10, 0, {0}}, {5, 1, {0}}, {5, 2, {0}}};
  assert(aui_box(&b, slots, 3));
  assert(slots[0].rect.x == 3 && slots[0].rect.w == 10);
  assert(slots[1].rect.x == 16 && slots[1].rect.w == 30);
  assert(slots[2].rect.x == 49 && slots[2].rect.w == 55);
  b.vertical = 1;
  b.bounds.h = 101;
  assert(aui_box(&b, slots, 3) && slots[2].rect.y == 53);
  b.bounds.h = 25;
  assert(!aui_box(&b, slots, 3) && slots[2].rect.y == 53);
  AuiGrid grid = {{5, 7, 104, 52}, 3, 2, 2};
  AuiRect r;
  assert(aui_grid_cell(&grid, 0, &r) && r.w == 34 && r.h == 25);
  assert(aui_grid_cell(&grid, 5, &r) && r.x + r.w == 109 && r.y + r.h == 59);
  assert(!aui_grid_cell(&grid, -1, &r) && !aui_grid_cell(&grid, 6, &r));
}
static void windows(void) {
  assert(aui_focus_next(0, 5, 0) == -1);
  assert(aui_focus_next(0x2f, 3, 0) == 5);
  assert(aui_focus_next(0x2f, 5, 1) == 3);
  assert(aui_focus_next(1ull << 63, -1, 1) == 63);
  AuiFrame f = {400, 300, 4, 200, 50};
  int expected[3][3] = {{2, 3, 4}, {9, 0, 5}, {8, 7, 6}};
  for (int y = 0; y < 3; y++)
    for (int x = 0; x < 3; x++)
      assert(aui_frame_hit(&f,
                           x == 0   ? 0
                           : x == 1 ? 230
                                    : 399,
                           y == 0   ? 0
                           : y == 1 ? 150
                                    : 299) == expected[y][x]);
  assert(aui_frame_hit(&f, 30, 30) == AUI_DRAG);
  assert(aui_frame_hit(&f, 400, 30) == AUI_CLIENT);
  AuiRect c[4];
  AuiCaption cap = {400, 8, 44, 40, 98, 7};
  assert(aui_caption_layout(&cap, c) == 4);
  assert(aui_hit(c, 4, 399, 10) == 1 && aui_hit(c, 4, 160, 20) == 0 &&
         aui_hit(c, 4, 180, 20) == 4);
  cap.toggleWidth = 0;
  assert(aui_caption_layout(&cap, c) == 3 && !c[3].w);
}
static void controls(void) {
  AuiInput in = {.focus = 1};
  AuiControl ui[] = {{{0, 0, 20, 20}, AUI_CHECKBOX, 0},
                     {{20, 0, 20, 20}, AUI_RADIO, 1},
                     {{40, 0, 20, 20}, AUI_RADIO, 0},
                     {{60, 0, 20, 20}, AUI_BUTTON, 0},
                     {{80, 0, 20, 20}, AUI_RADIO, 1}};
  AuiEvent enter = {0, 0, 0, AUI_ENTER};
  assert(aui_event_dpi(&in, ui, 5, &enter, 96) == 1 && ui[0].value);
  in.focus = 3;
  assert(aui_event_dpi(&in, ui, 5, &enter, 96) == 3);
  assert(!ui[1].value && ui[2].value && ui[4].value);
  assert(!aui_event_dpi(&in, ui, 5, &enter, 96));
  uint32_t p[100 * 50] = {0};
  AuiSurface canvas = {p, 100, 50, 100};
  AuiTheme t = {0xff3366cc, 0xff4477dd, 0xff113377,
                0xff333333, 0xffffffff, 0xffff00aa};
  for (int i = 0; i < 3; i++)
    aui_paint_dpi(&canvas, ui + i, &t, AUI_FOCUSED, 96);
  assert(p[10 * 100 + 50] == t.thumb && p[10 * 100 + 30] == t.track);
  assert(p[10 * 100 + 5] == t.thumb);
  AuiRect bar = {0, 25, 100, 6};
  aui_progress(&canvas, &bar, 500, &t);
  assert(p[28 * 100 + 20] == t.accent && p[28 * 100 + 80] == t.track);
  for (int i = 1; i <= 3; i++) {
    memset(p, 0, sizeof p);
    aui_caption_icon(&canvas, &ui[0].bounds, i, t.thumb);
    int count = 0;
    for (int j = 0; j < 5000; j++)
      count += p[j] != 0;
    assert(count > 0);
  }
  AuiScroll s = {0};
  assert(aui_viewport(&s, 100, 200, 20) == 10 && s.pos == 90);
  aui_scroll_by(&s, -10);
  assert(aui_viewport(&s, 110, 200, 20) == 10 && s.pos == 80);
  int n = INT_MAX - 1;
  assert(aui_step(&n, INT_MIN, INT_MAX, 7) && n == INT_MAX);
  assert(!aui_step(&n, 0, INT_MAX, 1));
  AuiSelect a = {0};
  assert(!aui_select(&a, 5, AUI_OPEN) && a.open);
  aui_select(&a, 5, AUI_NEXT);
  assert(a.highlight == 2);
  assert(aui_select(&a, 5, AUI_COMMIT) && a.selected == 2 && !a.open);
  aui_select(&a, 5, AUI_PREV);
  assert(a.highlight == 0);
  aui_select(&a, 5, AUI_CANCEL);
  assert(!a.open && a.selected == 2 && a.highlight == 2);
  assert(!aui_select(&a, 5, 1));
}
int main(void) {
  layouts();
  windows();
  controls();
  puts("widgets: layout, frame, focus, selection, paint, viewport OK");
}

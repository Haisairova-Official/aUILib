#include "aui_edit.h"
#include "aui_route.h"
#include <assert.h>
#include <stdio.h>
static int visited;
static int bubble(void *p, int id, const AuiMessage *m) {
  assert(m);
  visited = visited * 10 + id;
  return p != NULL;
}
int main(void) {
  AuiRoute s = {0};
  AuiNode nodes[] = {
      {{0, 0, 100, 80}, 0, 0, bubble, &s},
      {{10, 10, 120, 40}, 1, AUI_FOCUSABLE, bubble, NULL},
      {{15, 15, 10, 10}, 2, AUI_DISABLED | AUI_FOCUSABLE, bubble, NULL},
      {{0, 60, 50, 20}, 1, AUI_FOCUSABLE, bubble, &s}};
  AuiMessage e = {AUI_DOWN, 16, 17, 0, NULL};
  assert(aui_dispatch(&s, nodes, 4, &e) == 1 && visited == 21 &&
         s.capture == 2 && s.focus == 2);
  visited = 0;
  e.type = AUI_MOVE;
  e.x = 125;
  assert(aui_dispatch(&s, nodes, 4, &e) == 1 && !s.hot && visited == 21);
  e.type = AUI_UP;
  assert(aui_dispatch(&s, nodes, 4, &e) == 1 && !s.capture);
  e.type = AUI_KEY;
  e.value = AUI_TAB;
  aui_dispatch(&s, nodes, 4, &e);
  assert(s.focus == 4);
  e.value = AUI_BACKTAB;
  aui_dispatch(&s, nodes, 4, &e);
  assert(s.focus == 2);
  e.type = AUI_TEXT;
  e.text = "中";
  visited = 0;
  assert(aui_dispatch(&s, nodes, 4, &e) == 1 && visited == 21);
  nodes[0].flags = AUI_HIDDEN;
  assert(!aui_dispatch(&s, nodes, 4, &e) && !s.focus);
  nodes[0].flags = 0;
  nodes[1].parent = 2;
  e.type = AUI_DOWN;
  e.x = 20;
  assert(aui_dispatch(&s, nodes, 4, &e) == 1 && s.capture == 1);
  e.type = AUI_LOST;
  aui_dispatch(&s, nodes, 4, &e);
  assert(!s.capture && !s.focus && !s.hot);
  AuiScroll scroll = {0};
  AuiRect track = {0, 0, 100, 8};
  aui_scroll_range(&scroll, 1000, 200);
  assert(aui_hscroll_pointer(&scroll, &track, 4, 3, 1));
  aui_hscroll_pointer(&scroll, &track, 84, 3, 1);
  assert(scroll.pos == 800);
  aui_hscroll_pointer(&scroll, &track, 84, 3, 0);
  uint32_t data[800] = {0};
  AuiSurface surf = {data, 100, 8, 100};
  AuiTheme t = {.thumb = 0xff123456, .track = 0xff112233};
  aui_hscroll_paint(&surf, &scroll, &track, &t);
  assert(data[490] == t.thumb && data[420] == t.track);
  puts("route: capture, parent clipping, bubbling, focus and horizontal scroll "
       "OK");
}

#include "aui_edit.h"
#include <assert.h>
#include <limits.h>
#include <string.h>
int main(void) {
  AuiEdit e;
  char b[16];
  assert(aui_edit_init(&e, b, sizeof b));
  assert(aui_edit_insert(&e, "a中🙂z"));
  aui_edit_key(&e, AUI_EDIT_LEFT, 0);
  assert(e.caret == 8);
  aui_edit_key(&e, AUI_EDIT_LEFT, 1);
  assert(e.caret == 4);
  assert(!aui_edit_insert(&e, "abcdefghijklmnop") && !strcmp(b, "a中🙂z"));
  assert(aui_edit_insert(&e, "界") && !strcmp(b, "a中界z"));
  aui_edit_move(&e, 3, 0);
  assert(e.caret == 1);
  aui_edit_key(&e, AUI_EDIT_DELETE, 0);
  assert(!strcmp(b, "a界z"));
  aui_edit_key(&e, AUI_EDIT_END, 0);
  aui_edit_key(&e, AUI_EDIT_BACKSPACE, 0);
  aui_edit_key(&e, AUI_EDIT_BACKSPACE, 0);
  assert(!strcmp(b, "a"));
  aui_edit_key(&e, AUI_EDIT_ALL, 0);
  assert(!aui_edit_insert(&e, "\n") && !aui_edit_insert(&e, "\xf0\x81") &&
         !aui_edit_insert(&e, "\xed\xa0\x80"));
  assert(aui_edit_insert(&e, "") && !b[0]);
  aui_edit_reveal(&e, 150, 50);
  assert(e.offset == 101);
  aui_edit_reveal(&e, 0, 50);
  assert(!e.offset);
  AuiScroll s = {0};
  AuiRect track = {1, 2, 10, 100};
  aui_scroll_range(&s, 500, 100);
  AuiRect thumb;
  aui_scroll_thumb(&s, &track, &thumb);
  assert(thumb.h == 20);
  assert(aui_scroll_pointer(&s, &track, 4, 10, 1));
  aui_scroll_pointer(&s, &track, 40, 90, 1);
  assert(s.pos == 400);
  aui_scroll_pointer(&s, &track, 40, 90, 0);
  assert(!s.drag);
  aui_scroll_pointer(&s, &track, 5, 30, 1);
  assert(s.pos == 300);
  aui_scroll_by(&s, INT_MAX);
  assert(s.pos == 400);
  aui_scroll_range(&s, 5, 10);
  aui_scroll_thumb(&s, &track, &thumb);
  assert(!s.pos && !s.drag && !thumb.h);
  uint32_t pixels[80 * 40] = {0};
  AuiSurface surface = {pixels, 80, 40, 80};
  AuiTheme theme = {0xff123456, 0xff112233, 0,
                    0xff334455, 0xff556677, 0xff778899};
  AuiRect box = {0, 0, 68, 36}, inner = {6, 6, 54, 24};
  aui_edit_paint(&surface, &box, &inner, &e, 12, 3, 1, 1, &theme);
  assert(pixels[80 * 15 + 18] == theme.thumb);
  assert(pixels[80 * 15 + 12] == theme.hover);
  assert(pixels[80 * 15 + 22] == theme.accent);
  assert(pixels[80 * 15] == theme.focus);
  aui_edit_paint(&surface, &box, &inner, &e, 12, 3, 0, 1, &theme);
  assert(pixels[80 * 15 + 12] == theme.accent);
  assert(pixels[80 * 15] == theme.track);
  track = (AuiRect){70, 0, 8, 40};
  aui_scroll_range(&s, 80, 40);
  aui_scroll_paint(&surface, &s, &track, &theme);
  assert(pixels[80 * 10 + 74] == theme.thumb);
  assert(pixels[80 * 30 + 74] == theme.track);
  return 0;
}

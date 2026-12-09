#include "aui_widgets.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
  AuiEdit e;
  char b[64];
  aui_edit_init(&e, b, sizeof b);
  assert(!aui_edit_insert(&e, "a\nb"));
  assert(aui_edit_insert_lines(&e, "中a\n🙂b\n\t"));
  aui_edit_line_key(&e, AUI_LINE_UP, 0);
  assert(e.caret == 9);
  aui_edit_line_key(&e, AUI_LINE_UP, 0);
  assert(e.caret == 3);
  aui_edit_line_key(&e, AUI_LINE_END, 1);
  assert(e.caret == 4 && e.anchor == 3);
  aui_edit_line_key(&e, AUI_LINE_DOWN, 0);
  assert(e.caret == 10);
  aui_edit_line_key(&e, AUI_LINE_HOME, 0);
  assert(e.caret == 5);
  aui_edit_key(&e, AUI_EDIT_BACKSPACE, 0);
  assert(!strcmp(b, "中a🙂b\n\t"));
  AuiRect view = {10, 10, 100, 100}, anchor = {95, 80, 10, 20},
          r = {0, 0, 60, 50};
  assert(aui_popup(&view, &anchor, &r, 4) == -1 && r.x == 50 && r.y == 26);
  anchor.y = 12;
  r.w = 200;
  r.h = 120;
  assert(aui_popup(&view, &anchor, &r, 2) == 1 && r.w == 100 && r.h == 76);
  r = (AuiRect){0, 0, 20, 30};
  assert(aui_align(&view, &r, 1, 2) && r.x == 50 && r.y == 80);
  assert(aui_align(&view, &r, 3, 0) && r.w == 100 && r.y == 10);
  assert(aui_theme() != NULL);
  puts(
      "text: UTF-8 multiline movement, popup placement and stack alignment OK");
}

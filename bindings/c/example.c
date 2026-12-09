#include "aui_route.h"
#include "aui_widgets.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int on_click(void *data, int id, const AuiMessage *msg) {
  *(int *)data = id;
  return msg->type == AUI_DOWN;
}
int main(void) {
  uint32_t pixels[32 * 24], hash = 2166136261u;
  for (int i = 0; i < 32 * 24; i++)
    pixels[i] = 0xff101820;
  AuiSurface canvas = {pixels, 32, 24, 32};
  AuiRect rect = {3, 4, 25, 15};
  aui_round(&canvas, &rect, 6, 0xff36d9ba);
  for (int i = 0; i < 32 * 24; i++)
    hash = (hash ^ pixels[i]) * 16777619u;
  char buffer[64];
  AuiEdit editor;
  assert(aui_edit_init(&editor, buffer, sizeof buffer));
  assert(aui_edit_insert(&editor, "茶🙂"));
  aui_edit_key(&editor, AUI_EDIT_BACKSPACE, 0);
  assert(!strcmp(buffer, "茶") &&
         aui_focus_next(UINT64_C(1) << 63, -1, 0) == 63);
  int id = 0;
  AuiRoute route = {0};
  AuiNode node = {rect, 0, AUI_FOCUSABLE, on_click, &id};
  AuiMessage down = {AUI_DOWN, 5, 6, 0, NULL};
  assert(aui_dispatch(&route, &node, 1, &down) == 1 && id == 1);
  printf("%08x\n", hash);
}

#include "aui.hpp"
#include <cassert>
#include <cstdio>
int main() {
  aui::Canvas canvas(32, 24, 0xff101820);
  canvas.round({3, 4, 25, 15}, 6, 0xff36d9ba);
  uint32_t hash = 2166136261u;
  for (auto p : canvas.pixels())
    hash = (hash ^ p) * 16777619u;
  aui::Editor editor(64);
  assert(editor.insert("茶🙂"));
  editor.key(AUI_EDIT_BACKSPACE);
  assert(editor.text() == "茶" &&
         aui_focus_next(UINT64_C(1) << 63, -1, 0) == 63);
  std::printf("%08x\n", hash);
}

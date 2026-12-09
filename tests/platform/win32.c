/* Linux test harness. Invoke the assembly and mock OS functions with the
 * Microsoft x64 ABI, including the three stack arguments of RegGetValueW. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <uchar.h>
#define WIN __attribute__((ms_abi))
extern WIN int aui_win32_can_blur(void);
extern WIN int aui_win32_backdrop(void *, int);
static int composition = 1, contrast, transparency = 1, fail, frame, attr,
           calls;
static void *const hwnd = (void *)0x1234;
WIN int DwmIsCompositionEnabled(int *p) {
  *p = composition;
  return fail == 1 ? -1 : 0;
}
WIN int SystemParametersInfoW(unsigned code, unsigned size, unsigned *hc,
                              unsigned flags) {
  assert(code == 0x42 && size == 16 && hc[0] == 16 && hc[1] == 0 && flags == 0);
  hc[1] = contrast;
  return 1;
}
WIN int RegGetValueW(intptr_t key, const char16_t *path, const char16_t *value,
                     int mask, void *type, unsigned *result, unsigned *count) {
  const char16_t expected[] =
      u"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
  assert(key == -2147483647 && mask == 16 && type == NULL && *count == 4);
  assert(!memcmp(path, expected, sizeof expected) &&
         !memcmp(value, u"EnableTransparency", sizeof u"EnableTransparency"));
  *result = transparency;
  return fail == 2 ? 2 : 0;
}
WIN int DwmSetWindowAttribute(void *w, int type, const int *v, int size) {
  assert(w == hwnd && type == 38 && size == 4);
  calls++;
  attr = *v;
  return (attr == 3 ? fail == 3 : fail == 5) ? -1 : 0;
}
WIN int DwmExtendFrameIntoClientArea(void *w, const int *m) {
  assert(w == hwnd && m[0] == m[1] && m[1] == m[2] && m[2] == m[3]);
  calls++;
  frame = m[0];
  return (frame ? fail == 4 : fail == 6) ? -1 : 0;
}
int main(void) {
  assert(!aui_win32_backdrop(NULL, 1) && !calls);
  composition = 0;
  assert(!aui_win32_can_blur());
  composition = 1;
  contrast = 1;
  assert(!aui_win32_can_blur());
  contrast = 0;
  transparency = 0;
  assert(!aui_win32_can_blur());
  fail = 2;
  assert(aui_win32_can_blur());
  transparency = 1;
  fail = 0;
  assert(aui_win32_backdrop(hwnd, 1) && frame == -1 && attr == 3);
  assert(aui_win32_backdrop(hwnd, 0) && frame == 0 && attr == 1);
  for (fail = 1; fail <= 6; fail++) {
    if (fail == 2)
      continue;
    calls = 0;
    assert(!aui_win32_backdrop(hwnd, fail < 5) && attr == 1 && !frame &&
           calls >= 2);
  }
  puts("Win64 ABI: DWM, accessibility, transparency and rollback OK (mock)");
}

/* C header ABI check. Freestanding clang needs no Apple SDK for these types. */
#include <stddef.h>
#include "aui_ios_host.h"
_Static_assert(sizeof(AuiIosLayout) == 28 && offsetof(AuiIosLayout, top) == 12, "layout");
_Static_assert(sizeof(AuiIosText) == 36 && offsetof(AuiIosText, caret) == 20, "text");
_Static_assert(sizeof(AuiTouchEvent) == 24 && offsetof(AuiTouchEvent, slop) == 20, "touch");
_Static_assert(sizeof(AuiSurface) == 24 && offsetof(AuiSurface, stride) == 16, "surface");
_Static_assert(AUI_IOS_LAYOUT == 1 && AUI_IOS_DRAW == 2 && AUI_IOS_TOUCH == 3, "canvas");
_Static_assert(AUI_IOS_ACTIVE == 4 && AUI_IOS_LOW_MEMORY == 8 && AUI_IOS_TEXT == 9, "events");
_Static_assert(AUI_TOUCH_DOWN == 1 && AUI_TOUCH_CANCEL_ALL == 5, "touch kinds");

/* Compile against the selected SDK sysroot, not test stubs. */
#include <android/native_activity.h>
#include <android/native_window.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <stddef.h>
#include "aui_android_host.h"
#define AT(t, f, n) _Static_assert(offsetof(t, f) == n, #t "." #f)
#define CB(f, n) AT(ANativeActivityCallbacks, f, 8 * (n))
AT(ANativeActivity, callbacks, 0);
AT(ANativeActivity, instance, 56);
CB(onStart, 0);
CB(onResume, 1);
CB(onSaveInstanceState, 2);
CB(onPause, 3);
CB(onStop, 4);
CB(onDestroy, 5);
CB(onWindowFocusChanged, 6);
CB(onNativeWindowCreated, 7);
CB(onNativeWindowResized, 8);
CB(onNativeWindowRedrawNeeded, 9);
CB(onNativeWindowDestroyed, 10);
CB(onInputQueueCreated, 11);
CB(onInputQueueDestroyed, 12);
CB(onContentRectChanged, 13);
CB(onConfigurationChanged, 14);
CB(onLowMemory, 15);
_Static_assert(sizeof(ANativeWindow_Buffer) == 48, "NDK buffer ABI");
AT(ANativeWindow_Buffer, width, 0);
AT(ANativeWindow_Buffer, height, 4);
AT(ANativeWindow_Buffer, stride, 8);
AT(ANativeWindow_Buffer, format, 12);
AT(ANativeWindow_Buffer, bits, 16);
_Static_assert(sizeof(ARect) == sizeof(AuiAndroidContent), "content ABI");
_Static_assert(sizeof(AuiTouchEvent) == 24 && sizeof(AuiSurface) == 24, "aUI ABI");
_Static_assert(WINDOW_FORMAT_RGBA_8888 == 1 && WINDOW_FORMAT_RGBX_8888 == 2 &&
               WINDOW_FORMAT_RGB_565 == 4, "window formats");
_Static_assert(AKEYCODE_BACK == 4 && AKEY_EVENT_FLAG_CANCELED == 32, "back key");
_Static_assert(AINPUT_EVENT_TYPE_KEY == 1 && AINPUT_EVENT_TYPE_MOTION == 2 &&
               AMOTION_EVENT_ACTION_DOWN == 0 && AMOTION_EVENT_ACTION_UP == 1 &&
               AMOTION_EVENT_ACTION_MOVE == 2 && AMOTION_EVENT_ACTION_CANCEL == 3 &&
               AMOTION_EVENT_ACTION_POINTER_DOWN == 5 && AMOTION_EVENT_ACTION_POINTER_UP == 6 &&
               AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT == 8, "touch ABI");

#ifndef AUI_WIN32_H
#define AUI_WIN32_H
/* Win32 adapter. Link dwmapi, user32 and advapi32. A top-level window
 * should paint premultiplied BGRA into its extended frame with SRCCOPY.
 * Reapply on WM_DWMCOMPOSITIONCHANGED and WM_SETTINGCHANGE. */
#include <windows.h>
#include <dwmapi.h>

#ifdef __cplusplus
extern "C" {
#endif
BOOL aui_win32_can_blur(void);
BOOL aui_win32_backdrop(HWND window, BOOL enable);
#ifdef __cplusplus
}
#endif
#endif

#ifndef AUI_WIN32_H
#define AUI_WIN32_H
/* Win32 adapter. Link dwmapi, user32 and advapi32. A top-level window
 * should paint premultiplied BGRA into its extended frame with SRCCOPY.
 * Reapply on WM_DWMCOMPOSITIONCHANGED and WM_SETTINGCHANGE. */
#include <windows.h>
#include <dwmapi.h>

static inline BOOL aui_win32_can_blur(void) {
    BOOL enabled = FALSE;
    HIGHCONTRASTW hc = {sizeof hc, 0, NULL};
    if (FAILED(DwmIsCompositionEnabled(&enabled)) || !enabled) return FALSE;
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) &&
        (hc.dwFlags & HCF_HIGHCONTRASTON)) return FALSE;
    DWORD transparency = 1, bytes = sizeof transparency;
    if (RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"EnableTransparency", RRF_RT_REG_DWORD, NULL, &transparency, &bytes)
        == ERROR_SUCCESS && !transparency) return FALSE;
    return TRUE;
}

/* Returns TRUE only when the requested mode is accepted. Roll back both
 * properties on any failure: never leave transparent pixels on plain GDI. */
static inline BOOL aui_win32_backdrop(HWND window, BOOL enable) {
    const DWORD type = 38; /* DWMWA_SYSTEMBACKDROP_TYPE, Windows 11 build 22621 */
    const DWORD acrylic = 3, none = 1; /* TRANSIENTWINDOW, NONE */
    const MARGINS glass = {-1, -1, -1, -1}, normal = {0, 0, 0, 0};
    if (!window) return FALSE;
    if (enable && aui_win32_can_blur() &&
        SUCCEEDED(DwmSetWindowAttribute(window, type, &acrylic, sizeof acrylic)) &&
        SUCCEEDED(DwmExtendFrameIntoClientArea(window, &glass))) return TRUE;
    HRESULT frame = DwmExtendFrameIntoClientArea(window, &normal);
    HRESULT effect = DwmSetWindowAttribute(window, type, &none, sizeof none);
    return !enable && SUCCEEDED(frame) && SUCCEEDED(effect);
}
#endif

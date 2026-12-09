#ifndef AUI_IOS_HOST_H
#define AUI_IOS_HOST_H
#include "aui_ios.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Optional strong symbol in the application. The context is the original
 * pointer from create. All callbacks run on the main thread. Do not retain
 * the transient payload. DRAW receives an AuiSurface and paints the full
 * opaque 0xFFRRGGBB image. LAYOUT gets AuiIosLayout in pixels and TOUCH an
 * AuiTouchEvent. TEXT identifies a borrowed field to snapshot. Other events
 * have NULL payload. Request another frame via aui_ios_redraw. */
void aui_ios_event(void *canvas, void *context, int event, void *payload);
#ifdef __cplusplus
}
#endif
#endif

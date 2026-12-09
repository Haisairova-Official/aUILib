#ifndef AUI_DECORATION_H
#define AUI_DECORATION_H
#include "aui_native.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Optional Wayland toplevel decoration negotiation. AUTO is the default
 * when wldecoration is selected. CLIENT requests application decoration.
 * HANDOFF keeps the legacy host policy even without server decorations.
 * A compositor's configured mode always prevails over a preference. */
enum { AUI_DECOR_QUERY=-1, AUI_DECOR_AUTO=0, AUI_DECOR_CLIENT=1, AUI_DECOR_HANDOFF=2 };
enum { AUI_DECOR_DRAW=1, AUI_DECOR_SERVER=2, AUI_DECOR_MAXIMIZED=4,
       AUI_DECOR_FULLSCREEN=8, AUI_DECOR_ACTIVE=16, AUI_DECOR_PROTOCOL=32,
       AUI_DECOR_WAITING=64 };
/* Returns -1 for invalid arguments and popup roles. Otherwise returns a
 * bit mask of the last acknowledged configure. Only draw and hit-test
 * client controls when DRAW is set. Re-query on every RESIZE. A request
 * can take effect asynchronously. WAITING means no initial mode yet. */
int aui_window_decoration(void *window, int policy);
#ifdef __cplusplus
}
#endif
#endif

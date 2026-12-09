/* Same NativeActivity / ANativeWindow path as the form. No controls. */
#include "aui_android_host.h"
intptr_t aui_android_event(void *a, int event, void *payload, size_t bytes) {
    (void)a;
    (void)bytes;
    if (event == AUI_ANDROID_DRAW) {
        const AuiSurface *s = payload;
        for (int y=0; y<s->height; ++y)
            for (int x=0; x<s->width; ++x)
                s->pixels[y*s->stride+x]=0xff172e38;
    }
    return 0;
}

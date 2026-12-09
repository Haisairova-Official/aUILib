/* Write identical, pointer-free event traces and pixel frames on every CPU. */
#include "aui.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static unsigned seed = 0x14a7;
static unsigned next(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}
static void emit(const void *p, size_t n) {
    assert(fwrite(p, 1, n, stdout) == n);
}

int main(void) {
    const int keys[] = {0,0,0,0,0,9,-9,13,32,37,39,0x102};
    const int dpis[] = {INT_MIN,-1,0,48,49,72,96,120,144,168,192,767,768,769,INT_MAX};
    AuiControl ui[9];
    AuiInput state = {0};
    int kinds[] = {1,2,3,4,5,5,5,1,5};
    for (int i=0; i<9; i++)
        ui[i]=(AuiControl){{(i%3)*17-2,(i/3)*16,22,19},kinds[i],0};
    for (int i=0; i<20000; i++) {
        int n = i%127 == 0 ? 0 : i%13 == 0 ? 3 : 9;
        AuiEvent ev;
        ev.x = (int)(next()%80)-12;
        ev.y = (int)(next()%65)-6;
        ev.down = next()&1;
        ev.key = keys[next()%12];
        int result = aui_event_dpi(&state, ui, n, &ev, dpis[i%15]);
        emit(&result, sizeof result);
        emit(&state, sizeof state);
        for (int j=0; j<9; j++) emit(&ui[j].value,sizeof(int));
    }
    /* Exercise both narrow and wide rectangles, translucent colours, animation,
     * focus, clamp endpoints and an unaligned (but u32-aligned) first pixel. */
    enum {W=67,H=43,S=73};
    uint32_t buf[S*H+2];
    AuiSurface dst = {buf+1,W,H,S};
    const AuiTheme palette = {0xff478abc,0x9234678a,0x4ad96ce0,0xe06088ca,0xff113366,0x9a2070a0};
    emit(aui_theme(),sizeof(AuiTheme));
    emit(aui_manifest(),sizeof(AuiManifest));
    for (int i=0; i<800; i++) {
        for (int p=0; p<S*H+2; ++p) buf[p]=0xff000000u|next();
        int k = i%5+1;
        AuiControl item = {{0,0,0,0},k,0};
        item.bounds.x = (int)(next()%25)-10;
        item.bounds.y = (int)(next()%21)-8;
        item.bounds.w = (int)(next()%81);
        item.bounds.h = (int)(next()%56);
        item.value = k==2 ? (int)(next()%1400)-200 :
                     k==3 ? (int)(next()%140)-20 : (int)(next()&1);
        int dpi = dpis[next()%15];
        int flags = (int)(next()&15);
        aui_paint_dpi(&dst,&item,&palette,flags,dpi);
        emit(buf,sizeof buf);
    }
    return ferror(stdout);
}

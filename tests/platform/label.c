/* Independent host for checking the optional Pango adapter on all CPUs. */
#include "aui_native.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    uint32_t pixels[96*48];
    AuiSurface s = {pixels,88,48,96};
    AuiRect r = {9,5,64,32}, size;
    AuiFont f = {NULL,19,500,0xffe05020,0};
    const char *text = "原生窗口 · aUILib";
    assert(!aui_text_measure(text,&f,NULL) && !aui_text_measure(NULL,&f,&size));
    assert(!aui_text_measure(text,NULL,&size));
    assert(aui_text_measure(text,&f,&size));
    assert(size.w>40 && size.h>0 && size.x==0 && size.y==0);
    for (int flags=0;flags<8;++flags) {
        memset(pixels,0,sizeof pixels);
        f.flags = flags;
        assert(aui_label(&s,&r,text,&f));
        int painted=0;
        for(int i=0;i<96*48;++i) if (pixels[i]) {
            assert(i%96>=9 && i%96<73 && i/96>=5 && i/96<37);
            unsigned p=pixels[i];
            assert(((p>>16)&255)>=((p>>8)&255) && ((p>>8)&255)>=(p&255));
            painted++;
        }
        assert(painted>0);
    }
    s.stride=80;
    assert(!aui_label(&s,&r,text,&f));
    s.stride=96;
    r.h=-1;
    assert(!aui_label(&s,&r,text,&f));
    f.size=16385;
    assert(!aui_text_measure(text,&f,&size));
    printf("Pango labels: %d x %d, clip, 8 flag combinations, RGBA and stride OK\n",size.w,size.h);
}

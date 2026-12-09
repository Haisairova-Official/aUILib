#include "aui.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static void timing(void) {
    AuiMotion m={0}, n={0};
    assert(aui_animate(&m,1000,0,180) && !m.value);
    for(int i=0;i<9;i++) assert(aui_animate(&m,1000,10,180));
    assert(aui_animate(&n,1000,90,180) && m.value==n.value && m.value==500);
    assert(aui_animate(&m,0,0,160) && m.value==500);
    assert(aui_animate(&m,0,80,160) && m.value==250);
    assert(!aui_animate(&m,0,UINT_MAX,160) && m.value==0);
    assert(!aui_animate(&m,2000,1,0) && m.value==1000);
    assert(!aui_animate(&m,-3,1,0) && m.value==0);
    assert(!aui_animate(&n,1000,90,180) && n.value==1000);
    assert(!aui_animate(&n,1000,0,180));
    assert(aui_animate(&n,0,UINT_MAX/2,UINT_MAX) && n.value==500);
    assert(!aui_animate(&n,0,UINT_MAX,UINT_MAX) && !n.value);
}

static void double_matte(void) {
    /* Non-multiple-of-four lengths and misaligned buffers exercise both
     * SSE and scalar paths. The high byte may have been clobbered by GDI. */
    uint32_t b[261], w[261], expected[261];
    for(int count=0;count<=257;count++) {
        for(int i=0;i<261;i++) {
            unsigned a=(i*73)&255;
            unsigned c=(a/2<<16)|(a<<8)|(a/3);
            b[i]=c|0x53000000;
            w[i]=(c+0x010101*(255-a))|0xab000000;
            expected[i]=i>=1 && i<=count ? c|(a<<24) : w[i];
        }
        aui_matte(w+1,b+1,count);
        assert(!memcmp(w,expected,sizeof w));
    }
}

static void crossfade(void) {
    uint32_t a[9], b[9], ref[9];
    for(int weight=-1;weight<=257;weight++) {
        int w=weight<0?0:weight>256?256:weight;
        for(unsigned i=0;i<9;i++) {
            a[i]=i*0x73931f81u;
            b[i]=~(i*0x269ec3u);
            ref[i]=0;
            for(int c=0;c<32;c+=8) {
                unsigned x=a[i]>>c&255, y=b[i]>>c&255;
                ref[i]|=((x*(256-w)+y*w+128)>>8)<<c;
            }
        }
        ref[0]=a[0]; ref[8]=a[8];
        aui_crossfade(a+1,b+1,7,weight);
        assert(!memcmp(a,ref,sizeof a));
    }
}
static void switch_position(void) {
    uint32_t p[48*24]={0};
    AuiSurface s={p,48,24,48};
    AuiTheme t={0xff0000ff,0,0,0xffff0000,0xffffffff,0};
    AuiControl c={{0,0,48,24},AUI_SWITCH,500};
    aui_paint(&s,&c,&t,AUI_SWITCH_TWEEN);
    assert(p[12*48+24]==t.thumb && p[12*48+8]==0xff800080);
    assert(p[12*48+40]==0xff800080);
}
int main(void) {
    timing();
    double_matte();
    crossfade();
    switch_position();
    puts("motion: easing, reversal, switch travel, crossfade and premultiplied alpha passed");
    return 0;
}

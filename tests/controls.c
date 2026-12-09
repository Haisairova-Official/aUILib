#include "aui.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiInput)==16 && sizeof(AuiControl)==24 && sizeof(AuiTheme)==24, "ABI");
_Static_assert(offsetof(AuiSurface, stride)==16 && sizeof(AuiEvent)==16, "ABI");
static AuiInput in;
static AuiControl ui[] = {
    {{0,0,50,24}, AUI_BUTTON, 0},
    {{0,32,44,24}, AUI_SWITCH, 0},
    {{0,60,118,24}, AUI_SLIDER, 0},
};
static int event(int x, int y, int down, int key) {
    AuiEvent e = {x,y,down,key};
    return aui_event(&in,ui,3,&e);
}
static int key(int k) { return event(0,0,0,k); }
static void test_input(void) {
    assert(!event(1,1,1,0) && in.active==1);
    assert(!event(1,35,0,0) && !ui[1].value && !in.active);
    assert(!event(49,23,1,0) && event(49,23,0,0)==1);
    assert(!event(50,24,1,0) && !event(1,1,0,0));
    assert(!event(0,32,1,0) && event(0,32,0,0)==2 && ui[1].value==1);
    assert(key(AUI_SPACE)==2 && !ui[1].value);
    assert(!key(AUI_TAB) && in.focus==3);
    assert(key(AUI_RIGHT)==3 && ui[2].value==5);
    assert(event(59,70,1,0)==3 && ui[2].value==50);
    assert(event(180,120,1,0)==3 && ui[2].value==100 && !in.hot);
    assert(!event(180,120,0,0) && !in.active && !in.down);
    assert(!key(AUI_RIGHT) && key(AUI_LEFT)==3 && ui[2].value==95);
    assert(!key(AUI_TAB) && in.focus==1 && key(AUI_ENTER)==1);
    assert(!key(AUI_BACKTAB) && in.focus==3);
    assert(!aui_event(&in,ui,0,NULL) && !in.focus);
}
static void test_paint(void) {
    uint32_t p[128*100];
    AuiSurface s={p,128,100,128};
    const AuiTheme t={0xff3366cc,0xff4477dd,0xff113377,0xff333333,0xffffffff,0xffff00aa};
    memset(p,0,sizeof p);
    for(int i=0;i<3;i++) aui_paint(&s,&ui[i],&t,AUI_HOT|AUI_FOCUSED);
    assert(p[12*128+25]==t.hover);
    assert(p[44*128+12]==t.thumb && p[44*128+32]==t.track);
    assert(p[72*128+25]==t.hover);
    ui[1].value=1;
    aui_paint(&s,&ui[1],&t,AUI_PRESSED);
    assert(p[44*128+12]==t.pressed && p[44*128+32]==t.thumb);
}
static void test_glass(void) {
    enum { STRIDE=61, W=41, H=29, N=W*H };
    uint32_t p[STRIDE*40], original[STRIDE*40], a[N], b[N], want[N];
    AuiSurface s={p,55,40,STRIDE};
    AuiRect r={6,4,W,H};
    for(int i=0;i<STRIDE*40;i++) p[i]=0xff000000u | (i*217733u & 0xffffffu);
    memcpy(original,p,sizeof p);
    for(int i=0;i<H;i++) memcpy(want+i*W,p+(i+4)*STRIDE+6,4*W);
    aui_blur(want,b,W,H,5);
    aui_blur(want,b,W,H,5);
    assert(aui_glass(&s,&r,9,5,0,a,b)==1);
    for(int i=0;i<STRIDE*40;i++){
        int x=i%STRIDE-6, y=i/STRIDE-4;
        if(x<0 || y<0 || x>=W || y>=H || (!x && !y)) assert(p[i]==original[i]);
        else if(x>=9 && x<W-9) assert(p[i]==want[y*W+x]);
    }
    assert(aui_glass(&s,&r,0,0,0xff120034,a,b)==1);
    assert(p[4*STRIDE+6]==0xff120034);
    assert(!aui_glass(&s,&r,0,0,0,a,a));
    r.x=-1;
    assert(!aui_glass(&s,&r,0,5,0,a,b));
    r.x=20;
    assert(!aui_glass(&s,&r,0,5,0,a,b));
}
int main(void) {
    test_input();
    test_paint();
    test_glass();
    puts("controls: pointer capture, keyboard, paint and glass compositing passed");
    return 0;
}

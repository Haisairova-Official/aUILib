/* Exercise actual painted pixels and pointer capture in physical coordinates. */
#include "aui.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { W=480, H=272 };
static uint32_t pixels[W*H], legacy[W*H];
static const AuiSurface frame={pixels,W,H,W};
static const AuiTheme colors={0xff4499ee,0xff4477dd,0xff006688,
                              0xff222222,0xffffffff,0xffff0000};

static void check_dpi(int dpi, int radius, int ring, int pad) {
    /* A 100-pixel travel makes each value exactly one physical pixel. */
    AuiControl slider={{48,16,100+2*radius,224},AUI_SLIDER,99};
    AuiInput input={0};
    int cy=128;
    AuiEvent e={48+radius,cy,1,0};
    assert(aui_event_dpi(&input,&slider,1,&e,dpi)==1);
    for(int value=0;value<=100;value+=25) {
        e.x=48+radius+value;
        aui_event_dpi(&input,&slider,1,&e,dpi);
        assert(input.active==1 && slider.value==value);
        memset(pixels,0,sizeof pixels);
        aui_paint_dpi(&frame,&slider,&colors,AUI_FOCUSED,dpi);
        assert(pixels[cy*W+e.x]==colors.accent);
        assert(pixels[(cy-radius+1)*W+e.x]==colors.thumb);
        /* The focus ring expands beyond the knob, without moving its center. */
        assert(pixels[(cy-radius-ring)*W+e.x]!=0);
        assert(!pixels[(cy-radius-ring-1)*W+e.x]);
    }
    e.x=-100;
    e.down=0;
    assert(aui_event_dpi(&input,&slider,1,&e,dpi)==1);
    assert(!input.active && !slider.value);
    slider.bounds.w=2*radius;
    e=(AuiEvent){49,cy,1,0};
    assert(!aui_event_dpi(&input,&slider,1,&e,dpi));
    assert(slider.value==0);

    AuiControl toggle={{32,32,384,192},AUI_SWITCH,0};
    memset(pixels,0,sizeof pixels);
    aui_paint_dpi(&frame,&toggle,&colors,0,dpi);
    assert(pixels[cy*W+32+pad-1]==colors.track);
    assert(pixels[cy*W+32+pad+1]==colors.thumb);
    toggle.value=1;
    aui_paint_dpi(&frame,&toggle,&colors,0,dpi);
    assert(pixels[cy*W+416-pad]==colors.accent);
    assert(pixels[cy*W+416-pad-2]==colors.thumb);

    AuiControl button={{32,32,384,192},AUI_BUTTON,0};
    memset(pixels,0,sizeof pixels);
    aui_paint_dpi(&frame,&button,&colors,AUI_FOCUSED,dpi);
    assert(pixels[cy*W+32-ring]==colors.focus);
    assert(pixels[cy*W+31-ring]==0);
    assert(pixels[cy*W+32]==colors.accent);
}

int main(void) {
    /* Includes half-pixel rounding and malformed host DPI values. */
    check_dpi(INT_MIN,5,1,2);
    check_dpi(48,5,1,2);
    check_dpi(72,7,2,3);
    check_dpi(96,9,2,4);
    check_dpi(120,11,3,5);
    check_dpi(144,14,3,6);
    check_dpi(168,16,4,7);
    check_dpi(192,18,4,8);
    check_dpi(240,23,5,10);
    check_dpi(768,72,16,32);
    check_dpi(INT_MAX,72,16,32);

    const AuiSurface old={legacy,W,H,W};
    memset(pixels,0,sizeof pixels);
    AuiControl examples[]={{{16,8,74,32},AUI_BUTTON,0},{{10,64,54,24},AUI_SWITCH,1},
                           {{10,128,224,28},AUI_SLIDER,75}};
    for(int i=0;i<3;++i) {
        aui_paint(&old,&examples[i],&colors,AUI_HOT|AUI_FOCUSED);
        aui_paint_dpi(&frame,&examples[i],&colors,AUI_HOT|AUI_FOCUSED,96);
    }
    assert(!memcmp(legacy,pixels,sizeof pixels));
    puts("DPI: fractional scale, slider travel, focus, switch and legacy pixels passed");
    return 0;
}

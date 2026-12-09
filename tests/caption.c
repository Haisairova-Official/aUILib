/* Cross-host decoration tests need no display, compositor, or UI fonts. */
#include "../examples/demo.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tile_label;
void host_flush(void) {}
void host_text(int x,int y,int size,int weight,uint32_t color,const char *text) {
    (void)x; (void)y; (void)size; (void)weight; (void)color;
    if(!strcmp(text,"Tile / Float")) tile_label++;
}

static int px(int n,int dpi) { return (n*dpi+48)/96; }

static void check(int width,int height,int dpi) {
    int w=px(width,dpi),h=px(height,dpi),y=px(22,dpi);
    demo_fullscreen(0);
    assert(demo_resize(w,h,dpi));
    demo_caption(0,0,0,0,0);
    assert(demo_caption_hit(w-px(152,dpi),y)==-1);
    assert(demo_caption_hit(w,y)==0 && demo_caption_hit(-1,y)==0);
    assert(demo_caption_hit(1,-1)==0 && demo_caption_hit(1,px(44,dpi))==0);
    assert(demo_caption(0,0,0,1,0));
    assert(!demo_caption(0,0,0,1,0));
    assert(demo_caption_hit(px(20,dpi),y)==-1);
    for(int i=1;i<=3;i++)
        assert(demo_caption_hit(w-px(27+40*(i-1),dpi),y)==i);
    assert(demo_caption_hit(w-px(width<300?152:186,dpi),y)==4);
    assert(demo_caption_hit(w-px(27,dpi),px(4,dpi))==-1);

    size_t count=(size_t)w*h;
    uint32_t *buf=calloc(count+2,sizeof *buf);
    assert(buf);
    tile_label=0;
    demo_render(buf+1);
    demo_finish(buf+1);
    assert(tile_label==(width>=300));
    int index=1+px(15,dpi)*w+w-px(36,dpi);
    uint32_t idle=buf[index];
    demo_caption(1,0,0,1,0);
    assert(demo_tick(0));
    assert(!demo_tick(150));
    demo_render(buf+1);
    demo_finish(buf+1);
    assert(buf[index]!=idle && !buf[0] && !buf[count+1]);
    demo_fullscreen(1);
    assert(demo_resize(w,h,dpi));
    assert(!demo_caption_hit(w-px(27,dpi),y));
    assert(!demo_tick(150));
    tile_label=0;
    demo_render(buf+1);
    assert(!tile_label && !buf[0] && !buf[count+1]);
    free(buf);
}
int main(void) {
    demo_init();
    for(int dpi=96;dpi<=192;dpi+=24) {
        check(240,310,dpi);
        check(320,480,dpi);
    }
    check(880,560,96);
    demo_dispose();
    puts("caption: DPI, compact buttons, hover, drag area and fullscreen passed");
}

#include "aui.h"
#include "demo.h"
#include "landscape.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

enum { N=DEMO_WIDTH*DEMO_HEIGHT };
static int W,H,PX,PY,PW,PH,R,dpi,compact;
static uint32_t backdrop[N], previous[N], *black_pass, *layer, *scratch;
static size_t capacity;
static int sx(int v) { return (v*dpi+48)/96; }
static int ax(int x) { return PX+sx(x-466); }
static int ay(int y) { return PY+sx(y-38); }
/* Caption geometry stays at the monitor DPI even if the settings panel
 * shrinks in a narrow tile. Drawing and hit testing share the same boxes. */
static int density=96,fullscreen;
static struct { int hot,down,maximized,tiling,failed; AuiMotion hover[4]; } cap;
static int cx(int n) { return (n*density+48)/96; }
static AuiRect caption_box(int i) {
    int width=i==4 && W>=cx(300)?108:40;
    int right=i==4?132:7+40*(i-1);
    return (AuiRect){W-cx(right+width),cx(6),cx(right+width)-cx(right),cx(38)-cx(6)};
}
int demo_caption_hit(int x,int y) {
    if(fullscreen || (unsigned)x>=(unsigned)W || (unsigned)y>=(unsigned)cx(44)) return 0;
    for(int i=1;i<=(cap.tiling?4:3);i++) {
        AuiRect b=caption_box(i);
        if(x>=b.x && x<b.x+b.w && y>=b.y && y<b.y+b.h) return i;
    }
    return -1;
}
int demo_caption(int hot,int pressed,int maximized,int tiling,int failed) {
    int changed=cap.hot!=hot || cap.down!=pressed || cap.maximized!=maximized ||
                cap.tiling!=tiling || cap.failed!=failed;
    cap.hot=hot; cap.down=pressed; cap.maximized=maximized;
    cap.tiling=tiling; cap.failed=failed;
    return changed;
}
void demo_fullscreen(int enabled) { fullscreen=enabled; }
static AuiInput input;
static int scene, keyboard, saved_blur, saved_opacity;
static int native_available, local_radius=38, desktop_tint=12;
static AuiMotion hover[5], press[5], pos[4], fade, tint_motion;
static int tint_from, tint_to;
static const AuiControl defaults[]={
    {{760,148,46,24},AUI_SWITCH,1},
    {{492,226,322,30},AUI_SLIDER,38},
    {{492,300,322,30},AUI_SLIDER,62},
    {{760,368,46,24},AUI_SWITCH,0},
    {{500,430,306,52},AUI_BUTTON,0}
};
static AuiControl controls[5];
static const AuiTheme themes[]={
    {0xff4f46b9,0xff6259d4,0xff39328e,0x5547406c,0xffffffff,0xff251c67},
    {0xffbbb3ff,0xffccc7ff,0xff9d92ee,0x68d9d7eb,0xfffaf8ff,0xfff9f8ff}
};
static int position(int i) {
    return controls[i].kind==AUI_SWITCH?controls[i].value*1000:controls[i].value*10;
}
static void snap(int i) { aui_animate(&pos[i],position(i),0,0); }
void demo_init(void) {
    memcpy(controls,defaults,sizeof controls);
    landscape(backdrop,0);
    for(int i=0;i<4;i++) snap(i);
    aui_animate(&fade,1000,0,0);
    aui_animate(&tint_motion,1000,0,0);
}
void demo_dispose(void) {
    free(black_pass);
    black_pass=layer=scratch=NULL;
    capacity=0;
}
int demo_resize(int w,int h,int requested) {
    if(w<1 || h<1 || w>16384 || h>16384 || w*h>33554432) return 0;
    requested=clampi(requested,48,768);
    int margin=(24*requested+48)/96;
    int header=fullscreen?0:(44*requested+48)/96;
    int next=clampi((w-margin)*96/374,1,requested);
    next=clampi((h-margin-header)*96/484,1,next);
    if(next<48) return 0;
    int pw=(374*next+48)/96, ph=(484*next+48)/96;
    size_t count=(size_t)w*h+2u*pw*ph;
    if(count>capacity || count<capacity/3) {
        uint32_t *p=realloc(black_pass,count*sizeof *p);
        if(!p && count>capacity) return 0;
        if(p) { black_pass=p; capacity=count; }
    }
    W=w; H=h; dpi=next; density=requested;
    PW=pw; PH=ph; R=sx(24);
    compact=w*96<704*requested;
    PX=compact?(W-PW)/2:W-PW-clampi((W-PW)/12,sx(24),sx(96));
    PY=(H-PH)/2;
    if(header && PY<header+cx(8)) PY=header+cx(8);
    layer=black_pass+(size_t)W*H;
    scratch=layer+PW*PH;
    for(int i=0;i<5;i++) {
        AuiRect b=defaults[i].bounds;
        controls[i].bounds=(AuiRect){ax(b.x),ay(b.y),sx(b.w),sx(b.h)};
    }
    input.hot=0;
    return 1;
}
int demo_desktop(void) { return native_available && controls[0].value; }
void demo_set_desktop(int available, int initial) {
    int native=demo_desktop();
    if(native) desktop_tint=controls[1].value;
    else if(native_available || controls[0].value) local_radius=controls[1].value;
    native_available=!!available;
    controls[0].value=available?!!initial:1;
    controls[1].value=demo_desktop()?desktop_tint:local_radius;
    snap(0);
    snap(1);
}
int demo_tick(unsigned dt) {
    int more=0;
    for(int i=0;i<5;i++) {
        more|=aui_animate(&hover[i],input.hot==i+1?1000:0,dt,125);
        more|=aui_animate(&press[i],input.active==i+1?1000:0,dt,95);
        if(i<4) {
            unsigned duration=controls[i].kind==AUI_SWITCH?180:110;
            if(input.active==i+1 && controls[i].kind==AUI_SLIDER) duration=0;
            more|=aui_animate(&pos[i],position(i),dt,duration);
        }
    }
    for(int i=0;i<4;i++)
        more|=aui_animate(&cap.hover[i],!fullscreen && cap.hot==i+1 && (!cap.down || cap.down==i+1)?1000:0,dt,115);
    more|=aui_animate(&fade,1000,dt,300);
    more|=aui_animate(&tint_motion,1000,dt,280);
    return more;
}

static int dispatch(AuiEvent e) {
    AuiInput before=input;
    int was_keyboard=keyboard;
    if(e.key) keyboard=1;
    else if(e.down) keyboard=0;
    int changed=aui_event_dpi(&input,controls,5,&e,dpi);
    if(native_available && changed==1) {
        if(demo_desktop()) {
            local_radius=controls[1].value;
            controls[1].value=desktop_tint;
        } else {
            desktop_tint=controls[1].value;
            controls[1].value=local_radius;
        }
        snap(1);
    } else if(!native_available && changed==1 && !controls[0].value) {
        saved_blur=controls[1].value;
        saved_opacity=controls[2].value;
        controls[1].value=0;
        controls[2].value=100;
    } else if(!native_available && (changed==1 || (!controls[0].value && (changed==2 || changed==3)))) {
        /* A slider edit reactivates the preview and keeps the edited value. */
        controls[0].value=1;
        if(changed!=2) controls[1].value=saved_blur;
        if(changed!=3) controls[2].value=saved_opacity;
    }
    if(changed==5) {
        aui_animate(&press[4],750,0,0);
        if(demo_desktop()) {
            tint_from=tint_to;
            tint_to=(tint_to+1)%3;
            aui_animate(&tint_motion,0,0,0);
        } else {
            if(fade.value<1000)
                aui_crossfade(previous,backdrop,N,(fade.value*256+500)/1000);
            else memcpy(previous,backdrop,sizeof previous);
            scene=(scene+1)%3;
            landscape(backdrop,scene);
            aui_animate(&fade,0,0,0);
        }
    }
    return changed || was_keyboard!=keyboard || memcmp(&input,&before,sizeof input);
}
int demo_pointer(int x,int y,int down) {
    return dispatch((AuiEvent){x,y,down,0});
}
int demo_cancel(void) {
    int dirty=input.active || input.hot;
    input.hot=input.active=input.down=0;
    return dirty;
}
int demo_key(int key) { return dispatch((AuiEvent){0,0,0,key}); }

/* Small geometric marks drawn in software. All labels come from the host. */
static void line(uint32_t *p,int x0,int y0,int x1,int y1,float w,uint32_t c) {
    float dx=x1-x0,dy=y1-y0;
    int margin=(int)w+1;
    for(int y=(y0<y1?y0:y1)-margin;y<=(y0>y1?y0:y1)+margin;y++)
        for(int x=(x0<x1?x0:x1)-margin;x<=(x0>x1?x0:x1)+margin;x++) {
            if((unsigned)x>=(unsigned)W || (unsigned)y>=(unsigned)H) continue;
            float t=dx || dy?unit(((x-x0)*dx+(y-y0)*dy)/(dx*dx+dy*dy)):0;
            float u=x-x0-t*dx,v=y-y0-t*dy;
            int i=y*W+x;
            p[i]=mix(p[i],c,w*.5f+.5f-sqrtf(u*u+v*v));
        }
}
/* Geometry in DIPs, relative to the centre of each caption button. A
 * single thin stroke set keeps the glyphs independent of icon fonts. */
static void draw_caption(AuiSurface *s,int light) {
    if(fullscreen) return;
    uint32_t ink=light?0xfffafaff:0xff201f42;
    float scale=density/96.f;
    int cy=cx(22);
    if(W>=cx(cap.tiling?348:240)) {
        for(int i=0;i<3;i++)
            line(s->pixels,cx(19+6*i),cx(28),cx(24+6*i),cx(16),3.7f*scale,
                 i==1?(light?0xffc8bcff:0xff5546b0):ink);
    }
    for(int i=1;i<=(cap.tiling?4:3);i++) {
        AuiRect b=caption_box(i);
        int k=cap.hover[i-1].value, down=cap.down==i && cap.hot==i;
        int x=b.x+b.w/2, y=cy+down*cx(1);
        uint32_t color=ink;
        b.x+=cx(2); b.w-=2*cx(2); b.y+=cx(1); b.h-=2*cx(1);
        if(i==1 && (k || down)) {
            aui_round(s,&b,cx(8),((uint32_t)(down?255:k*236/1000)<<24)|0xcf2947);
            color=mix(ink,0xffffff,down?1:k*.001f);
        } else if(k || down || i==4) {
            unsigned alpha=(i==4?37:0)+(down?64:k*39/1000);
            aui_round(s,&b,cx(8),(alpha<<24)|(light?0xffffff:0x211e53));
        }
        int d=cx(5),t=cx(3);
        float w=1.36f*scale;
#define SEG(a,b,c,d) line(s->pixels,(a),(b),(c),(d),w,color)
        if(i==1) {
            SEG(x-d,y-d,x+d,y+d);
            SEG(x+d,y-d,x-d,y+d);
        } else if(i==3) {
            SEG(x-d,y,x+d,y);
        } else {
            int label=i==4 && W>=cx(300);
            if(label) x=b.x+cx(16);
            if(i==2 && cap.maximized) {
                d=cx(4); x-=cx(1); y+=cx(1);
                SEG(x-d+t,y-d-t,x+d+t,y-d-t);
                SEG(x+d+t,y-d-t,x+d+t,y+d-t);
                SEG(x-d+t,y-d-t,x-d+t,y-d);
                SEG(x+d,y+d-t,x+d+t,y+d-t);
            }
            int u=i==4?cx(7):d;
            SEG(x-u,y-d,x+u,y-d); SEG(x-u,y+d,x+u,y+d);
            SEG(x-u,y-d,x-u,y+d); SEG(x+u,y-d,x+u,y+d);
            if(i==4) {
                SEG(x-cx(2),y-d,x-cx(2),y+d);
                if(label) host_text(x+cx(14),y-cx(8),cx(12),500,color,
                                    cap.failed?"Retry":"Tile / Float");
            }
        }
#undef SEG
    }
    if(W>=cx(cap.tiling?348:240))
        host_text(cx(45),cx(12),cx(15),600,ink,"aUILib");
}
static void panel_frame(uint32_t *p,int dark) {
    /* Only the narrow perimeter needs the rounded-rectangle distance. */
    for(int y=-20;y<PH+28;y++) for(int x=-24;x<PW+24;x++) {
        if(x>R && x<PW-R && y>R && y<PH-R) continue;
        if((unsigned)(x+PX)>=(unsigned)W || (unsigned)(y+PY)>=(unsigned)H) continue;
        float u=fabsf(x+.5f-PW*.5f)-(PW*.5f-R);
        float v=fabsf(y+.5f-PH*.5f)-(PH*.5f-R);
        float d=(u>0 && v>0?sqrtf(u*u+v*v):fmaxf(u,v))-R;
        int i=(y+PY)*W+x+PX;
        if(d>0) p[i]=mix(p[i],0x191638,unit(1-d/22)*unit(1-d/22)*(.12f+.07f*y/PH));
        if(fabsf(d+.5f)<1) p[i]=mix(p[i],0xffffff,(1-fabsf(d+.5f))*(dark?.28f:.65f));
    }
}
/* At very low tint, local contrast can be inverted within one panel.
 * Sample each label area before the host writes any text. */
static int on_dim(const uint32_t *p,int x,int y,int width) {
    int64_t sum=0, count=0;
    for(int j=y;j<y+sx(16) && j<H;j+=4) for(int i=x;i<x+width && i<W;i+=4) {
        uint32_t c=p[j*W+i];
        sum+=(int)((c>>16&255)*54+(c>>8&255)*183+(c&255)*19);
        count++;
    }
    return sum<132*256*count;
}
/* The compositor owns the blur kernel. Only the overlaid tint and the
 * opacity of the controls are user adjustable in the desktop view. */
static void desktop_base(AuiSurface *s, int white, uint32_t tint, int opacity) {
    static const uint32_t washes[]={0x9284fa,0x49bacc,0xff9b65};
    uint32_t wash=mix(washes[tint_from],washes[tint_to],tint_motion.value*.001f);
    unsigned amount=(pos[1].value*255+500)/1000;
    memset(s->pixels,white?255:0,W*H*4);
    if(!white) for(int i=0;i<W*H;i++) s->pixels[i]=0xff000000;
    aui_round(s,&(AuiRect){0,0,W,H},0,(amount<<24)|(wash&0xffffff));
    /* Leave the central band clear so the desktop remains visible. */
    for(int y=0;y<H;y++) {
        int depth=y<sx(100)?100-y*96/dpi:y>H-sx(235)?235-(H-y)*96/dpi:0;
        if(!depth) continue;
        unsigned a=(unsigned)clampi(y<sx(100)?depth*2:depth,0,180);
        aui_round(s,&(AuiRect){0,y,W,1},0,(a<<24)|0x15152b);
    }
    aui_round(s,&(AuiRect){PX-1,PY-1,PW+2,PH+2},R+1,0x58ffffff);
    aui_round(s,&(AuiRect){PX,PY,PW,PH},R,(tint&0xffffff)|((uint32_t)opacity<<24));
}
/* Scale only the cached illustration, never the UI. Use a centered cover
 * crop and a fixed-point phase so circles keep their aspect ratio. */
static void scene_pixels(uint32_t *p) {
    const uint32_t *src=backdrop;
    if(fade.value<1000) {
        static uint32_t blended[N];
        memcpy(blended,previous,sizeof blended);
        aui_crossfade(blended,backdrop,N,(fade.value*256+500)/1000);
        src=blended;
    }
    if(W==DEMO_WIDTH && H==DEMO_HEIGHT) { memcpy(p,src,sizeof backdrop); return; }
    int step=(DEMO_WIDTH<<16)/W, sy=(DEMO_HEIGHT<<16)/H;
    if(sy<step) step=sy;
    int x0=((DEMO_WIDTH<<16)-W*step)/2;
    int y0=((DEMO_HEIGHT<<16)-H*step)/2;
    for(int y=0;y<H;y++) {
        int row=(y0+y*step)>>16;
        const uint32_t *q=src+row*DEMO_WIDTH;
        for(int x=0,u=x0;x<W;x++,u+=step) *p++=q[u>>16];
    }
}
static void label(int x,int top,int size,int weight,uint32_t rgb,const char *text) {
    host_text(ax(x),ay(top),sx(size),weight,rgb,text);
}
static void draw(uint32_t *pixels,int white) {
    AuiSurface s={pixels,W,H,W};
    const AuiRect panel={PX,PY,PW,PH};
    int desktop=demo_desktop();
    int dark=pos[3].value>=500;
    int glass=native_available || controls[0].value;
    int blur=(pos[1].value*48+500)/1000;
    int opacity=(pos[2].value+5)/10;
    uint32_t tint=mix(0xfaf9ff,0x121127,pos[3].value*.001f);
    if(desktop) {
        desktop_base(&s,white,tint,(opacity*255+50)/100);
    } else {
        scene_pixels(pixels);
        uint32_t alpha=(opacity*255+50)/100;
        aui_glass(&s,&panel,R,clampi(sx(blur),0,64),(tint&0xffffff)|(alpha<<24),layer,scratch);
        panel_frame(pixels,dark);
    }
    uint32_t rule=dark?0x30ffffff:0x242b2654;
    aui_round(&s,&(AuiRect){ax(500),ay(119),sx(306),sx(1)},0,rule);
    aui_round(&s,&(AuiRect){ax(500),ay(344),sx(306),sx(1)},0,rule);
    for(int i=0;i<5;i++) {
        int id=i+1;
        int state=(hover[i].value>500?AUI_HOT:0) |
                  (press[i].value>500?AUI_PRESSED:0) |
                  (keyboard && input.focus==id?AUI_FOCUSED:0);
        AuiControl view=controls[i];
        AuiRect *b=&view.bounds;
        int dim=desktop || i==4?dark:on_dim(pixels,b->x,b->y+sx(4),b->w);
        AuiTheme theme=themes[dim];
        uint32_t a=mix(theme.accent,theme.hover,hover[i].value*.001f);
        theme.accent=theme.hover=theme.pressed=mix(a,theme.pressed,press[i].value*.001f);
        if(view.kind==AUI_SWITCH) {
            view.value=pos[i].value;
            state|=AUI_SWITCH_TWEEN;
        } else if(view.kind==AUI_SLIDER) {
            view.value=(pos[i].value+5)/10;
        } else {
            int d=(press[i].value*sx(3)+500)/1000;
            b->x+=d; b->y+=d; b->w-=2*d; b->h-=2*d;
        }
        aui_paint_dpi(&s,&view,&theme,state,dpi);
    }
    uint32_t button_text=dark?0xff1c1650:0xffffffff;
    int arrow=(hover[4].value*5-press[4].value*2)/1000;
    float stroke=dpi/96.f;
    line(pixels,ax(764+arrow),ay(456),ax(779+arrow),ay(456),1.8f*stroke,button_text);
    line(pixels,ax(773+arrow),ay(450),ax(779+arrow),ay(456),1.8f*stroke,button_text);
    line(pixels,ax(773+arrow),ay(462),ax(779+arrow),ay(456),1.8f*stroke,button_text);
    int light_logo=desktop || on_dim(pixels,0,cx(10),W);
    int selected=desktop?tint_to:scene;
    if(!compact) {
        for(int i=0;i<3;i++)
            aui_round(&s,&(AuiRect){sx(44+i*32),H-sx(52),sx(25),sx(3)},sx(2),i==selected?0xffffffff:0x65ffffff);
    }
    char radius[20],percent[20],counter[40];
    if(desktop) snprintf(radius,sizeof radius,"%d%%",(pos[1].value+5)/10);
    else snprintf(radius,sizeof radius,"%d px",blur);
    snprintf(percent,sizeof percent,"%d%%",opacity);
    snprintf(counter,sizeof counter,"%s    0%d   /   03",desktop?"DESKTOP":"SCENE",selected+1);
    const int rows[]={77,151,203,277,371};
    uint32_t ink[5],number[2];
    for(int i=0;i<5;i++)
        ink[i]=(desktop?dark:on_dim(pixels,ax(500),ay(rows[i]),sx(i==0?205:99)))?0xfffcfbff:0xff19162f;
    for(int i=0;i<2;i++)
        number[i]=(desktop?dark:on_dim(pixels,ax(761),ay(rows[i+2]),sx(44)))?0xfff4f2ff:0xff322980;
    static const char *tints[]={"Iris","Glacier","Apricot"};
    draw_caption(&s,light_logo);
    if(!compact) {
        host_text(sx(44),H-sx(147),sx(12),600,0xe6e4ff,counter);
        int title=clampi((PX-sx(60))/7,1,sx(43));
        host_text(sx(41),H-sx(127),title,600,0xffffff,desktop?tints[selected]:scenes[scene].name);
    }
    label(499,67,26,600,ink[0],"Material Studio");
    label(500,149,16,500,ink[1],native_available?"Desktop glass":"Frosted glass");
    label(500,200,15,500,ink[2],desktop?"Desktop tint":"Blur radius");
    label(762,200,14,600,number[0],glass?radius:"Off");
    label(500,274,15,500,ink[3],desktop?"Panel opacity":"Tint opacity");
    label(!glass || opacity==100?761:769,274,14,600,number[1],glass?percent:"100%");
    label(500,369,16,500,ink[4],"Dark mode");
    label(524,445,16,600,button_text,desktop?"Next tint":"Next scene");
}

void demo_render(uint32_t *pixels) {
    if(demo_desktop()) {
        draw(pixels,0);
        host_flush();
        memcpy(black_pass,pixels,(size_t)W*H*4);
    }
    draw(pixels,1);
}
void demo_finish(uint32_t *pixels) {
    if(demo_desktop()) aui_matte(pixels,black_pass,W*H);
    else for(int i=0;i<W*H;i++) pixels[i]|=0xff000000;
}

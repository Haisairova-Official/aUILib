/* Native Wayland host. All window geometry is surface-local until present().
 * Buffer lifetimes end at wl_buffer.release, never at the next configure. */
#define _GNU_SOURCE
#include "demo.h"
#include "aui_wayland.h"
#include "xdg-shell.h"
#include "viewporter.h"
#include "fractional-scale-v1.h"
#include <cairo/cairo.h>
#include <wayland-cursor.h>
#include <linux/input-event-codes.h>
#include <sys/mman.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

int tiling_supported(void);
int tiling_toggle(void);
enum { SLOTS=3, MONITORS=16 };
typedef struct {
    struct wl_buffer *obj;
    uint32_t *data;
    int width,height,busy;
} Buffer;
typedef struct {
    struct wl_output *obj;
    uint32_t id;
    int inside,factor;
} Output;

static struct {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct wl_shm *shm;
    struct wl_surface *surface,*cursor;
    struct wl_cursor_theme *theme;
    struct wl_seat *seat;
    struct wl_pointer *pointer;
    struct wl_keyboard *keyboard;
    struct xdg_wm_base *wm;
    struct xdg_surface *xdg;
    struct xdg_toplevel *top;
    struct wp_viewporter *vp;
    struct wp_viewport *viewport;
    struct wp_fractional_scale_manager_v1 *fm;
    struct wp_fractional_scale_v1 *frac;
    struct wl_callback *frame;
    AuiWaylandBlur blur;
    Output outputs[MONITORS];
    Buffer buffers[SLOTS];
    uint32_t seat_id,serial,last_click;
    int x,y,down,shift,hot,pressed,edge;
    int width,height,next_w,next_h,restore_w,restore_h,maximized,fullscreen;
    int max_pending,full_pending,configured,scale,preferred,integer;
    int bw,bh,was_fullscreen,dpi,active,provider,force,local,tiling,failed_toggle;
    int dirty,more,quit,smoke;
    uint64_t last;
    cairo_t *ctx;
} app;
#define UNUSED __attribute__((unused))
static uint64_t ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint64_t)t.tv_sec*1000+t.tv_nsec/1000000;
}
void wayland_flush(void) { cairo_surface_flush(cairo_get_target(app.ctx)); }
void wayland_text(int x,int top,int size,int weight,uint32_t rgb,const char *text) {
    cairo_t *c=app.ctx;
    cairo_font_extents_t f;
    cairo_surface_mark_dirty(cairo_get_target(c));
    cairo_select_font_face(c,"sans-serif",CAIRO_FONT_SLANT_NORMAL,
        weight>=600?CAIRO_FONT_WEIGHT_BOLD:CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(c,size);
    cairo_font_extents(c,&f);
    cairo_set_source_rgb(c,(rgb>>16&255)/255.,(rgb>>8&255)/255.,(rgb&255)/255.);
    cairo_move_to(c,x,top+f.ascent);
    cairo_show_text(c,text);
    wayland_flush();
}
static void drop(Buffer *b) {
    if(!b->obj) return;
    wl_buffer_destroy(b->obj);
    munmap(b->data,(size_t)b->width*b->height*4);
    *b=(Buffer){0};
}
static void release(void *data,struct wl_buffer *obj UNUSED) { ((Buffer*)data)->busy=0; }
static const struct wl_buffer_listener buf_list={release};
static int allocate(Buffer *b,int w,int h) {
    if(b->width==w && b->height==h) return 1;
    size_t len=(size_t)w*h*4;
    int fd=memfd_create("aui-frame",MFD_CLOEXEC);
    if(fd<0) return 0;
    if(ftruncate(fd,(off_t)len)) { close(fd); return 0; }
    void *p=mmap(NULL,len,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    if(p==MAP_FAILED) { close(fd); return 0; }
    struct wl_shm_pool *pool=wl_shm_create_pool(app.shm,fd,(int)len);
    close(fd);
    if(!pool) { munmap(p,len); return 0; }
    struct wl_buffer *obj=wl_shm_pool_create_buffer(pool,0,w,h,w*4,WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    if(!obj) { munmap(p,len); return 0; }
    drop(b);
    *b=(Buffer){obj,p,w,h,0};
    wl_buffer_add_listener(obj,&buf_list,b);
    return 1;
}
static void ping(void *p UNUSED,struct xdg_wm_base *wm,uint32_t serial) {
    xdg_wm_base_pong(wm,serial);
}
static const struct xdg_wm_base_listener wm_list={ping};
static void configure(void *p UNUSED,struct xdg_toplevel *top UNUSED,
                      int32_t w,int32_t h,struct wl_array *states) {
    uint32_t *s;
    app.max_pending=app.full_pending=0;
    wl_array_for_each(s,states) {
        if(*s==XDG_TOPLEVEL_STATE_MAXIMIZED) app.max_pending=1;
        if(*s==XDG_TOPLEVEL_STATE_FULLSCREEN) app.full_pending=1;
    }
    /* A zero axis is client-chosen. Never fight a nonzero tile assignment. */
    app.next_w=w>0?w:app.restore_w;
    app.next_h=h>0?h:app.restore_h;
}
static void closing(void *p UNUSED,struct xdg_toplevel *t UNUSED) { app.quit=1; }
static const struct xdg_toplevel_listener top_list={.configure=configure,.close=closing};
static void configured(void *p UNUSED,struct xdg_surface *s,uint32_t serial) {
    xdg_surface_ack_configure(s,serial);
    app.width=app.next_w;
    app.height=app.next_h;
    app.maximized=app.max_pending;
    app.fullscreen=app.full_pending;
    if(!app.maximized && !app.fullscreen) {
        app.restore_w=app.width; app.restore_h=app.height;
    }
    app.configured=app.dirty=1;
}
static const struct xdg_surface_listener surf_list={configured};
static void choose_scale(void) {
    int n=1;
    for(int i=0;i<MONITORS;i++) {
        Output *o=&app.outputs[i];
        if(o->inside && o->factor>n) n=o->factor;
    }
    int scale=app.preferred?app.preferred:120*(app.integer?app.integer:n);
    if(scale!=app.scale) { app.scale=scale; app.dirty=1; }
}
static void frac_scale(void *p UNUSED,struct wp_fractional_scale_v1 *f UNUSED,uint32_t n) {
    if(n>=60 && n<=960) { app.preferred=(int)n; choose_scale(); }
}
static const struct wp_fractional_scale_v1_listener frac_list={frac_scale};
static void entered(void *p UNUSED,struct wl_surface *s UNUSED,struct wl_output *o) {
    for(int i=0;i<MONITORS;i++) if(o && app.outputs[i].obj==o) app.outputs[i].inside=1;
    choose_scale();
}
static void left(void *p UNUSED,struct wl_surface *s UNUSED,struct wl_output *o) {
    for(int i=0;i<MONITORS;i++) if(o && app.outputs[i].obj==o) app.outputs[i].inside=0;
    choose_scale();
}
#ifdef WL_SURFACE_PREFERRED_BUFFER_SCALE_SINCE_VERSION
static void pref(void *p UNUSED,struct wl_surface *s UNUSED,int32_t n) {
    if(n>0 && n<=8) { app.integer=n; choose_scale(); }
}
static void transform(void *p UNUSED,struct wl_surface *s UNUSED,uint32_t t UNUSED) {}
#endif
static const struct wl_surface_listener surface_list={
    .enter=entered,.leave=left,
#ifdef WL_SURFACE_PREFERRED_BUFFER_SCALE_SINCE_VERSION
    .preferred_buffer_scale=pref,.preferred_buffer_transform=transform,
#endif
};
static void geometry(void *p UNUSED,struct wl_output *o UNUSED,int32_t x UNUSED,int32_t y UNUSED,
    int32_t w UNUSED,int32_t h UNUSED,int32_t sp UNUSED,const char *m UNUSED,
    const char *model UNUSED,int32_t t UNUSED) {}
static void mode(void *p UNUSED,struct wl_output *o UNUSED,uint32_t f UNUSED,
    int32_t w UNUSED,int32_t h UNUSED,int32_t hz UNUSED) {}
static void output_done(void *p UNUSED,struct wl_output *o UNUSED) { choose_scale(); }
static void output_scale(void *p,struct wl_output *o UNUSED,int n) {
    if(n>=1 && n<=8) ((Output*)p)->factor=n;
}
static const struct wl_output_listener out_list={
    .geometry=geometry,.mode=mode,.done=output_done,.scale=output_scale
};

static int hit(void) {
    if(app.fullscreen || !app.bw || !app.width || !app.height ||
       (unsigned)app.x>=(unsigned)app.width || (unsigned)app.y>=(unsigned)app.height) return 0;
    return demo_caption_hit(app.x*app.bw/app.width,app.y*app.bh/app.height);
}
static int edge(void) {
    if(app.maximized || app.fullscreen) return 0;
    return (app.x<5?4:app.x>=app.width-5?8:0) | (app.y<5?1:app.y>=app.height-5?2:0);
}
static void cursor(void) {
    static const char *names[]={"left_ptr","top_side","bottom_side",NULL,"left_side",
        "top_left_corner","bottom_left_corner",NULL,"right_side","top_right_corner","bottom_right_corner"};
    int e=edge();
    if(e==app.edge || !app.theme) return;
    app.edge=e;
    struct wl_cursor *c=wl_cursor_theme_get_cursor(app.theme,names[e]);
    if(!c || !c->image_count) return;
    struct wl_cursor_image *im=c->images[0];
    struct wl_buffer *b=wl_cursor_image_get_buffer(im);
    if(!b) return;
    wl_pointer_set_cursor(app.pointer,app.serial,app.cursor,im->hotspot_x,im->hotspot_y);
    wl_surface_attach(app.cursor,b,0,0);
    wl_surface_damage(app.cursor,0,0,im->width,im->height);
    wl_surface_commit(app.cursor);
}
static void point(void) {
    if(!app.bw || !app.width || !app.height) return;
    int x=(int)((int64_t)app.x*app.bw/app.width);
    int y=(int)((int64_t)app.y*app.bh/app.height);
    app.dirty|=demo_pointer(x,y,app.down);
}
static void motion(void *p UNUSED,struct wl_pointer *ptr UNUSED,uint32_t t UNUSED,
                   wl_fixed_t x,wl_fixed_t y) {
    app.x=wl_fixed_to_int(x); app.y=wl_fixed_to_int(y);
    if(!app.down) cursor();
    int h=app.down?0:hit();
    if(h<0) h=0;
    if(h!=app.hot) { app.hot=h; app.dirty=1; }
    point();
}
static void enter(void *p,struct wl_pointer *ptr,uint32_t serial,
                  struct wl_surface *s UNUSED,wl_fixed_t x,wl_fixed_t y) {
    app.serial=serial; app.edge=-1; motion(p,ptr,0,x,y);
}
static void leave(void *p UNUSED,struct wl_pointer *ptr UNUSED,uint32_t serial UNUSED,
                  struct wl_surface *s UNUSED) {
    app.hot=app.pressed=app.down=0;
    demo_cancel(); app.dirty=1;
}
static void maximize(void) {
    if(app.maximized) xdg_toplevel_unset_maximized(app.top);
    else xdg_toplevel_set_maximized(app.top);
}
static void button(void *p UNUSED,struct wl_pointer *ptr UNUSED,uint32_t serial,
                   uint32_t t,uint32_t code,uint32_t state) {
    if(code!=BTN_LEFT) return;
    if(state) {
        int e=edge();
        if(e) { xdg_toplevel_resize(app.top,app.seat,serial,e); return; }
        int h=hit();
        if(h) {
            app.pressed=h>0?h:0;
            if(!app.pressed) {
                if(app.last_click && t-app.last_click<350) { maximize(); app.last_click=0; }
                else { app.last_click=t; xdg_toplevel_move(app.top,app.seat,serial); }
            }
            app.dirty=1; return;
        }
        app.down=1; point();
    } else if(app.pressed) {
        int which=app.pressed;
        app.pressed=0;
        if(which==hit()) {
            if(which==1) app.quit=1;
            if(which==2) maximize();
            if(which==3) xdg_toplevel_set_minimized(app.top);
            if(which==4) app.failed_toggle=!tiling_toggle();
        }
        app.dirty=1;
    } else if(app.down) { app.down=0; point(); }
}
static void axis(void *p UNUSED,struct wl_pointer *ptr UNUSED,uint32_t t UNUSED,
                 uint32_t a UNUSED,wl_fixed_t v UNUSED) {}
static const struct wl_pointer_listener ptr_list={
    .enter=enter,.leave=leave,.motion=motion,.button=button,.axis=axis
};
static void keymap(void *p UNUSED,struct wl_keyboard *kb UNUSED,uint32_t fmt UNUSED,
                   int32_t fd,uint32_t size UNUSED) { close(fd); }
static void key_enter(void *p UNUSED,struct wl_keyboard *kb UNUSED,uint32_t serial UNUSED,
                      struct wl_surface *s UNUSED,struct wl_array *keys) {
    uint32_t *k;
    app.shift=0;
    wl_array_for_each(k,keys) {
        if(*k==KEY_LEFTSHIFT) app.shift|=1;
        if(*k==KEY_RIGHTSHIFT) app.shift|=2;
    }
}
static void key_leave(void *p UNUSED,struct wl_keyboard *kb UNUSED,uint32_t serial UNUSED,
                      struct wl_surface *s UNUSED) {
    app.shift=app.hot=app.down=app.pressed=0; demo_cancel(); app.dirty=1;
}
static void key(void *p UNUSED,struct wl_keyboard *kb UNUSED,uint32_t serial UNUSED,
                uint32_t t UNUSED,uint32_t k,uint32_t state) {
    if(k==KEY_LEFTSHIFT || k==KEY_RIGHTSHIFT) {
        int bit=k==KEY_LEFTSHIFT?1:2;
        if(state) app.shift|=bit; else app.shift&=~bit;
    }
    if(!state) return;
    if(k==KEY_ESC) { app.quit=1; return; }
    int v=k==KEY_TAB?(app.shift?-9:9):k==KEY_LEFT?37:k==KEY_RIGHT?39:
          k==KEY_SPACE?32:(k==KEY_ENTER || k==KEY_KPENTER)?13:0;
    if(v) app.dirty|=demo_key(v);
}
static void mods(void *p UNUSED,struct wl_keyboard *kb UNUSED,uint32_t serial UNUSED,
                 uint32_t a UNUSED,uint32_t b UNUSED,uint32_t c UNUSED,uint32_t d UNUSED) {}
static const struct wl_keyboard_listener key_list={
    .keymap=keymap,.enter=key_enter,.leave=key_leave,.key=key,.modifiers=mods
};
static void capabilities(void *p UNUSED,struct wl_seat *seat,uint32_t caps) {
    if(caps&WL_SEAT_CAPABILITY_POINTER) {
        if(!app.pointer) {
            app.pointer=wl_seat_get_pointer(seat);
            wl_pointer_add_listener(app.pointer,&ptr_list,NULL);
        }
    } else if(app.pointer) {
        wl_pointer_destroy(app.pointer); app.pointer=NULL;
        app.hot=app.down=app.pressed=0; demo_cancel(); app.dirty=1;
    }
    if(caps&WL_SEAT_CAPABILITY_KEYBOARD) {
        if(!app.keyboard) {
            app.keyboard=wl_seat_get_keyboard(seat);
            wl_keyboard_add_listener(app.keyboard,&key_list,NULL);
        }
    } else if(app.keyboard) { wl_keyboard_destroy(app.keyboard); app.keyboard=NULL; }
}
static const struct wl_seat_listener seat_list={.capabilities=capabilities};
static void global(void *p UNUSED,struct wl_registry *reg,uint32_t id,const char *name,uint32_t v) {
    aui_wl_global(&app.blur,reg,id,name,v);
#define BIND(obj,type,maxver) if(!strcmp(name,type##_interface.name) && !app.obj) { \
    app.obj=wl_registry_bind(reg,id,&type##_interface,v<(maxver)?v:(maxver));
    BIND(compositor,wl_compositor,wl_compositor_interface.version>=6?6u:4u) }
    BIND(shm,wl_shm,1u) }
    BIND(wm,xdg_wm_base,1u) xdg_wm_base_add_listener(app.wm,&wm_list,NULL); }
    BIND(fm,wp_fractional_scale_manager_v1,1u) }
    BIND(vp,wp_viewporter,1u) }
    BIND(seat,wl_seat,1u) app.seat_id=id; wl_seat_add_listener(app.seat,&seat_list,NULL); }
#undef BIND
    if(!strcmp(name,"wl_output") && v>=2) {
        for(int i=0;i<MONITORS;i++) if(!app.outputs[i].obj) {
            Output *o=&app.outputs[i]; o->id=id; o->factor=1;
            o->obj=wl_registry_bind(reg,id,&wl_output_interface,2);
            wl_output_add_listener(o->obj,&out_list,o); break;
        }
    }
}
static void removed(void *p UNUSED,struct wl_registry *reg UNUSED,uint32_t id) {
    aui_wl_remove(&app.blur,id);
    if(id==app.seat_id && app.seat) {
        capabilities(NULL,app.seat,0); wl_seat_destroy(app.seat); app.seat=NULL;
    }
    for(int i=0;i<MONITORS;i++) if(app.outputs[i].id==id) {
        wl_output_destroy(app.outputs[i].obj); app.outputs[i]=(Output){0}; choose_scale();
    }
}
static const struct wl_registry_listener reg_list={global,removed};

static void frame_done(void *p UNUSED,struct wl_callback *cb,uint32_t t UNUSED) {
    wl_callback_destroy(cb); app.frame=NULL;
}
static const struct wl_callback_listener callback_list={frame_done};
static int present(void) {
    Buffer *b=NULL;
    for(int i=0;i<SLOTS;i++) if(!app.buffers[i].busy) { b=&app.buffers[i]; break; }
    if(!b) return 0; /* the next release wakes dispatch */
    if(app.width<1 || app.height<1 || app.width>16384 || app.height>16384) return -1;
    int w=(app.width*app.scale+60)/120, h=(app.height*app.scale+60)/120;
    int dpi=(app.scale*96+60)/120;
    if(w>16384 || h>16384 || (int64_t)w*h>33554432 || h<1) return -1;
    if(!allocate(b,w,h)) return -1;
    if(w!=app.bw || h!=app.bh || dpi!=app.dpi || app.was_fullscreen!=app.fullscreen) {
        demo_fullscreen(app.fullscreen);
        if(!demo_resize(w,h,dpi)) return -1;
        app.bw=w; app.bh=h; app.was_fullscreen=app.fullscreen; app.dpi=dpi;
        if(app.hot && hit()!=app.hot) app.hot=0;
    }
    demo_caption(app.hot,app.pressed,app.maximized,app.tiling,app.failed_toggle);
    uint64_t now=ms();
    app.more=demo_tick(app.more?(unsigned)(now-app.last):0);
    app.last=now;
    int request=demo_desktop();
    if(!aui_wl_apply(&app.blur,app.compositor,app.surface,app.width,app.height,request)
       && request && !app.force) demo_set_desktop(0,0);
    uint32_t *pixels=b->data;
    cairo_surface_t *s=cairo_image_surface_create_for_data((unsigned char*)pixels,
        CAIRO_FORMAT_ARGB32,w,h,4*w);
    app.ctx=cairo_create(s);
    demo_render(pixels);
    wayland_flush();
    demo_finish(pixels);
    int ok=!cairo_status(app.ctx);
    cairo_destroy(app.ctx); cairo_surface_destroy(s);
    if(!ok) return -1;
    if(app.viewport) wp_viewport_set_destination(app.viewport,app.width,app.height);
    else if(wl_surface_get_version(app.surface)>=3)
        wl_surface_set_buffer_scale(app.surface,app.scale/120);
    wl_surface_attach(app.surface,b->obj,0,0);
    wl_surface_damage(app.surface,0,0,app.width,app.height);
    if(app.more && !app.frame) {
        app.frame=wl_surface_frame(app.surface);
        wl_callback_add_listener(app.frame,&callback_list,NULL);
    }
    b->busy=1; app.dirty=0;
    wl_surface_commit(app.surface);
    return 1;
}
static void cleanup(void) {
    if(app.frame) wl_callback_destroy(app.frame);
    for(int i=0;i<SLOTS;i++) drop(&app.buffers[i]);
    if(app.theme) wl_cursor_theme_destroy(app.theme);
    if(app.cursor) wl_surface_destroy(app.cursor);
    if(app.pointer) wl_pointer_destroy(app.pointer);
    if(app.keyboard) wl_keyboard_destroy(app.keyboard);
    if(app.seat) wl_seat_destroy(app.seat);
    for(int i=0;i<MONITORS;i++) if(app.outputs[i].obj) wl_output_destroy(app.outputs[i].obj);
    aui_wl_dispose(&app.blur);
    if(app.frac) wp_fractional_scale_v1_destroy(app.frac);
    if(app.fm) wp_fractional_scale_manager_v1_destroy(app.fm);
    if(app.viewport) wp_viewport_destroy(app.viewport);
    if(app.vp) wp_viewporter_destroy(app.vp);
    if(app.top) xdg_toplevel_destroy(app.top);
    if(app.xdg) xdg_surface_destroy(app.xdg);
    if(app.surface) wl_surface_destroy(app.surface);
    if(app.wm) xdg_wm_base_destroy(app.wm);
    if(app.shm) wl_shm_destroy(app.shm);
    if(app.compositor) wl_compositor_destroy(app.compositor);
    if(app.registry) wl_registry_destroy(app.registry);
    wl_display_flush(app.display);
    wl_display_disconnect(app.display);
    demo_dispose();
}
int wayland_main(int argc,char **argv) {
    int probe=0,status=4;
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"--smoke")) app.smoke=1;
        else if(!strcmp(argv[i],"--probe")) probe=1;
        else if(!strcmp(argv[i],"--desktop")) app.force=1;
        else if(!strcmp(argv[i],"--local")) app.local=1;
        else return 2;
    }
    if(app.force && app.local) return 2;
    app.scale=120; app.provider=-1;
    app.width=app.next_w=app.restore_w=DEMO_WIDTH;
    app.height=app.next_h=app.restore_h=DEMO_HEIGHT;
    app.display=wl_display_connect(NULL);
    if(!app.display) return 4;
    app.registry=wl_display_get_registry(app.display);
    wl_registry_add_listener(app.registry,&reg_list,NULL);
    if(wl_display_roundtrip(app.display)<0 || !app.compositor || !app.shm || !app.wm ||
       wl_display_roundtrip(app.display)<0) goto done;
    if(probe) { status=aui_wl_available(&app.blur)?0:3; goto done; }
    /* Hyprland can blur translucent windows by rule without exporting
     * the optional request protocol. A transparent client is still required. */
    if(!app.local && getenv("HYPRLAND_INSTANCE_SIGNATURE")) app.force=1;
    app.tiling=tiling_supported();
    app.surface=wl_compositor_create_surface(app.compositor);
    wl_surface_add_listener(app.surface,&surface_list,NULL);
    if(app.seat) {
        app.cursor=wl_compositor_create_surface(app.compositor);
        app.theme=wl_cursor_theme_load(NULL,24,app.shm);
    }
    if(app.vp && app.fm) {
        app.viewport=wp_viewporter_get_viewport(app.vp,app.surface);
        app.frac=wp_fractional_scale_manager_v1_get_fractional_scale(app.fm,app.surface);
        wp_fractional_scale_v1_add_listener(app.frac,&frac_list,NULL);
    }
    app.xdg=xdg_wm_base_get_xdg_surface(app.wm,app.surface);
    xdg_surface_add_listener(app.xdg,&surf_list,NULL);
    app.top=xdg_surface_get_toplevel(app.xdg);
    xdg_toplevel_add_listener(app.top,&top_list,NULL);
    xdg_toplevel_set_app_id(app.top,"io.azklib.aUILib");
    xdg_toplevel_set_title(app.top,"aUILib  /  Material Studio");
    xdg_toplevel_set_min_size(app.top,240,310);
    demo_init();
    wl_surface_commit(app.surface);
    status=0;
    while(!app.quit) {
        int provider=app.local?0:aui_wl_available(&app.blur);
        if(provider!=app.provider) {
            int can=provider || app.force;
            int active=app.provider<0?can:demo_desktop() || (!app.provider && provider);
            app.provider=provider;
            demo_set_desktop(can,active);
            app.dirty=1;
        }
        if(app.configured && (app.dirty || (app.more && !app.frame))) {
            int rc=present();
            if(rc<0) { fputs("Wayland frame allocation or drawing failed.\n",stderr); status=1; break; }
            if(rc && app.smoke) {
                status=wl_display_roundtrip(app.display)<0;
                if(!status) fprintf(stderr,"Wayland frame %dx%d at %d DPI, blur provider %d\n",
                                    app.bw,app.bh,app.dpi,provider);
                break;
            }
        }
        if(wl_display_dispatch(app.display)<0) { status=1; break; }
    }
done:
    cleanup();
    return status;
}

/* One-process, one-client Wayland protocol fixture. No desktop connection.
 * Use WAYLAND_SOCKET with a private socketpair, never a named system socket. */
#define _GNU_SOURCE
#include <assert.h>
#include <cairo.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <wayland-server.h>
#include "xdg-shell.h"
#include "viewporter.h"
#include "fractional-scale-v1.h"
#include "ext-background-effect-v1.h"

typedef struct wl_resource R;
static struct wl_display *display;
static R *surface,*xdg,*toplevel,*attached,*callback,*fraction,*viewer,*effects,*pointer,*cursor_buffer;
static int click;
static int got_initial,step,nsteps=5,closed,bad,local,changing,trace;
static int vx,vy,scale=1,blur_set;
static uint32_t requested,acked;
struct box {int x,y,w,h;};
static struct box blur;
struct phase {int w,h,scale,cap;};
static const struct phase phases[]={
    {880,560,180,1},{640,500,180,1},{1136,704,180,1},
    {800,640,150,1},{800,640,120,1},{900,600,180,0},{880,560,180,1}
};
static uint64_t milliseconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC,&ts);
    return (uint64_t)ts.tv_sec*1000+ts.tv_nsec/1000000;
}
static void check(int ok,const char *what) {
    if(!ok){fprintf(stderr,"FAIL phase %d: %s\n",step,what); bad=1;}
}
static void configure(void) {
    struct phase p=phases[step];
    struct wl_array states;
    wl_array_init(&states);
    uint32_t *v=wl_array_add(&states,sizeof *v); *v=XDG_TOPLEVEL_STATE_ACTIVATED;
    if(changing && effects && step>=5) ext_background_effect_manager_v1_send_capabilities(effects,p.cap);
    if(fraction) wp_fractional_scale_v1_send_preferred_scale(fraction,p.scale);
    xdg_toplevel_send_configure(toplevel,p.w,p.h,&states);
    requested=wl_display_next_serial(display);
    xdg_surface_send_configure(xdg,requested);
    wl_array_release(&states);
}
static void frame_check(R *buffer) {
    struct wl_shm_buffer *shm=wl_shm_buffer_get(buffer);
    check(shm!=NULL,"non-shm buffer");
    if(!shm || step>=nsteps)return;
    struct phase p=phases[step];
    int w=wl_shm_buffer_get_width(shm),h=wl_shm_buffer_get_height(shm);
    int stride=wl_shm_buffer_get_stride(shm);
    int format=wl_shm_buffer_get_format(shm);
    check(w>0 && h>0 && w<8192 && h<8192 && stride>=w*4,"unsafe dimensions");
    if(bad)return;
    int need_alpha=!local && p.cap;
    check(format==WL_SHM_FORMAT_ARGB8888 || (!need_alpha && format==WL_SHM_FORMAT_XRGB8888),"unexpected wl_shm format");
    check(acked==requested,"unacknowledged configure");
    check(w==(p.w*p.scale+60)/120 && h==(p.h*p.scale+60)/120,"incorrect physical buffer dimensions");
    check((vx==p.w && vy==p.h) || (vx==-1 && vy==-1 && w==p.w*scale && h==p.h*scale),"incorrect viewport");
    if(need_alpha){
        check(blur_set && blur.x==0 && blur.y==0 && blur.w==p.w && blur.h==p.h,"blur region not in surface coordinates");
    }
    wl_shm_buffer_begin_access(shm);
    unsigned char *data=wl_shm_buffer_get_data(shm);
    unsigned bad_alpha=0, translucent=0, solid=0, transparent=0, body_alpha=0;
    for(int y=0;y<h;y++){
        uint32_t *row=(uint32_t*)(data+y*stride);
        for(int x=0;x<w;x++) {
            uint32_t px=row[x],a=format==WL_SHM_FORMAT_ARGB8888?px>>24:255;
            if((px&255)>a || ((px>>8)&255)>a || ((px>>16)&255)>a) ++bad_alpha;
            if(y>=(32*p.scale+60)/120 && a<255) ++body_alpha;
            if(a>0 && a<255) ++translucent;
            if(!a) ++transparent;
            if(a==255) ++solid;
        }
    }
    char out[180];
    snprintf(out,sizeof out,"build/waytest/%s-%d.png",click?"click":local?"local":changing?"caps":"desktop",step);
    cairo_surface_t *img=cairo_image_surface_create_for_data(data,format==WL_SHM_FORMAT_ARGB8888?CAIRO_FORMAT_ARGB32:CAIRO_FORMAT_RGB24,w,h,stride);
    check(!cairo_surface_write_to_png(img,out),"could not save shm buffer");
    cairo_surface_destroy(img);
    wl_shm_buffer_end_access(shm);
    printf("phase %d surface=%dx%d scale=%d/120 buffer=%dx%d viewport=%dx%d blur=(%d,%d %dx%d) transparent=%u translucent=%u solid=%u premultiply_errors=%u ack=%u\n",
           step,p.w,p.h,p.scale,w,h,vx,vy,blur.x,blur.y,blur.w,blur.h,transparent,translucent,solid,bad_alpha,acked);
    check(solid>500,"no opaque foreground");
    check(!bad_alpha,"channel values exceed alpha");
    if(need_alpha) check(translucent>(unsigned)w*h/10,"missing desktop transparency");
    else check(!body_alpha,"fallback content must be opaque");
    step++;
}
static void commit(void) {
    if(!got_initial && xdg && toplevel){
        check(!attached,"initial null commit missing");
        got_initial=1;
        configure();
        return;
    }
    int had_buffer=attached!=NULL;
    if(attached){
        frame_check(attached);
        wl_buffer_send_release(attached);
        attached=NULL;
    }
    if(callback) {
        wl_callback_send_done(callback,(uint32_t)milliseconds());
        wl_resource_destroy(callback);
        callback=NULL;
    }
    if(!had_buffer || closed)return;
    if(step>=nsteps || bad){
        xdg_toplevel_send_close(toplevel);
        closed=1;
    } else {
        if(click && step==1) {
            assert(pointer);
            uint32_t stamp=milliseconds();
            wl_pointer_send_enter(pointer,wl_display_next_serial(display),surface,wl_fixed_from_int(710),wl_fixed_from_int(15));
            wl_pointer_send_button(pointer,wl_display_next_serial(display),stamp,272,1);
            wl_pointer_send_button(pointer,wl_display_next_serial(display),stamp+10,272,0);
        }
        configure();
    }
}
static R *make(struct wl_client *,const struct wl_interface *,int,uint32_t);
static void release(R *r) {
    if(!strcmp(wl_resource_get_class(r),"wl_region"))free(wl_resource_get_user_data(r));
    if(r==attached)attached=NULL;
    if(r==callback)callback=NULL;
    if(r==surface)surface=NULL;
    if(r==fraction)fraction=NULL;
    if(r==viewer)viewer=NULL;
    if(r==effects)effects=NULL;
    if(r==xdg)xdg=NULL;
    if(r==toplevel)toplevel=NULL;
}
static int dispatch(const void *impl,void *target,uint32_t opcode,const struct wl_message *msg,union wl_argument *a) {
    (void)impl;(void)opcode;
    R *r=target;
    const char *cls=wl_resource_get_class(r),*m=msg->name;
    struct wl_client *c=wl_resource_get_client(r);
    int ver=wl_resource_get_version(r);
    if(trace)fprintf(stderr,"%s@%u.%s\n",cls,wl_resource_get_id(r),m);
    #define IS(C,M) (!strcmp(cls,#C) && !strcmp(m,#M))
    if(!strcmp(m,"destroy") || !strcmp(m,"release")) {
        if(!strcmp(cls,"ext_background_effect_surface_v1")) {blur_set=0;blur=(struct box){0};}
        wl_resource_destroy(r);
    }
    else if(IS(wl_compositor,create_surface)){
        R *created=make(c,&wl_surface_interface,ver,a[0].n);
        if(!surface)surface=created;
    }
    else if(IS(wl_seat,get_pointer))pointer=make(c,&wl_pointer_interface,ver,a[0].n);
    else if(IS(wl_pointer,set_cursor)){}
    else if(IS(wl_surface,attach) && r!=surface)cursor_buffer=(R*)a[0].o;
    else if(IS(wl_surface,commit) && r!=surface) {
        if(cursor_buffer)wl_buffer_send_release(cursor_buffer);
        cursor_buffer=NULL;
    }
    else if(IS(wl_compositor,create_region)){
        R *reg=make(c,&wl_region_interface,1,a[0].n);
        wl_resource_set_user_data(reg,calloc(1,sizeof(struct box)));
    }
    else if(IS(wl_region,add)){
        struct box *b=wl_resource_get_user_data(r);
        *b=(struct box){a[0].i,a[1].i,a[2].i,a[3].i};
    }
    else if(IS(wl_surface,attach)) attached=(R*)a[0].o;
    else if(IS(wl_surface,commit))commit();
    else if(IS(wl_surface,frame))callback=make(c,&wl_callback_interface,1,a[0].n);
    else if(IS(wl_surface,set_buffer_scale))scale=a[0].i;
    else if(IS(xdg_wm_base,get_xdg_surface)){
        assert((R*)a[1].o==surface);
        xdg=make(c,&xdg_surface_interface,ver,a[0].n);
    }
    else if(IS(xdg_surface,get_toplevel))toplevel=make(c,&xdg_toplevel_interface,ver,a[0].n);
    else if(IS(xdg_surface,ack_configure))acked=a[0].u;
    else if(IS(wp_viewporter,get_viewport)){
        assert((R*)a[1].o==surface);
        viewer=make(c,&wp_viewport_interface,1,a[0].n);
    }
    else if(IS(wp_viewport,set_destination)){vx=a[0].i;vy=a[1].i;}
    else if(IS(wp_fractional_scale_manager_v1,get_fractional_scale)){
        assert((R*)a[1].o==surface);
        fraction=make(c,&wp_fractional_scale_v1_interface,1,a[0].n);
    }
    else if(IS(ext_background_effect_manager_v1,get_background_effect)){
        assert((R*)a[1].o==surface);
        make(c,&ext_background_effect_surface_v1_interface,1,a[0].n);
    }
    else if(IS(ext_background_effect_surface_v1,set_blur_region)){
        R *reg=(R*)a[0].o;
        blur=reg?*(struct box*)wl_resource_get_user_data(reg):(struct box){0};
        blur_set=reg!=NULL;
    }
    else if(IS(wl_surface,damage) || IS(wl_surface,damage_buffer) || IS(wl_surface,set_input_region) ||
            IS(wl_surface,set_opaque_region) || IS(xdg_toplevel,set_title) || IS(xdg_toplevel,set_app_id) ||
            IS(xdg_toplevel,set_min_size) || IS(xdg_toplevel,set_max_size) || IS(xdg_surface,set_window_geometry) ||
            IS(xdg_wm_base,pong) || IS(wp_viewport,set_source)) {}
    else { fprintf(stderr,"Unhandled request %s.%s\n",cls,m);bad=1; }
    return 0;
}
static R *make(struct wl_client *c,const struct wl_interface *iface,int version,uint32_t id){
    R *r=wl_resource_create(c,iface,version,id);
    assert(r);
    wl_resource_set_dispatcher(r,dispatch,NULL,NULL,release);
    return r;
}
static void bind_global(struct wl_client *c,void *data,uint32_t version,uint32_t id){
    const struct wl_interface *iface=data;
    R *r=make(c,iface,version,id);
    if(iface==&wl_seat_interface) wl_seat_send_capabilities(r,WL_SEAT_CAPABILITY_POINTER);
    if(iface==&ext_background_effect_manager_v1_interface){
        effects=r;
        ext_background_effect_manager_v1_send_capabilities(effects,1);
    }
}
static void advertise(const struct wl_interface *iface,int version) {
    assert(wl_global_create(display,iface,version,(void*)iface,bind_global));
}
int main(int argc,char **argv) {
    assert(argc>=2);
    signal(SIGPIPE,SIG_IGN);
    setbuf(stdout,NULL);
    click=getenv("WAYTEST_CLICK")!=NULL;
    local=getenv("WAYTEST_LOCAL")!=NULL;
    trace=getenv("WAYTEST_TRACE")!=NULL;
    changing=getenv("WAYTEST_CAPS")!=NULL;
    if(changing)nsteps=7;
    int fds[2];
    assert(!socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,fds));
    pid_t child=fork();
    assert(child>=0);
    if(!child){
        prctl(PR_SET_PDEATHSIG,SIGTERM);
        close(fds[0]);
        assert(!fcntl(fds[1],F_SETFD,0));
        char name[64];
        snprintf(name,sizeof name,"%d",fds[1]);
        setenv("WAYLAND_SOCKET",name,1);
        setenv("WAYLAND_DISPLAY","waytest-private-no-desktop",1);
        unsetenv("DISPLAY");
        execv(argv[1],argv+1);
        perror("execv");_exit(127);
    }
    close(fds[1]);
    display=wl_display_create();assert(display);
    assert(wl_display_init_shm(display)==0);
    advertise(&wl_compositor_interface,4);
    if(click)advertise(&wl_seat_interface,1);
    advertise(&xdg_wm_base_interface,4);
    advertise(&wp_viewporter_interface,1);
    advertise(&wp_fractional_scale_manager_v1_interface,1);
    if(!local)advertise(&ext_background_effect_manager_v1_interface,1);
    assert(wl_client_create(display,fds[0]));
    struct wl_event_loop *loop=wl_display_get_event_loop(display);
    int status=0,finished=0;
    uint64_t start=milliseconds();
    while(milliseconds()-start<12000){
        wl_display_flush_clients(display);
        if(wl_event_loop_dispatch(loop,30)<0 && errno!=EINTR)break;
        if(waitpid(child,&status,WNOHANG)==child){finished=1;break;}
    }
    if(!finished) {kill(child,SIGTERM);waitpid(child,&status,0);}
    wl_display_destroy_clients(display);
    wl_display_destroy(display);
    check(finished && WIFEXITED(status) && WEXITSTATUS(status)==0,"client exit");
    check(closed && step==nsteps,"configure/close sequence incomplete");
    printf("Wayland private socket: %d/%d frames, closed=%d status=%d %s\n",step,nsteps,closed,status,bad?"FAILED":"PASS");
    return bad;
}

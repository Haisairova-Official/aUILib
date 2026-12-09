/* Linux host selection. Explicit --wayland never silently uses XWayland. */
#include "demo.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
int x11_main(int,char **);
int wayland_main(int,char **);
void x11_flush(void);
void wayland_flush(void);
void x11_text(int,int,int,int,uint32_t,const char *);
void wayland_text(int,int,int,int,uint32_t,const char *);
#if defined(AUI_PLATFORM_WAYLAND) && !defined(AUI_PLATFORM_X11)
#define host_entry wayland_main
#define host_draw wayland_text
#define host_sync wayland_flush
#define unsupported "--x11"
#elif defined(AUI_PLATFORM_X11) && !defined(AUI_PLATFORM_WAYLAND)
#define host_entry x11_main
#define host_draw x11_text
#define host_sync x11_flush
#define unsupported "--wayland"
#endif
#ifdef host_entry
void host_text(int x,int y,int size,int weight,uint32_t rgb,const char *text) {
    host_draw(x,y,size,weight,rgb,text);
}
void host_flush(void) { host_sync(); }
int main(int argc,char **argv) {
    int n=1;
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],unsupported)) return 2;
        if(strcmp(argv[i],"--wayland") && strcmp(argv[i],"--x11")) argv[n++]=argv[i];
    }
    argv[n]=NULL;
    return host_entry(n,argv);
}
#else
static int native;
void host_text(int x,int y,int size,int weight,uint32_t rgb,const char *text) {
    (native?wayland_text:x11_text)(x,y,size,weight,rgb,text);
}
void host_flush(void) { (native?wayland_flush:x11_flush)(); }
int main(int argc,char **argv) {
    int wl=0,x11=0,n=1;
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"--wayland")) wl=1;
        else if(!strcmp(argv[i],"--x11")) x11=1;
        else argv[n++]=argv[i];
    }
    argv[n]=NULL;
    if(wl && x11) return 2;
    native=wl || (!x11 && (getenv("WAYLAND_DISPLAY") || getenv("WAYLAND_SOCKET")));
    if(native) {
        int status=wayland_main(n,argv);
        if(status!=4) return status;
        if(wl || !getenv("DISPLAY")) {
            fputs("Cannot connect to a Wayland compositor with xdg-shell.\n",stderr);
            return 1;
        }
        native=0;
    }
    return x11_main(n,argv);
}

#endif

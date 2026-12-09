/* Three independently connected windows and a worker. Use only the isolated
 * lab socket. Keep every launch deterministic about fd ownership. */
#define _POSIX_C_SOURCE 200809L
#include "aui_wait.h"
#include <assert.h>
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static int fds(void) {
    DIR *d=opendir("/proc/self/fd");
    assert(d);
    int count=0;
    while(readdir(d)) ++count;
    closedir(d);
    return count;
}

static void *notify(void *fd) {
    struct timespec t={0,35000000};
    nanosleep(&t,NULL);
    assert(aui_wake_signal(*(int *)fd)==1);
    return NULL;
}

int main(int argc,char **argv) {
    const char *socket=getenv("WAYLAND_DISPLAY");
    struct stat st;
    if(argc!=2 || !socket || socket[0]!='/' || strcmp(socket,argv[1]) ||
       getenv("WAYLAND_SOCKET") || stat(socket,&st) || !S_ISSOCK(st.st_mode)) return 2;
    /* The first pthread can lazily create emulation resources in QEMU. */
    int worker=aui_wake_open();
    assert(worker>=0);
    pthread_t thread;
    assert(!pthread_create(&thread,NULL,notify,&worker));
    AuiWaitSource sources[4]={0};
    sources[3]=(AuiWaitSource){.fd=worker,.events=AUI_WAIT_READ};
    uint64_t start=aui_wait_now();
    assert(aui_wait(sources+3,1,-1)==1 && sources[3].revents==AUI_WAIT_READ);
    assert(aui_wait_now()>=start+15 && !pthread_join(thread,NULL));
    assert(aui_wake_take(worker)==1 && aui_wake_take(worker)==0);
    int baseline=fds();
    unsigned scaled=0;
    for(int n=0;n<100;++n) {
        for(int i=0;i<3;i++) {
            sources[i].window=aui_window_create("Wait","org.auilib.Wait",200,150);
            assert(sources[i].window);
        }
        int mask=0,signaled=0;
        if(n==0) assert(!pthread_create(&thread,NULL,notify,&worker));
        else assert(aui_wake_signal(worker)==1);
        sources[3].deadline_ms=aui_wait_now()+5000;
        while(mask!=7 || !signaled) {
            int count=aui_wait(sources,4,-1);
            assert(count>0 && !(sources[3].revents&AUI_WAIT_TIMER));
            if(sources[3].revents&AUI_WAIT_READ) {
                assert(aui_wake_take(worker)==1);
                signaled++;
            }
            for(int i=0;i<3;++i) if(sources[i].revents&AUI_WAIT_WINDOW) {
                void *w=sources[i].window;
                AuiWindowEvent e;
                int rc=aui_window_poll(w,&e,0);
                assert(rc>=0);
                if(!rc) continue;
                assert(e.kind!=AUI_WIN_CLOSE && e.kind!=AUI_WIN_RESET);
                if(e.kind==AUI_WIN_RESIZE && !(mask&(1<<i))) {
                    AuiSurface s;
                    assert(aui_window_begin(w,&s)==1);
                    s.pixels[0]=0xff336688;
                    assert(aui_window_present(w)==1);
                    mask |= 1<<i;
                    if(aui_window_scale(w)==210) ++scaled;
                }
            }
        }
        if(!n) assert(!pthread_join(thread,NULL));
        assert(signaled==1);
        for(int i=0;i<3;++i) aui_window_destroy(sources[(i*(1+n%2)+n)%3].window);
        assert(fds()==baseline);
    }
    assert(aui_wake_close(worker)==0 && fds()==baseline-1);
    printf("WAITSET windows=300 cycles=100 worker=100 scaled=%u fds=%d->%d\n",scaled,baseline,baseline-1);
    assert(scaled==300);
}

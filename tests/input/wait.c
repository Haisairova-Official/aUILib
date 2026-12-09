/* No compositor or physical keyboard needed. Interpose only the display
 * transport. Exercise the real assembly queue, payload, poll and destructor. */
#define _GNU_SOURCE
#include "aui_native.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

extern AuiWindowEvent *aui_queue_event(void *, int);
extern AuiWindowEvent *aui_packet_push(void *, int, void *);
typedef struct Slot Slot;
struct Slot {
    void (*run)(void *, void *, int, Slot *);
    void *context;
    uint64_t deadline;
    int fd;
    short events, revents;
};
_Static_assert(sizeof(Slot) == 32 && TEST_WAIT_BASE + TEST_WAIT_N * 32 <= TEST_WINDOW_BYTES, "slot layout");
_Static_assert(sizeof(AuiWindowEvent) == 32, "ABI drift");
static int display[2], flushes, flush_blocked, disconnected;
static void *window;
static Slot *slots;
static AuiWindowEvent event;
static uint64_t now(void) {
    struct timespec t;
    assert(!clock_gettime(CLOCK_MONOTONIC,&t));
    return (uint64_t)t.tv_sec * 1000 + (uint64_t)t.tv_nsec / 1000000;
}
static int interrupt_once, first_ms, retry_ms;
extern int __real_poll(struct pollfd *, nfds_t, int);
int __wrap_poll(struct pollfd *fds, nfds_t n, int ms) {
    if(interrupt_once && ms>0){
        interrupt_once=0;
        first_ms=ms;
        usleep(18000);
        errno=EINTR;
        return -1;
    }
    if(first_ms && !retry_ms)retry_ms=ms;
    return __real_poll(fds,n,ms);
}

int wl_display_get_fd(void *p){assert(p==display);return display[0];}
int wl_display_dispatch_pending(void *p){assert(p==display);return 0;}
int wl_display_flush(void *p){
    assert(p==display);
    flushes++;
    if(flush_blocked){flush_blocked=0;errno=EAGAIN;return -1;}
    return 0;
}
int wl_display_dispatch(void *p){
    char msg;
    assert(p==display);
    if(read(display[0],&msg,1)!=1)return -1;
    if(msg=='B'){
        slots[0]=(Slot){0};
        aui_queue_event(window,AUI_WIN_BLUR);
    }else{
        assert(msg=='K');
        aui_queue_event(window,AUI_WIN_KEY);
    }
    return 0;
}
void wl_display_disconnect(void *p){assert(p==display);disconnected++;}

/* Count packet releases even in a normal build without sanitizers. */
static void *packets[128];
static int outstanding;
extern void __real_free(void *);
void __wrap_free(void *p){
    for(int i=0;i<outstanding;i++)
        if(p==packets[i]){packets[i]=packets[--outstanding];break;}
    __real_free(p);
}
static void packet(const char *text){
    size_t n=strlen(text);
    uint64_t *p=malloc(sizeof(*p)+n);
    assert(p && outstanding<128);
    *p=n;
    memcpy(p+1,text,n);
    packets[outstanding++]=p;
    aui_packet_push(window,100,p);
}
static void expect_payload(const char *s){
    int n=-1;
    const void *p=aui_window_payload(window,&n);
    if(!s){assert(!p && !n);return;}
    assert(p && (int)strlen(s)==n && !memcmp(p,s,n));
    assert(aui_window_payload(window,NULL)==p);
}
static void payloads(void){
    packet("候选");
    packet("提交 🍵");
    assert(outstanding==2);
    assert(aui_window_poll(window,&event,0)==1 && event.kind==100);
    expect_payload("候选");
    assert(outstanding==2);
    assert(aui_window_poll(window,&event,0)==1 && event.kind==100);
    expect_payload("提交 🍵");
    assert(outstanding==1);
    assert(!aui_window_poll(window,&event,0));
    expect_payload(NULL);
    assert(!outstanding);
    for(int i=0;i<128;i++)packet("overflow");
    assert(!outstanding);
    assert(aui_window_poll(window,&event,0)==1 && event.kind==AUI_WIN_RESET);
    expect_payload(NULL);
    assert(!aui_window_poll(window,&event,0));
    for(int i=0;i<127;i++)packet("overflow mixed with KEY");
    aui_queue_event(window,AUI_WIN_KEY);
    assert(!outstanding);
    assert(aui_window_poll(window,&event,0)==1 && event.kind==AUI_WIN_RESET);
    expect_payload(NULL);
    assert(!aui_window_poll(window,&event,0));
}

static int fired;
static void ready(void *w,void *context,int revents,Slot *s){
    assert(w==window && context==&fired);
    if(s->fd>=0){
        char c;
        assert((revents&POLLIN) && read(s->fd,&c,1)==1 && c=='x');
    }else assert(!revents && now()>=s->deadline);
    fired++;
    *s=(Slot){0};
    aui_queue_event(w,AUI_WIN_READY);
}
static void waits(void){
    uint64_t t=now();
    assert(!aui_window_poll(window,&event,0) && now()-t<100);
    interrupt_once=1;
    t=now();
    assert(!aui_window_poll(window,&event,60));
    assert(!interrupt_once && first_ms>0 && retry_ms>0 && retry_ms<=first_ms-12);
    assert(now()-t>=55 && now()-t<350);
    int old=flushes;
    flush_blocked=1;
    assert(!aui_window_poll(window,&event,100));
    assert(flushes>=old+2);
    slots[0]=(Slot){ready,&fired,now()+20,-1,0,0};
    assert(aui_window_poll(window,&event,-1)==1 && event.kind==AUI_WIN_READY && fired==1);
    /* A simultaneous keyboard leave invalidates the previously due timer. */
    slots[0]=(Slot){ready,&fired,now(),-1,0,0};
    assert(write(display[1],"B",1)==1);
    assert(aui_window_poll(window,&event,-1)==1 && event.kind==AUI_WIN_BLUR && fired==1);
    int pipefd[2];
    assert(!pipe2(pipefd,O_NONBLOCK|O_CLOEXEC));
    slots[TEST_WAIT_N-1]=(Slot){ready,&fired,0,pipefd[0],POLLIN,0};
    assert(write(pipefd[1],"x",1)==1);
    assert(aui_window_poll(window,&event,-1)==1 && event.kind==AUI_WIN_READY && fired==2);
    /* The ready descriptor must be serviced while the UI has queued work. */
    for(int i=0;i<64;i++)aui_queue_event(window,AUI_WIN_MOTION);
    slots[1]=(Slot){ready,&fired,0,pipefd[0],POLLIN,0};
    assert(write(pipefd[1],"x",1)==1);
    for(int i=0;i<64;i++){
        assert(aui_window_poll(window,&event,-1)==1 && event.kind==AUI_WIN_MOTION);
        assert(fired==3);
    }
    assert(aui_window_poll(window,&event,0)==1 && event.kind==AUI_WIN_READY);
    assert(!aui_window_poll(window,&event,0));
    close(pipefd[0]);close(pipefd[1]);
}
int main(void){
    alarm(5);
    assert(!socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,display));
    window=calloc(1,TEST_WINDOW_BYTES);
    assert(window);
    *(void **)window=display;
    slots=(Slot *)((char *)window+TEST_WAIT_BASE);
    payloads();
    waits();
    close(display[1]);
    assert(aui_window_poll(window,&event,100)==-1);
    close(display[0]);
    /* Keep one packet in flight and one queued when destroying the window. */
    assert(!socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,display));
    packet("visible");
    packet("queued");
    assert(aui_window_poll(window,&event,0)==1 && event.kind==100);
    expect_payload("visible");
    aui_window_destroy(window);
    assert(!outstanding && disconnected==1);
    close(display[0]);close(display[1]);
    puts("wait: deadlines, EINTR, backpressure, queued IO, dispatch order, RESET and packet ownership OK");
    return 0;
}

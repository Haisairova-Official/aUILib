/* Interpose only the display transport and poll timing. The production
 * wait, monotonic clock, descriptor readiness and callbacks remain real. */
#define _GNU_SOURCE
#include "aui_wait.h"
#include <assert.h>
#include <errno.h>
#include <poll.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
_Static_assert(sizeof(AuiWaitSource)==32 && offsetof(AuiWaitSource,revents)==24,"wait ABI");
static int pairs[3][2], io[2], worker[2], block_once, pending, polls, interrupt_once;
static void *windows[3];
static int *state(void *p, int off) {return (int *)((char *)p+off);}
int wl_display_get_fd(int *p){return p[0];}
int wl_display_dispatch_pending(int *p) {
    if (pending && p==pairs[2]) {
        *state(windows[0],TEST_TAIL)=1;
        pending=0;
    }
    return 0;
}
int wl_display_flush(int *p) {
    if (p==pairs[0] && block_once) {block_once=0;errno=EAGAIN;return -1;}
    return 0;
}
extern int __real_poll(struct pollfd *,nfds_t,int);
int __wrap_poll(struct pollfd *p,nfds_t n,int ms) {
    polls++;
    if (interrupt_once) {interrupt_once=0;usleep(12000);errno=EINTR;return -1;}
    return __real_poll(p,n,ms);
}
typedef struct { void (*cb)(void); void *context; uint64_t deadline; int fd; short events,revents; } Slot;
#if TEST_WAIT_N
static void live(void){assert(0 && "wait set must leave dispatch to aui_window_poll");}
#endif
static void drain(int fd) {char c;assert(read(fd,&c,1)==1 && c=='a');}
static void send_one(int fd) {assert(write(fd,"a",1)==1);}
int main(void) {
    AuiWaitSource s[AUI_WAIT_MAX]={0};
    for(int i=0;i<AUI_WAIT_MAX;i++)s[i].fd=-1;
    assert(aui_wait(NULL,1,0)==-1 && aui_wait(s,0,0)==-1 && aui_wait(s,17,0)==-1);
    s[0].events=2;assert(aui_wait(s,1,0)==-1);s[0].events=0;
    s[0].fd=-2;assert(aui_wait(s,1,0)==-1);s[0].fd=-1;
    assert(aui_wait(s,AUI_WAIT_MAX,0)==0);
    for(int i=0;i<3;++i) {
        assert(socketpair(AF_UNIX,SOCK_STREAM,0,pairs[i])==0);
        s[i].window=windows[i]=calloc(1,TEST_WINDOW_BYTES);
        assert(windows[i]);
        *(int **)windows[i]=pairs[i];
    }
    assert(!pipe(io) && !pipe(worker));
    s[3].fd=worker[0];s[3].events=AUI_WAIT_READ;
    assert(!aui_wait(s,4,0));
    pending=1;
    assert(aui_wait(s,4,1000)==1 && s[0].revents==AUI_WAIT_WINDOW);
    *state(windows[0],TEST_TAIL)=0;
    block_once=1;
    assert(aui_wait(s,4,1000)==1 && s[0].revents==AUI_WAIT_WINDOW);
    send_one(pairs[1][1]);send_one(worker[1]);
    s[3].deadline_ms=aui_wait_now();
    assert(aui_wait(s,4,-1)==2 && s[1].revents==AUI_WAIT_WINDOW);
    assert(s[3].revents==(AUI_WAIT_READ|AUI_WAIT_TIMER));
    drain(pairs[1][0]);drain(worker[0]);s[3].deadline_ms=0;
    uint64_t before=aui_wait_now();
    s[4].deadline_ms=before+35;
    interrupt_once=1;polls=0;
    assert(aui_wait(s,5,1000)==1 && s[4].revents==AUI_WAIT_TIMER && polls==2);
    assert(aui_wait_now()>=before+35 && aui_wait_now()<before+500);
    s[4].deadline_ms=0;
#if TEST_WAIT_N
    Slot *repeat=(Slot *)state(windows[0],TEST_WAIT_BASE);
    Slot *transfer=(Slot *)state(windows[1],TEST_WAIT_BASE)+TEST_WAIT_N-1;
    *repeat=(Slot){live,NULL,aui_wait_now()+15,-1,0,0};
    assert(aui_wait(s,4,-1)==1 && s[0].revents==AUI_WAIT_WINDOW);
    *transfer=(Slot){live,NULL,0,io[0],POLLIN,0};
    send_one(io[1]);
    send_one(worker[1]);
    /* A permanently overdue repeat and ready pipe must not mask a worker. */
    for(int i=0;i<128;i++) {
        assert(aui_wait(s,4,-1)==3);
        assert(s[0].revents==AUI_WAIT_WINDOW && s[1].revents==AUI_WAIT_WINDOW);
        assert(!s[2].revents && s[3].revents==AUI_WAIT_READ);
    }
    drain(io[0]);drain(worker[0]);repeat->cb=transfer->cb=NULL;
#endif
    polls=0;
    assert(!aui_wait(s,4,20) && polls==1);
    for(int i=0;i<3;i++) {free(windows[i]);close(pairs[i][0]);close(pairs[i][1]);}
    close(io[0]);close(io[1]);close(worker[0]);close(worker[1]);
    printf("waitset: host timer, EINTR, backpressure, 3 displays, all ready sources, %d slots OK\n",TEST_WAIT_N);
}

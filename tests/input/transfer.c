/* Real pipes and real wlwait slots. Only the display and transfer callbacks
 * are replaced. No server, desktop selection or user input is involved. */
#define _GNU_SOURCE
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct Slot Slot;
struct Slot {
    void (*run)(void *,void *,int,Slot *);
    void *context;
    uint64_t deadline;
    int fd;
    short events, revents;
};
typedef struct {uint64_t len;char bytes[];} Packet;
_Static_assert(sizeof(Slot)==32 && TEST_WAIT_N==8,"unexpected slot layout");
enum { LIMIT=1<<20, PASTE=13, DROP=17 };
extern int aui_io_send(void *,int,const void *,int);
extern int aui_io_read(void *,int,int);
extern void aui_io_cancel(void *,int);
extern void aui_io_dispose(void *);
extern int aui_wait_once(void *,int);
extern uint64_t aui_now_ms(void);
int wl_display_get_fd(void *d){(void)d;return -1;}
int wl_display_flush(void *d){(void)d;return 0;}
int wl_display_dispatch(void *d){(void)d;abort();}
void aui_queue_event(void){abort();}

static void *window;
static Slot *slot;
static int sends, reads, send_status, read_status, read_kind;
static Packet *packet;
void aui_data_received(void *w,int kind,int status,Packet *p){
    assert(w==window && (kind==PASTE||kind==DROP));
    assert(!packet && (status==1 ? p!=NULL : status<0&&!p));
    reads++;read_status=status;read_kind=kind;packet=p;
}
void aui_data_sent(void *w,int status){
    assert(w==window && (status==1||status<0));
    sends++;send_status=status;
}
static void tick(void){
    assert(aui_wait_once(window,500)==1);
}
static int nfd(void){
    DIR *d=opendir("/proc/self/fd");
    assert(d);
    int n=0;
    while(readdir(d))++n;
    closedir(d);
    return n;
}
static void closed(int fd){
    assert(fcntl(fd,F_GETFD)==-1 && errno==EBADF);
}
static void consume(const void *s,size_t n,int kind){
    assert(packet && read_kind==kind && read_status==1 && packet->len==n);
    assert(!packet->bytes[n] && !memcmp(packet->bytes,s,n));
    free(packet);packet=NULL;
}
static void channel(int f[2]){
    assert(!pipe2(f,O_CLOEXEC));
    assert(fcntl(f[1],F_SETPIPE_SZ,4096)==4096);
}
static void loopback(int n,int kind,int reverse){
    int f[2],before=sends,was=reads;
    channel(f);
    char *data=malloc(n+1), *expected=malloc(n+1);
    assert(data && expected);
    memset(data,'!',n);
    for(int i=0;i+6<=n;i+=6)memcpy(data+i,"你好",6);
    memcpy(expected,data,n);
    if(reverse)assert(!aui_io_read(window,f[0],kind));
    assert(!aui_io_send(window,f[1],data,n));
    if(!reverse)assert(!aui_io_read(window,f[0],kind));
    assert(before==sends && was==reads);
    memset(data,0,n);free(data);
    int steps=0;
    while(before==sends||was==reads){tick();assert(++steps<1100);}
    assert(send_status==1 && sends==before+1 && reads==was+1);
    consume(expected,n,kind);
    free(expected);closed(f[0]);closed(f[1]);
}
static void fragment(const char *s,int n,int expected){
    int f[2],was=reads;
    channel(f);
    assert(!aui_io_read(window,f[0],PASTE));
    assert(fcntl(f[0],F_GETFL)&O_NONBLOCK);
    assert(!(fcntl(f[1],F_GETFL)&O_NONBLOCK));
    for(int i=0;i<n;i++){
        assert(write(f[1],s+i,1)==1);
        tick();
        assert(was==reads);
    }
    close(f[1]);tick();
    assert(read_status==expected && reads==was+1);
    if(expected==1)consume(s,n,PASTE);
    else assert(!packet);
}
static void oversize(void){
    int f[2],was=reads;
    char block[4096];
    memset(block,'x',sizeof block);
    channel(f);
    assert(aui_io_send(window,f[1],block,LIMIT+1)==-3);
    closed(f[1]);close(f[0]);
    channel(f);
    assert(!aui_io_read(window,f[0],PASTE));
    for(int i=0;i<=LIMIT;i+=(int)sizeof block){
        size_t n=i==LIMIT?1:sizeof block;
        /* A capacity growth may consume a single byte and leave the pipe
         * nearly full. Drain all readable chunks before the next write. */
        assert(write(f[1],block,n)==(ssize_t)n);
        tick();
        struct pollfd rd={f[0],POLLIN,0};
        while(was==reads&&poll(&rd,1,0)>0)tick();
    }
    assert(reads==was+1 && read_status==-3 && !packet);
    closed(f[0]);close(f[1]);
}
static void timeout_case(void){
    int f[2],was=reads;
    channel(f);
    uint64_t start=aui_now_ms();
    assert(!aui_io_read(window,f[0],DROP));
    assert(slot[1].deadline>=start+5000 && slot[1].deadline<=aui_now_ms()+5000);
    slot[1].deadline=start+10; /* shorten only after asserting production delay */
    tick();
    assert(was+1==reads && read_status==-4 && read_kind==DROP);
    close(f[1]);closed(f[0]);
    channel(f);
    int before=sends;
    assert(!aui_io_send(window,f[1],"a",1));
    slot[1].deadline=aui_now_ms();tick();
    assert(before+1==sends && send_status==-4);
    close(f[0]);closed(f[1]);
}
static void clean(void){
    int was=reads,before=sends;
    int f[8][2];
    for(int i=0;i<8;i++){
        channel(f[i]);
        assert(aui_io_read(window,f[i][0],i%2?DROP:PASTE)==(i==7?-5:0));
    }
    closed(f[7][0]);
    aui_io_cancel(window,PASTE);
    for(int i=0;i<7;i++)if(!(i%2))closed(f[i][0]);
    assert(write(f[1][1],"ok",2)==2);
    close(f[1][1]);tick();tick();
    consume("ok",2,DROP);
    assert(was+1==reads);
    assert(!aui_io_send(window,f[0][1],"text",4));
    aui_io_dispose(window);aui_io_dispose(window);
    for(int i=0;i<8;i++){
        closed(f[i][0]);
        if(i<2)closed(f[i][1]);else close(f[i][1]);
    }
    assert(was+1==reads && before==sends);
    for(int i=1;i<8;i++)assert(!slot[i].run && !slot[i].context);
}
static volatile sig_atomic_t unexpected_pipe;
static void host_pipe(int sig){(void)sig;unexpected_pipe++;}
static void peer_exit(void){
    struct sigaction act={.sa_handler=host_pipe},old,check;
    sigset_t mask,prior,pending;
    sigemptyset(&act.sa_mask);
    assert(!sigaction(SIGPIPE,&act,&old));
    sigemptyset(&mask);sigaddset(&mask,SIGPIPE);
    assert(!sigprocmask(SIG_UNBLOCK,&mask,&prior));
    for(int mode=0;mode<3;mode++){
        if(mode==2){
            assert(!sigprocmask(SIG_BLOCK,&mask,NULL));
            assert(!raise(SIGPIPE));
        }
        int f[2],before=sends;
        channel(f);
        assert(!aui_io_send(window,f[1],"x",1));
        close(f[0]);
        if(!mode)tick();
        else {
            /* Simulate peer closing after poll reported POLLOUT. */
            Slot *s=&slot[1];
            assert(s->run);
            s->run(window,s->context,POLLOUT,s);
        }
        assert(sends==before+1 && send_status==-2);
        closed(f[1]);
        assert(!sigpending(&pending) && sigismember(&pending,SIGPIPE)==(mode==2));
        assert(!sigprocmask(SIG_BLOCK,NULL,&pending) && sigismember(&pending,SIGPIPE)==(mode==2));
        assert(!sigaction(SIGPIPE,NULL,&check) && check.sa_handler==host_pipe);
        assert(!unexpected_pipe);
    }
    struct timespec zero={0};
    assert(sigtimedwait(&mask,NULL,&zero)==SIGPIPE);
    assert(!sigprocmask(SIG_SETMASK,&prior,NULL));
    assert(!sigaction(SIGPIPE,&old,NULL));
}
int main(void){
    alarm(15);
    window=calloc(1,TEST_WINDOW_BYTES);
    assert(window);
    slot=(Slot *)((char *)window+TEST_WAIT_BASE);
    slot[0].context=window;
    int baseline=nfd();
    int lengths[]={0,1,4095,4096,4097,8192,65537,LIMIT};
    for(unsigned i=0;i<sizeof lengths/sizeof *lengths;i++){
        loopback(lengths[i],PASTE,0);
        loopback(lengths[i],DROP,1);
    }
    fragment("粘贴 🍵",11,1);
    fragment("x\0y",3,-1);
    fragment("\xf0\x80\x80\x80",4,-1);
    fragment("\xe4\xb8",2,-1);
    oversize();timeout_case();peer_exit();
    for(int i=0;i<100;i++)clean();
    assert(slot[0].context==window && nfd()==baseline);
    free(window);
    puts("transfer: loopback through 1 MiB, fragments, UTF-8, limits, timeouts, SIGPIPE, BUSY, cancel and FD ownership OK");
}

/* Real listener and wait loop with deterministic monotonic time. No input is
 * sent to the desktop. Keycodes passed through listener.key are evdev codes. */
#define _GNU_SOURCE
#include "aui_native.h"
#include <assert.h>
#include <linux/input-event-codes.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client-protocol.h>
#include <xkbcommon/xkbcommon.h>

extern const struct wl_keyboard_listener aui_key_listener;
extern int aui_wait_once(void *,int);
static uint64_t now=0x100000010ULL;
static unsigned char *window;
static char *keymap;
static int release_at_deadline;
static int tail(void){
    int t;
    memcpy(&t,window+TEST_TAIL,sizeof t);
    return t;
}
static AuiWindowEvent latest(void){
    AuiWindowEvent e;
    memcpy(&e,window+TEST_QUEUE+((tail()+127)&127)*sizeof e,sizeof e);
    return e;
}
#define last latest()
#define count tail()
static uint32_t serial;

int __wrap_clock_gettime(clockid_t clock,struct timespec *t){
    assert(clock==CLOCK_MONOTONIC);
    *t=(struct timespec){.tv_sec=(time_t)(now/1000),.tv_nsec=(long)(now%1000)*1000000};
    return 0;
}
int __wrap_poll(struct pollfd *fds,nfds_t n,int ms){
    assert(n==TEST_WAIT_N+1 && ms>=0 && ms<=10000);
    now+=(uint64_t)ms;
    for(nfds_t i=0;i<n;i++)fds[i].revents=0;
    if(!release_at_deadline)return 0;
    fds[0].revents=POLLIN;
    return 1;
}
extern AuiWindowEvent *aui_queue_event(void *w,int kind);
static void keyboard(int key,int pressed){
    int n=count;
    aui_key_listener.key(window,NULL,++serial,(uint32_t)now,key,pressed);
    assert(count==n+1 && last.kind==AUI_WIN_KEY && last.value==pressed && last.serial==serial);
}
int wl_display_get_fd(struct wl_display *d){(void)d;return -1;}
int wl_display_flush(struct wl_display *d){(void)d;return 0;}
int wl_display_dispatch(struct wl_display *d){
    (void)d;
    assert(release_at_deadline);
    keyboard(release_at_deadline,0);
    release_at_deadline=0;
    return 1;
}
static void info(int rate,int delay){
    assert(aui_key_listener.repeat_info);
    aui_key_listener.repeat_info(window,NULL,rate,delay);
}
static void map(void){
    int fd=memfd_create("repeat-clock",MFD_CLOEXEC);
    size_t length=strlen(keymap)+1;
    assert(fd>=0 && write(fd,keymap,length)==(ssize_t)length);
    aui_key_listener.keymap(window,NULL,WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1,fd,length);
    struct xkb_state *s;
    memcpy(&s,window+TEST_XKB,sizeof s);
    assert(s);
}
static void silent(int ms){
    uint64_t start=now;
    int n=count;
    int rc=aui_wait_once(window,ms);
    if(rc||count!=n||now!=start+(unsigned)ms)fprintf(stderr,"silent t=%lu ms=%d elapsed=%lu rc=%d count=%d->%d last=%u\n",start,ms,now-start,rc,n,count,last.code);
    assert(!rc && count==n && now==start+(unsigned)ms);
}
static void repeat(uint64_t deadline,uint32_t sym){
    int n=count;
    assert(aui_wait_once(window,-1)==1);
    assert(now==deadline && n+1==count);
    assert(last.kind==AUI_WIN_KEY && last.value==2 && last.serial==0 && last.code==sym);
}
static void no_timer(void){
    void *callback;
    memcpy(&callback,window+TEST_WAIT_BASE,sizeof callback);
    assert(!callback);
    silent(1000);
}
int main(void){
    window=calloc(1,TEST_WINDOW_BYTES);
    struct xkb_context *ctx=xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    assert(ctx && window);
    struct xkb_rule_names names={.rules="evdev",.model="pc105",.layout="us",.options=""};
    struct xkb_keymap *km=xkb_keymap_new_from_names(ctx,&names,XKB_KEYMAP_COMPILE_NO_FLAGS);
    assert(km);
    keymap=xkb_keymap_get_as_string(km,XKB_KEYMAP_FORMAT_TEXT_V1);
    assert(keymap);
    xkb_keymap_unref(km);
    xkb_context_unref(ctx);
    map();

    /* A v1 keyboard has no repeat_info. Remain silent until configured. */
    keyboard(KEY_A,1);no_timer();keyboard(KEY_A,0);
    info(35,250);
    keyboard(KEY_LEFTSHIFT,1);no_timer();keyboard(KEY_LEFTSHIFT,0);
    keyboard(KEY_BACKSPACE,1);
    uint64_t start=now;
    silent(249);
    for(int i=0;i<=70;i++)repeat(start+250+i*1000/35,XKB_KEY_BackSpace);
    assert(now==start+2250);
    keyboard(KEY_BACKSPACE,0);no_timer();

    /* Subsequent letters replace the old repeating key. Releasing the
     * previous key must not cancel the new timer. */
    keyboard(KEY_A,1);silent(80);
    keyboard(KEY_LEFT,1);silent(50);keyboard(KEY_A,0);
    repeat(now+200,XKB_KEY_Left);
    keyboard(KEY_LEFT,0);no_timer();
    keyboard(KEY_A,1);
    repeat(now+250,XKB_KEY_a);
    assert(last.unicode=='a');
    aui_key_listener.modifiers(window,NULL,++serial,1,0,0,0);
    repeat(now+28,XKB_KEY_A);
    assert(last.unicode=='A' && (last.modifiers&1));
    aui_key_listener.modifiers(window,NULL,++serial,0,0,0,0);
    keyboard(KEY_A,0);no_timer();

    /* Update first-delay relative to press. Change the rate after the
     * first tick relative to now, without a second initial delay. */
    keyboard(KEY_RIGHT,1);silent(100);info(20,180);
    silent(79);repeat(now+1,XKB_KEY_Right);
    silent(12);info(25,999);
    repeat(now+40,XKB_KEY_Right);
    now+=8000;
    repeat(now,XKB_KEY_Right);
    silent(1);
    info(0,250);no_timer();
    keyboard(KEY_RIGHT,0);keyboard(KEY_LEFT,1);no_timer();keyboard(KEY_LEFT,0);

    /* A release arriving on the same dispatch as a due timer wins. */
    info(35,250);
    keyboard(KEY_BACKSPACE,1);
    int n=count;
    start=now;
    release_at_deadline=KEY_BACKSPACE;
    assert(aui_wait_once(window,-1)==1 && now==start+250 && count==n+1);
    assert(last.kind==AUI_WIN_KEY && !last.value && last.code==XKB_KEY_BackSpace);
    no_timer();
    keyboard(KEY_LEFT,1);
    aui_key_listener.leave(window,NULL,++serial,NULL);
    assert(last.kind==AUI_WIN_BLUR);
    no_timer();
    info(35,250);keyboard(KEY_LEFT,1);map();no_timer();

    /* Saturating the real event queue cancels active repeat. */
    info(35,250);keyboard(KEY_LEFT,1);
    for(int i=0;i<128;i++){
        if(aui_queue_event(window,AUI_WIN_MOTION)->kind==AUI_WIN_RESET)break;
    }
    assert(last.kind==AUI_WIN_RESET);
    no_timer();
    struct xkb_state *state;
    memcpy(&state,window+TEST_XKB,sizeof state);
    xkb_state_unref(state);
    free(keymap);free(window);
    puts("repeat: 35 Hz / 250 ms, drift, dynamic timing, no bursts, release race, blur and keymap reset OK");
}

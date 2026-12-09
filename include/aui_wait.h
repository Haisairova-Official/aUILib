#ifndef AUI_WAIT_H
#define AUI_WAIT_H
#include "aui_native.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Optional wlwaitset. One owner thread. Use a live window OR a borrowed
 * host fd per source. Set fd=-1 for a timer alone. Deadlines are absolute
 * monotonic milliseconds, 0 disables the timer. Reset/rearm them yourself.
 * A window notification means call aui_window_poll(window,&event,0).
 * Internal work may make progress without producing a public event. */
enum { AUI_WAIT_READ=1, AUI_WAIT_WRITE=4, AUI_WAIT_ERROR=8, AUI_WAIT_HANGUP=16,
       AUI_WAIT_INVALID=32, AUI_WAIT_TIMER=65536, AUI_WAIT_WINDOW=131072,
       AUI_WAIT_MAX=16 };
typedef struct {
    void *window;
    uint64_t deadline_ms;
    int fd, events, revents, reserved;
} AuiWaitSource;
uint64_t aui_wait_now(void);
/* Return number of ready sources, 0 on timeout or -1 on failure.
 * 1..16 sources. Negative timeout waits indefinitely. Each call replaces
 * revents. All ready sources are reported together, in caller order. */
int aui_wait(AuiWaitSource *sources, int count, int timeout_ms);

/* Optional wlwake. Nonblocking eventfd. open returns a new fd or -1.
 * Signal from any worker. Take drains every coalesced notification.
 * Signal/take return 1 on success, 0 if full/empty, -1 on error.
 * Join all producers before closing. close returns 0 on success, -1 on error. */
int aui_wake_open(void);
int aui_wake_signal(int fd);
int aui_wake_take(int fd);
int aui_wake_close(int fd);
#ifdef __cplusplus
}
#endif
#endif

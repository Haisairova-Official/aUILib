#ifndef AUI_PORTAL_H
#define AUI_PORTAL_H
#include "aui_native.h"
#ifdef __cplusplus
extern "C" {
#endif
/* portalfile and portaluri are independent Linux adapters. Each new request
 * owns a private sd-bus connection. Use on one thread. Empty parent means
 * unparented. Otherwise use "wayland:<exported token>" or "x11:<hex id>".
 * A NULL return indicates local validation or connection failure. */
enum { AUI_PORTAL_ERROR=-1, AUI_PORTAL_WAIT=0, AUI_PORTAL_OK=1, AUI_PORTAL_CANCELLED=2 };
typedef struct { uint64_t deadline_us; int fd, events; } AuiPortalWait;
void *aui_portal_choose(const char *parent,const char *title,int directory);
/* Borrowed first result, valid until free. Preserve the URI and its scheme. */
const char *aui_portal_uri(void *request);
void *aui_portal_open_uri(const char *parent,const char *uri);
/* Dispatch without blocking. On WAIT, poll fd for events (poll.h) or until
 * the absolute CLOCK_MONOTONIC microsecond deadline, UINT64_MAX for none.
 * Call once before waiting. A completed request keeps its terminal status. */
int aui_portal_poll(void *request,AuiPortalWait *wait);
/* Cancel a pending request, close the bus, and release all strings. Call
 * before destroying the parent, including when the window is closed. */
void aui_portal_free(void *request);
/* Optional wlparent. Export a mapped Wayland toplevel. Returns a borrowed
 * parent identifier or NULL when xdg-foreign-v2 isn't available. Unexport
 * only after the last related request, before destroying the window. */
const char *aui_window_export(void *window);
void aui_window_unexport(void *window);
#ifdef __cplusplus
}
#endif
#endif

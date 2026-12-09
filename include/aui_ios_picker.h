#ifndef AUI_IOS_PICKER_H
#define AUI_IOS_PICKER_H
#include "aui_route.h"
#ifdef __cplusplus
extern "C" {
#endif

enum { AUI_IOS_PICK_FILE=1, AUI_IOS_PICK_FOLDER=2 };
enum { AUI_IOS_PICK_RESULT=100 };
enum { AUI_IOS_PICK_INVALID=-2, AUI_IOS_PICK_DENIED=-1,
       AUI_IOS_PICK_CANCELLED=0, AUI_IOS_PICK_GRANTED=1 };

/* Main thread only. Supply a visible, idle UIViewController, a positive
 * request id and a handler. NULL means presentation could not start.
 * The handler receives the original id and an AUI_IOS_PICK_RESULT message.
 * value is one of the statuses above. text is always NULL. Keep the
 * handler/context alive through completion or close. One selection only. */
void *aui_ios_picker_open(void *presenter, int mode, int id, AuiHandler handler, void *context);
/* Borrow the granted security-scoped NSURL until close. No filesystem path
 * is inferred. Coordinate document IO and any bookmark in the application. */
void *aui_ios_picker_url(void *request);
/* Cancel pending presentation once and deliver CANCELLED synchronously.
 * Returns 1 only if it changed state. The handler may close its request. */
int aui_ios_picker_cancel(void *request);
/* Required on all completion paths. Silently detach a pending picker.
 * Once all IO has finished, close balances the URL access and releases it. */
void aui_ios_picker_close(void *request);

#ifdef __cplusplus
}
#endif
#endif

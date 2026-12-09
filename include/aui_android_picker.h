#ifndef AUI_ANDROID_PICKER_H
#define AUI_ANDROID_PICKER_H
#include "aui.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Optional androidpicker. Use org.auilib.TreeActivity as the NativeActivity
 * entry in the APK. Call only on its UI thread with no pending JNI exception.
 * The result remains a content URI. It never implies a local file path. */
enum { AUI_TREE_READ = 1, AUI_TREE_WRITE = 2, AUI_TREE_PERSISTABLE = 64 };
enum {
    AUI_TREE_ERROR = -1, AUI_TREE_IDLE = 0, AUI_TREE_PENDING = 1,
    AUI_TREE_READY = 2, AUI_TREE_CANCELLED = 3
};
typedef struct {
    char *uri;
    int capacity, bytes, flags;
} AuiAndroidTree;
/* One outstanding chooser per activity. flags selects READ and/or WRITE.
 * Returns 1 started, 0 busy, -1 invalid or unavailable. */
int aui_android_tree_open(void *activity, int flags);
/* Query on RESUME. Returns an AUI_TREE_* state. URI bytes exclude the NUL.
 * NULL,0 measures. Short buffers receive only a NUL. Results can be read
 * again until another launch. flags reports the rights actually granted. */
int aui_android_tree_result(void *activity, AuiAndroidTree *out);
/* Mark pending work cancelled before requesting that Android dismiss it.
 * Returns 1 when cancelled, 0 if idle or already complete, -1 on error. */
int aui_android_tree_cancel(void *activity);
/* Explicitly take (persist=1) or release (persist=0) READ/WRITE rights
 * for a returned tree URI. Save the URI separately to reopen it later.
 * Returns 1 on success, 0 on rejection. No implicit persistent grants. */
int aui_android_tree_grant(void *activity, const char *uri, int flags, int persist);
#ifdef __cplusplus
}
#endif
#endif

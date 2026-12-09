#ifndef AUI_IOS_ACCESS_H
#define AUI_IOS_ACCESS_H
#include "aui_geometry.h"
#include "aui_route.h"
#ifdef __cplusplus
extern "C" {
#endif

enum { AUI_IOS_ACCESS_ACTIVATE=101, AUI_IOS_ACCESS_FOCUS=102 };
/* Each item supplies an absolute rectangle in container pixels. The public
 * label is required. The bridge reads only a redacted semantic snapshot.
 * For progress, supply a localized value or a level in 0..1000.
 * field optionally points to a direct native UITextView child. Configure
 * native editing and secureTextEntry before binding a protected field.
 * Native fields keep UIKit's accessibility actions and value handling. */
typedef struct {
    AuiSemantic semantic;
    void *field;
} AuiIosAccessItem;

/* Main thread only. Exclusive owner of a UIView's accessibilityElements
 * until destroy. The view must not itself be an accessibility element.
 * Custom elements call handler(context, id, message) with no text payload.
 * ACTIVATE passes semantic.action in value. Return nonzero to handle it.
 * FOCUS reports a VoiceOver focus transition. Keep the callback and
 * context valid until destroy. Do not reenter an update during publication. */
void *aui_ios_access_create(void *container, AuiHandler handler, void *context);
/* Supply a flat list in traversal order. IDs must be unique and positive.
 * A single visible item may request focus. Hidden items are omitted.
 * Reusing an id preserves the corresponding custom element. Returns 1 on
 * success, 0 on rejection. Passing NULL,0 removes the entire list. */
int aui_ios_access_update(void *bridge, const AuiIosAccessItem *items, int count);
void aui_ios_access_destroy(void *bridge);

#ifdef __cplusplus
}
#endif
#endif

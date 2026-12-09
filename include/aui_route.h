#ifndef AUI_ROUTE_H
#define AUI_ROUTE_H
#include "aui.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Stable one-based IDs in paint order. A parent must precede its children.
 * Geometry is absolute. Parent bounds clip child input. Disabled/hidden
 * descendants are skipped. No memory is retained after dispatch. */
enum { AUI_MOVE = 1, AUI_DOWN, AUI_UP, AUI_WHEEL, AUI_KEY, AUI_TEXT, AUI_LOST };
enum {
  AUI_DISABLED = 1,
  AUI_HIDDEN = 2,
  AUI_FOCUSABLE = 4,
  AUI_PASS_THROUGH = 8
};
typedef struct {
  int type, x, y, value;
  const char *text;
} AuiMessage;
typedef int (*AuiHandler)(void *data, int id, const AuiMessage *message);
typedef struct {
  AuiRect rect;
  int parent, flags;
  AuiHandler handler;
  void *data;
} AuiNode;
typedef struct {
  int hot, capture, focus;
} AuiRoute;
/* Zero-init state. Nonzero callback consumes and stops bubbling. Keep node
 * storage and parent IDs stable throughout the call. Returns consumer ID or 0.
 * Route Tab and Shift-Tab as AUI_KEY with value AUI_TAB or AUI_BACKTAB. */
int aui_dispatch(AuiRoute *, const AuiNode *, int count, const AuiMessage *);
#ifdef __cplusplus
}
#endif
#endif

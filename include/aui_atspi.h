#ifndef AUI_ATSPI_H
#define AUI_ATSPI_H
#include "aui_geometry.h"
#include "aui_route.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Linux AT-SPI, one owning thread. In AuiHandler, id names the node and
 * value its action token. SET_TEXT replaces the field with borrowed UTF-8.
 * INSERT and DELETE use the half-open byte range x..y (insert has x == y).
 * SELECT uses x = anchor and y = caret, also UTF-8 bytes. Accept a request
 * by updating your model, calling aui_atspi_update and returning nonzero.
 * Do not dispatch recursively or close the bridge inside a callback. */
enum {
    AUI_ATSPI_FOCUS = 101,
    AUI_ATSPI_ACTIVATE,
    AUI_ATSPI_SET_TEXT,
    AUI_ATSPI_SELECT,
    AUI_ATSPI_INSERT,
    AUI_ATSPI_DELETE
};
/* address = NULL discovers the accessibility bus through org.a11y.Bus.
 * Returns NULL on failure. Snapshots and UTF-8 strings are copied. Parent
 * 0 is the application, other parents must precede children. Positive IDs
 * must be unique. Keep id, parent, role and protection stable until close.
 * Use UTF-8 byte offsets for field caret/anchor, level 0..1000 for progress.
 * Protected fields disclose neither their contents nor character counts.
 * Bounds are window-relative pixels. NULL handler permits read-only use. */
void *aui_atspi_open(const char *name, const char *address, const AuiSemantic *nodes,
                     int count, AuiHandler handler, void *data);
const char *aui_atspi_name(void *bridge);
int aui_atspi_update(void *bridge, const AuiSemantic *node);
/* Iterate the private GMainContext once. Pass 0 for a nonblocking pump.
 * Return 1 if work was dispatched, 0 if idle, -1 on disconnection. */
int aui_atspi_dispatch(void *bridge, int wait);
void aui_atspi_close(void *bridge);
/* Optional atspiwait. Borrowed GMainContext* for prepare/query on the
 * bridge owner thread. Do not unref it or keep it after close. Wake on
 * the queried descriptors, then use aui_atspi_dispatch(bridge, 0). */
void *aui_atspi_context(void *bridge);
#ifdef __cplusplus
}
#endif
#endif

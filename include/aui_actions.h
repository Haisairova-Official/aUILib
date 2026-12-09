#ifndef AUI_ACTIONS_H
#define AUI_ACTIONS_H
#include "aui_route.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Normalized events are separate from the native queue and AuiMessage.
 * Use a logical key (e.g. 's' or AUI_TAB) or a stable menu/button command
 * as code. Translate platform-specific modifier masks before calling. */
enum { AUI_ACTION_KEY = 1, AUI_ACTION_BUTTON, AUI_ACTION_MENU,
       AUI_ACTION_FOCUS, AUI_ACTION_CAPTURE_LOST, AUI_ACTION_RESET };
enum { AUI_ACTION_RELEASE = 0, AUI_ACTION_PRESS, AUI_ACTION_REPEAT };
enum { AUI_MOD_SHIFT = 1, AUI_MOD_CTRL = 2, AUI_MOD_ALT = 4, AUI_MOD_META = 8 };
enum { AUI_BIND_REPEAT = 1, AUI_BIND_DISABLED = 2 };
typedef struct {
    int source, code, state, modifiers;
    uint32_t serial;
    int action, scope;
} AuiActionEvent;
typedef struct {
    int source, code, modifiers, action, flags;
} AuiActionBinding;

/* actions. Search the caller's active binding table in priority order.
 * The first exact match wins. A disabled or nonpositive command shadows
 * later matches. Only keys with AUI_BIND_REPEAT repeat. Repeats always
 * lose their serial. Return and store the selected positive action or 0. */
int aui_action_match(AuiActionEvent *event, const AuiActionBinding *map, int count);

/* focusRoute. Call after action_match (or initialize action to zero).
 * Clean stale route IDs and restrict focus/capture/hot to the subtree rooted
 * at scope (0 means the whole tree). An unbound Tab press traverses that
 * scope. Shift+Tab and AUI_BACKTAB go backwards. AUI_ACTION_FOCUS sets focus
 * to code, or clears it for 0 or an invalid target. CAPTURE_LOST cancels hot
 * and capture, RESET clears all. Returns the resulting one-based focus ID.
 * Use aui_dispatch for pointer hit-testing and ordinary message delivery.
 * This function neither calls handlers nor retains its inputs. */
int aui_focus_route(AuiRoute *route, const AuiNode *nodes, int count,
                    const AuiActionEvent *event);

#ifdef __cplusplus
}
#endif
#endif

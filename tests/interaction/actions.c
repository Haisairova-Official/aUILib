#include "aui_actions.h"
#include "aui_native.h"
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>

_Static_assert(sizeof(AuiMessage) == 24 && sizeof(AuiWindowEvent) == 32, "event ABI");
_Static_assert(sizeof(AuiNode) == 40 && sizeof(AuiRoute) == 12, "route ABI");
_Static_assert(sizeof(AuiActionEvent) == 28 && offsetof(AuiActionEvent, action) == 20,
               "normalized event ABI");
_Static_assert(sizeof(AuiActionBinding) == 20, "action binding ABI");

static void actions(void) {
    enum { SAVE = 777, MOVE = 401 };
    const AuiActionBinding table[] = {
        {AUI_ACTION_KEY, 's', AUI_MOD_CTRL, SAVE, 0},
        {AUI_ACTION_MENU, 302, 0, SAVE, 0},
        {AUI_ACTION_BUTTON, 128, 0, SAVE, 0},
        {AUI_ACTION_KEY, AUI_RIGHT, AUI_MOD_SHIFT, MOVE, AUI_BIND_REPEAT},
        {AUI_ACTION_KEY, 'q', AUI_MOD_ALT, 5, AUI_BIND_DISABLED},
        {AUI_ACTION_KEY, 'q', AUI_MOD_ALT, 6, 0},
        {AUI_ACTION_KEY, AUI_TAB, AUI_MOD_CTRL, 8, 0},
        {AUI_ACTION_KEY, AUI_TAB, 0, 11, 0},
        {AUI_ACTION_KEY, 0, 0, -1, 0},
    };
    enum { N = sizeof(table) / sizeof(table[0]) };
    AuiActionEvent e = {0};
    for (int i = 0; i < 3; ++i) {
        e = (AuiActionEvent){table[i].source, table[i].code, AUI_ACTION_PRESS,
                             table[i].modifiers, UINT_MAX, 101, 4};
        assert(aui_action_match(&e, table, N) == SAVE);
        assert(e.action == SAVE && e.serial == UINT_MAX && e.scope == 4);
        e.state = AUI_ACTION_REPEAT;
        assert(!aui_action_match(&e, table, N) && !e.serial && !e.action);
        e.state = AUI_ACTION_RELEASE;
        assert(!aui_action_match(&e, table, N));
    }
    e = (AuiActionEvent){AUI_ACTION_KEY, AUI_RIGHT, AUI_ACTION_REPEAT, AUI_MOD_SHIFT, 52, 77, 0};
    assert(aui_action_match(&e, table, N) == MOVE && !e.serial && e.action == MOVE);
    e.modifiers |= AUI_MOD_META;
    assert(!aui_action_match(&e, table, N) && !e.action);
    e = (AuiActionEvent){AUI_ACTION_KEY, 'q', AUI_ACTION_PRESS, AUI_MOD_ALT, 1, 0, 0};
    assert(!aui_action_match(&e, table, N));
    assert(aui_action_match(&e, table+5, 1) == 6);
    assert(!aui_action_match(&e, NULL, N) && !e.action);
    assert(!aui_action_match(&e, table, -1));
    assert(!aui_action_match(NULL, table, N));
    e = (AuiActionEvent){AUI_ACTION_KEY, 0, AUI_ACTION_PRESS, 0, 1, 0, 0};
    assert(!aui_action_match(&e, table, N) && !e.action);
    e = (AuiActionEvent){AUI_ACTION_KEY, AUI_TAB, AUI_ACTION_PRESS, 0, 1, 0, 0};
    assert(aui_action_match(&e, table, N) == 11);
    e.modifiers = AUI_MOD_CTRL;
    assert(aui_action_match(&e, table, N) == 8);
    e.source = AUI_ACTION_RESET;
    assert(!aui_action_match(&e, table, N));
}

static int calls;
static int on_message(void *data, int id, const AuiMessage *msg) {
    assert(data == &calls && id > 0 && msg->type == AUI_DOWN);
    calls++;
    return 1;
}

static void focus(void) {
    AuiRoute r = {0};
    AuiNode nodes[128];
    for (int i = 0; i < 128; ++i)
        nodes[i] = (AuiNode){{0,0,100,100}, 0, AUI_FOCUSABLE, on_message, &calls};
    AuiActionEvent e = {AUI_ACTION_KEY, AUI_TAB, AUI_ACTION_PRESS, 0, 23, 0, 0};
    for (int i = 1; i <= 128; ++i) {
        assert(aui_focus_route(&r, nodes, 128, &e) == i && r.focus == i);
    }
    assert(aui_focus_route(&r, nodes, 128, &e) == 1);
    e.modifiers = AUI_MOD_SHIFT;
    assert(aui_focus_route(&r, nodes, 128, &e) == 128);
    e.action = 42;
    assert(aui_focus_route(&r, nodes, 128, &e) == 128);
    e.action = 0;
    e.modifiers = AUI_MOD_CTRL;
    assert(aui_focus_route(&r, nodes, 128, &e) == 128);
    e.modifiers = 0;
    e.state = AUI_ACTION_REPEAT;
    assert(aui_focus_route(&r, nodes, 128, &e) == 128);
    e.state = AUI_ACTION_RELEASE;
    assert(aui_focus_route(&r, nodes, 128, &e) == 128);
    e.state = AUI_ACTION_PRESS;
    e.code = AUI_BACKTAB;
    assert(aui_focus_route(&r, nodes, 128, &e) == 127);

    /* Descendants of node 64 are interleaved with other focusable nodes. */
    nodes[63].flags = 0;
    nodes[63].parent = 17;
    nodes[68].parent = 64;
    nodes[127].parent = 69;
    e.scope = 64;
    e.code = AUI_TAB;
    assert(aui_focus_route(&r, nodes, 128, &e) == 69);
    assert(aui_focus_route(&r, nodes, 128, &e) == 128);
    assert(aui_focus_route(&r, nodes, 128, &e) == 69);
    e.modifiers = AUI_MOD_SHIFT;
    assert(aui_focus_route(&r, nodes, 128, &e) == 128);
    assert(!calls);
    AuiMessage press = {AUI_DOWN, 10, 10, 0, NULL};
    assert(aui_dispatch(&r, nodes, 128, &press) == 128 && calls == 1);
    assert(r.capture == 128 && r.hot == 128 && r.focus == 128);
    e.source = AUI_ACTION_CAPTURE_LOST;
    assert(aui_focus_route(&r, nodes, 128, &e) == 128 && !r.capture && !r.hot);
    assert(aui_dispatch(&r, nodes, 128, &press) == 128 && calls == 2);
    e.source = AUI_ACTION_KEY;
    nodes[16].flags = AUI_HIDDEN; /* hidden ancestor outside the scope */
    assert(!aui_focus_route(&r, nodes, 128, &e) && !r.capture && !r.hot && !r.focus);
    nodes[16].flags = 0;
    nodes[68].flags = AUI_DISABLED;
    assert(!aui_focus_route(&r, nodes, 128, &e));
    nodes[68].flags = AUI_FOCUSABLE;
    e.source = AUI_ACTION_FOCUS;
    e.code = 120; /* outside scope */
    assert(!aui_focus_route(&r, nodes, 128, &e));
    e.code = 64;  /* scope root not focusable */
    assert(!aui_focus_route(&r, nodes, 128, &e));
    e.code = 128;
    assert(aui_focus_route(&r, nodes, 128, &e) == 128);
    nodes[68].parent = 128; /* invalid cycle */
    assert(!aui_focus_route(&r, nodes, 128, &e));
    nodes[68].parent = 64;
    e.code = INT_MIN;
    assert(!aui_focus_route(&r, nodes, 128, &e));
    e.code = INT_MAX;
    assert(!aui_focus_route(&r, nodes, 128, &e));
    e.code = 128;
    r = (AuiRoute){128, 128, 128};
    assert(!aui_focus_route(&r, nodes, 69, &e) && !r.hot && !r.capture);
    e.source = AUI_ACTION_RESET;
    r = (AuiRoute){128, 128, 128};
    assert(!aui_focus_route(&r, nodes, 128, &e) && !r.hot && !r.capture && !r.focus);
    assert(!aui_focus_route(NULL, nodes, 128, &e));
    assert(!aui_focus_route(&r, NULL, 0, &e));
    assert(calls == 2);
}
int main(void) {
    actions();
    focus();
    puts("actions: shortcuts, menu/button IDs, repeats, 128 nodes, scopes, capture and RESET OK");
    return 0;
}

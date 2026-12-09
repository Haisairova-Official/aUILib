/* A controller integration test. Use the same two editor buffers with
 * physical mouse events, pointer IDs and keyboard navigation. */
#include "aui_actions.h"
#include "aui_touch.h"
#include "aui_geometry.h"
#include "aui_transaction.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int focus, caret[2], anchor[2], actions;
    char text[2][80];
} Output;

static void change(AuiEdit *e, AuiComposition *c, int kind, const char *text, int caret, int anchor) {
    AuiChange batch = {text,c->revision,c->id,kind,0,0,caret,anchor};
    assert(aui_transaction(e,c,&batch)==AUI_TX_OK);
}
static void replay(int device, Output *result) {
    AuiNode nodes[2] = {
        {{0,0,100,28},0,AUI_FOCUSABLE,0,0}, {{0,28,100,28},0,AUI_FOCUSABLE,0,0}
    };
    AuiRoute route = {0};
    AuiEdit edit[2];
    char pending[2][80]={{0}};
    AuiComposition comp[2]={{.preedit=pending[0],.id=1,.capacity=80},
                            {.preedit=pending[1],.id=2,.capacity=80}};
    AuiContact contacts[2]={{0}};
    AuiChange paste={0};
    for(int i=0;i<2;i++) {
        assert(aui_edit_init(&edit[i],result->text[i],80));
        if (device==2) {
            AuiActionEvent tab={.source=AUI_ACTION_KEY,.code=AUI_TAB,.state=AUI_ACTION_PRESS};
            assert(aui_focus_route(&route,nodes,2,&tab)==i+1);
        } else {
            int x=10,y=14+28*i;
            if (device==1) {
                AuiTouchEvent t={AUI_TOUCH_DOWN,42,x,y,(uint32_t)(100*i),5};
                AuiTouchResult r;
                assert(aui_touch(contacts,2,&t,&r)==AUI_TOUCH_DOWN);
                t.kind=AUI_TOUCH_UP;
                t.time_ms+=8;
                assert(aui_touch(contacts,2,&t,&r)==AUI_TOUCH_TAP);
                x=r.x; y=r.y;
            }
            AuiMessage p={AUI_DOWN,x,y,0,0};
            aui_dispatch(&route,nodes,2,&p);
            p.type=AUI_UP;
            aui_dispatch(&route,nodes,2,&p);
        }
        assert(route.focus==i+1 && !route.capture);
        if(!i) {
            change(edit,comp,AUI_TX_PREEDIT,"ni hao",6,6);
            assert(!edit[0].length);
            change(edit,comp,AUI_TX_COMMIT,"你好",0,0);
            assert(!strcmp(edit[0].text,"你好"));
            change(edit,comp,AUI_TX_SELECT,NULL,6,3);
            change(edit,comp,AUI_TX_COMMIT,"们",0,0);
            paste=(AuiChange){"late",comp[0].revision,1,AUI_TX_PASTE,0,0,0,0};
            change(edit,comp,AUI_TX_CANCEL,NULL,0,0);
        } else {
            assert(aui_transaction(edit,comp,&paste)==AUI_TX_STALE);
            assert(aui_transaction(edit+1,comp+1,&paste)==AUI_TX_STALE);
            change(edit+1,comp+1,AUI_TX_COMMIT,"é👨‍👩‍👧‍👦مرحبا",0,0);
            change(edit+1,comp+1,AUI_TX_SELECT,NULL,28,3);
        }
        result->caret[i]=edit[i].caret;
        result->anchor[i]=edit[i].anchor;
    }
    const AuiActionBinding map[]={{AUI_ACTION_BUTTON,42,0,17,0},
        {AUI_ACTION_MENU,8,0,17,0},{AUI_ACTION_KEY,'s',AUI_MOD_CTRL,17,0}};
    AuiActionEvent activate={.source=map[device].source,.code=map[device].code,
                             .state=AUI_ACTION_PRESS,.modifiers=map[device].modifiers};
    if (aui_action_match(&activate,map,3)==17) result->actions++;
    result->focus=route.focus;
}
int main(void) {
    Output o[3]={0};
    for(int i=0;i<3;++i) replay(i,&o[i]);
    assert(!memcmp(o,o+1,sizeof *o)&&!memcmp(o,o+2,sizeof *o));
    assert(o->actions==1 && o->focus==2 && !strcmp(o->text[0],"你们"));
    assert(o->caret[1]==28 && o->anchor[1]==3);
    puts("replay: pointer, touch and keyboard match across focus, text, selection, late paste and actions");
}

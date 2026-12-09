#include "aui_history.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiEdit)==32 && sizeof(AuiHistory)==32, "history ABI");
static AuiEdit live, slots[6];
static char store[7][33], mark[33];
static AuiComposition state={.preedit=mark,.capacity=sizeof mark,.id=1};
static AuiHistory h={.slots=slots,.capacity=5};
static int op(int command){return aui_history(&h,&live,&state,command);}
static void change(const char *str,int kind,int expected) {
    AuiChange c={str,state.revision,1,kind,0,0,0,0};
    assert(op(AUI_HISTORY_BEGIN));
    assert(!op(AUI_HISTORY_BEGIN) && !op(AUI_HISTORY_UNDO));
    assert(aui_transaction(&live,&state,&c)==AUI_TX_OK);
    assert(op(AUI_HISTORY_END)==expected);
}
int main(void){
    for(int i=0;i<6;i++) assert(aui_edit_init(slots+i,store[i],33));
    assert(aui_edit_init(&live,store[6],33));
    assert(!op(0) && !op(2) && !op(3) && !op(4));
    change("ni",AUI_TX_PREEDIT,0);
    change("",AUI_TX_CANCEL,0);
    change("ni hao",AUI_TX_PREEDIT,0);
    change("你好",AUI_TX_COMMIT,1);
    assert(h.undo==1 && !h.redo);
    change("🫖",AUI_TX_COMMIT,1);
    live.offset=12; live.anchor=3;
    change("茶",AUI_TX_COMMIT,1);
    change("waiting",AUI_TX_PREEDIT,0);
    AuiChange old={"stale",state.revision,1,AUI_TX_PASTE,0,0,0,0};
    assert(op(3) && live.text==store[6] && !strcmp(live.text,"你好🫖"));
    assert(live.offset==12 && live.anchor==3 && live.caret==10 && !mark[0] && !state.length);
    assert(aui_transaction(&live,&state,&old)==AUI_TX_STALE);
    assert(op(3) && !strcmp(live.text,"你好"));
    assert(op(3) && !live.length && !op(3));
    assert(op(4) && !strcmp(live.text,"你好"));
    assert(op(4) && op(4) && !op(4) && !strcmp(live.text,"你茶"));
    assert(op(3)); change("水",AUI_TX_PASTE,1); assert(!op(4));
    for(int i=0;i<10000;i++){
        char line[33];snprintf(line,sizeof line,"记录 %d",i);
        live.anchor=0;live.caret=live.length;
        change(line,AUI_TX_COMMIT,1);
        if(i%3==0)assert(op(3) && op(4) && !strcmp(line,live.text));
    }
    assert(h.undo==5);
    for(int i=0;i<5;i++)assert(op(3));
    assert(!op(3) && !strcmp(live.text,"记录 9994"));
    change("pre",AUI_TX_PREEDIT,0);change("",AUI_TX_CANCEL,0);
    for(int i=0;i<5;i++)assert(op(4));
    assert(!op(4) && !strcmp(live.text,"记录 9999"));
    state.id=2; assert(!op(3) && !op(1)); state.id=1;
    state.revision=UINT64_MAX; assert(!op(3)); state.revision=1;
    assert(!aui_history(NULL,&live,&state,1));
    assert(!aui_history(&h,NULL,&state,1));
    assert(!aui_history(&h,&live,NULL,1));
    h.next=5; assert(!op(1));
    puts("history: 10000 commits, preedit/cancel, bounded undo, redo, stale paste PASS");
}

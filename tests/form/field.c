/* The field consumes host-supplied shaped boundaries. No font or OS API. */
#include "aui_field.h"
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiField) == 40 && offsetof(AuiField, dragging) == 36, "field ABI");
_Static_assert(sizeof(AuiFieldEvent) == 32 && offsetof(AuiFieldEvent, change) == 24, "event ABI");
_Static_assert(sizeof(AuiFieldView) == 80 && offsetof(AuiFieldView, caret) == 40, "view ABI");

static char committed[96], preedit[32], display[128];
static AuiEdit e;
static AuiComposition p;
static AuiField f;
static AuiFieldView v;
static AuiRect rects[8];
static const char original[] = "A🙂e\xcc\x81中Z";
static const AuiTextCell main_cells[] = {
    {0,1,{0,0,8,16}}, {1,5,{8,0,16,16}}, {5,8,{24,0,11,16}},
    {8,11,{35,0,15,16}}, {11,12,{50,0,8,16}}
};
static const AuiTextCell marked_cells[] = {
    {0,1,{0,0,8,16}}, {1,2,{8,0,8,16}}, {2,3,{16,0,8,16}},
    {3,4,{24,0,8,16}}, {4,7,{32,0,15,16}}, {7,8,{47,0,8,16}}
};
static const AuiTextCell blank = {0,0,{0,0,0,16}};

static int send(AuiFieldEvent ev) { return aui_field(&f,&ev,&v); }
static int event(int kind) { return send((AuiFieldEvent){.kind=kind}); }
static int key(int k,int modifiers) {
    return send((AuiFieldEvent){.kind=AUI_FIELD_KEY,.key=k,.modifiers=modifiers});
}
static int change(int kind,const char *text,int caret,int anchor) {
    AuiChange c = {.text=text,.id=p.id,.revision=p.revision,.kind=kind,.caret=caret,.anchor=anchor};
    return send((AuiFieldEvent){.kind=AUI_FIELD_CHANGE,.change=&c});
}
static int pointer(int kind,int x,int y,int modifiers) {
    return send((AuiFieldEvent){.kind=kind,.x=x,.y=y,.modifiers=modifiers});
}
static void init(void) {
    assert(aui_edit_init(&e,committed,sizeof(committed)));
    assert(aui_edit_insert(&e,original) && e.length==12);
    preedit[0] = 0;
    p = (AuiComposition){.id=8,.preedit=preedit,.capacity=sizeof(preedit)};
    f = (AuiField){&e,&p,{100,20,32,12},0,0};
    v = (AuiFieldView){.cells=main_cells,.count=5,.rects=rects,.capacity=8,
                       .text=display,.size=sizeof(display)};
}

static void hit_and_scroll(void) {
    init();
    assert(!event(AUI_FIELD_DRAG) && !key(AUI_EDIT_HOME,0));
    assert(!pointer(AUI_FIELD_DOWN,132,22,0) && !f.focused);
    assert(pointer(AUI_FIELD_DOWN,108,31,0)==1 && f.focused && f.dragging);
    assert(e.caret==1 && e.anchor==1);
    assert(pointer(AUI_FIELD_DRAG,INT_MAX,-999,0)==1 && e.caret==12 && e.anchor==1);
    assert(event(AUI_FIELD_UP)==1 && !f.dragging);
    assert(event(AUI_FIELD_LAYOUT)==1 && v.visible && e.offset==27);
    assert(v.caret.x==131 && v.caret.y==20 && v.caret.w==1 && v.caret.h==12);
    assert(v.required==4 && !rects[0].w && rects[1].x==100 && rects[1].w==8);
    assert(rects[3].x==123 && rects[3].w==8);
    assert(pointer(AUI_FIELD_DOWN,103,20,AUI_FIELD_SHIFT)==1 && e.caret==8 && e.anchor==1);
    assert(pointer(AUI_FIELD_DRAG,INT_MIN,INT_MIN,0)==1 && e.caret==0 && e.anchor==1);
    assert(event(AUI_FIELD_LAYOUT)==1 && e.offset==0 && v.caret.x==100);
    assert(pointer(AUI_FIELD_DOWN,100,32,0)==1 && !f.focused && !f.dragging);
    assert(event(AUI_FIELD_LAYOUT)==1 && !v.visible);
}

static void compose(void) {
    init();
    assert(event(AUI_FIELD_FOCUS)==1 && change(AUI_TX_SELECT,NULL,8,1)==1);
    assert(change(AUI_TX_PREEDIT,"pin",3,1)==1 && !strcmp(e.text,original));
    v.cells=marked_cells; v.count=6;
    assert(event(AUI_FIELD_DISPLAY)==1 && v.bytes==8 && !strcmp(display,"Apin中Z"));
    assert(v.first==4 && v.last==2 && v.marked_first==1 && v.marked_last==4);
    assert(event(AUI_FIELD_LAYOUT)==1 && v.required==2 && e.offset==1);
    assert(v.caret.x==131 && v.caret.h==12 && rects[0].x==115 && rects[1].x==123);
    assert(!key(AUI_EDIT_DELETE,0) && !key('v',AUI_FIELD_SHORTCUT));
    assert(change(AUI_TX_PREEDIT,"pin",-1,-1)==1);
    assert(event(AUI_FIELD_LAYOUT)==1 && !v.visible && v.first==1 && v.last==1);
    assert(v.caret.x==107 && v.required==0);
    assert(pointer(AUI_FIELD_DOWN,116,21,0)==1 && !p.length && e.caret==1 && e.anchor==1);
    assert(change(AUI_TX_SELECT,NULL,1,8)==1);
    assert(change(AUI_TX_PREEDIT,"pin",3,3)==1);
    assert(pointer(AUI_FIELD_DOWN,131,21,0)==1 && e.caret==8 && e.anchor==8);
    assert(change(AUI_TX_SELECT,NULL,8,1)==1);
    assert(change(AUI_TX_PREEDIT,"pin",3,3)==1 && key(27,0)==1);
    assert(!p.length && !strcmp(e.text,original));
    assert(change(AUI_TX_PREEDIT,"pin",3,3)==1);
    AuiChange c = {.id=p.id,.revision=p.revision,.kind=AUI_TX_COMMIT,.text="拼"};
    AuiFieldEvent ev = {.kind=AUI_FIELD_CHANGE,.change=&c};
    assert(send(ev)==AUI_FIELD_CHANGED && !p.length && !strcmp(e.text,"A拼中Z"));
    assert(send(ev)==AUI_FIELD_STALE && !strcmp(e.text,"A拼中Z"));
    assert(event(AUI_FIELD_DISPLAY)==1 && !strcmp(display,e.text) && v.marked_first==-1);
    assert(v.marked_last==-1 && v.first==4 && v.last==4);
    c=(AuiChange){.id=p.id,.revision=p.revision,.kind=AUI_TX_PASTE,.text="x"};
    assert(event(AUI_FIELD_BLUR)==1 && event(AUI_FIELD_FOCUS)==1);
    assert(send(ev)==AUI_FIELD_STALE && !strcmp(e.text,"A拼中Z"));
    c.revision=p.revision;
    assert(send(ev)==AUI_FIELD_CHANGED && !strcmp(e.text,"A拼x中Z"));
}

static void shortcuts(void) {
    init();
    int shortcut=AUI_FIELD_SHORTCUT;
    assert(event(AUI_FIELD_FOCUS)==1);
    assert(!key('c',shortcut) && !key('x',shortcut));
    assert(key('V',shortcut)==AUI_FIELD_PASTE && key('z',shortcut)==AUI_FIELD_UNDO);
    assert(key('y',shortcut)==AUI_FIELD_REDO && key('Z',shortcut|AUI_FIELD_SHIFT)==AUI_FIELD_REDO);
    assert(key('a',shortcut)==1 && e.caret==12 && e.anchor==0);
    assert(key('c',shortcut)==AUI_FIELD_COPY && key('X',shortcut)==AUI_FIELD_CUT);
    assert(!strcmp(e.text,original));
    assert(key(AUI_EDIT_HOME,0)==1 && e.caret==0 && e.anchor==0);
    assert(key(AUI_EDIT_RIGHT,0)==1 && e.caret==1);
    assert(key(AUI_EDIT_RIGHT,AUI_FIELD_SHIFT)==1 && e.caret==5 && e.anchor==1);
    assert(key(AUI_EDIT_RIGHT,AUI_FIELD_SHIFT)==1 && e.caret==8 && e.anchor==1);
    assert(key(AUI_EDIT_LEFT,0)==1 && e.caret==1 && e.anchor==1);
    assert(key(AUI_EDIT_END,0)==1 && e.caret==12);
    assert(key(AUI_EDIT_LEFT,0)==1 && key(AUI_EDIT_LEFT,0)==1 && e.caret==8);
    assert(key(AUI_EDIT_BACKSPACE,0)==2 && e.caret==5 && !strcmp(e.text,"A🙂中Z"));
    init(); assert(event(AUI_FIELD_FOCUS)==1);
    assert(change(AUI_TX_SELECT,NULL,5,5)==1 && key(AUI_EDIT_DELETE,0)==2);
    assert(!strcmp(e.text,"A🙂中Z"));
    assert(key('A',shortcut)==1 && key(AUI_EDIT_BACKSPACE,0)==2 && !e.length);
    v.cells=&blank; v.count=1;
    assert(event(AUI_FIELD_LAYOUT)==1 && v.caret.w==1 && v.caret.x==100);
    assert(key(AUI_EDIT_DELETE,0)==1 && !e.length);
    assert(change(AUI_TX_COMMIT,"a🙂",0,0)==2);
    AuiFieldEvent k={.kind=AUI_FIELD_KEY,.key=AUI_EDIT_LEFT};
    assert(aui_field(&f,&k,NULL)==1 && e.caret==1);
    k.key=AUI_EDIT_DELETE;
    assert(aui_field(&f,&k,NULL)==2 && !strcmp(e.text,"a"));
}

static void edges(void) {
    init();
    AuiFieldEvent ev={.kind=AUI_FIELD_LAYOUT};
    assert(!aui_field(NULL,&ev,&v) && !aui_field(&f,NULL,&v) && !aui_field(&f,&ev,NULL));
    assert(!event(888) && !event(AUI_FIELD_CHANGE));
    assert(event(AUI_FIELD_FOCUS)==1);
    assert(!event(AUI_FIELD_CHANGE) && !key(99,0));
    v.text=NULL; v.size=0;
    assert(event(AUI_FIELD_DISPLAY)==1 && v.bytes==12);
    v.text=display; v.size=12; display[0]='!';
    assert(!event(AUI_FIELD_DISPLAY) && display[0]=='!');
    v.text=committed+1; v.size=90;
    assert(!event(AUI_FIELD_DISPLAY) && !strcmp(e.text,original));
    v.text=preedit; v.size=sizeof(preedit);
    assert(!event(AUI_FIELD_DISPLAY) && !*preedit);
    assert(change(AUI_TX_SELECT,NULL,8,0)==1);
    v.rects=NULL; v.capacity=0;
    assert(event(AUI_FIELD_LAYOUT)==1 && v.required==3);
    v.capacity=1;
    assert(!event(AUI_FIELD_LAYOUT));
    v.rects=rects; rects[1].w=777;
    assert(event(AUI_FIELD_LAYOUT)==1 && v.required==3 && rects[1].w==777);
    assert(change(AUI_TX_SELECT,NULL,2,2)==0);
    assert(change(AUI_TX_PREEDIT,"a",-1,0)==0);
    uint64_t prev=p.revision;
    f.inner.w=0;
    assert(!event(AUI_FIELD_LAYOUT) && !event(AUI_FIELD_DOWN) && p.revision==prev);
    f.inner.w=32;
    p.revision=UINT64_MAX;
    assert(!key(AUI_EDIT_HOME,0) && e.caret==8 && !event(AUI_FIELD_BLUR) && f.focused);
    init();
    const AuiTextCell bidi[]={{0,1,{0,0,8,12}},{5,1,{8,0,11,12}},{5,12,{19,0,4,12}}};
    v.cells=bidi; v.count=3;
    assert(event(AUI_FIELD_FOCUS)==1 && change(AUI_TX_SELECT,NULL,1,1)==1);
    assert(event(AUI_FIELD_LAYOUT)==1 && v.caret.x==108);
    ev.affinity=1;
    assert(send(ev)==1 && v.caret.x==119);
    v.cells=NULL;
    assert(!event(AUI_FIELD_LAYOUT) && !pointer(AUI_FIELD_DOWN,104,24,0));
}

static void all_widths(void) {
    const int edge[]={0,1,5,8,11,12};
    init();
    assert(event(AUI_FIELD_FOCUS)==1);
    for(int a=0;a<6;++a) for(int b=0;b<6;++b) {
        assert(change(AUI_TX_SELECT,NULL,edge[a],edge[b])==1);
        for(int w=1;w<=60;++w) {
            f.inner=(AuiRect){-10,3,w,1+w%21};
            e.offset=(a*17+b*3+w)%81;
            v.capacity=w%6;
            assert(event(AUI_FIELD_LAYOUT)==1);
            assert(v.required==(a>b?a-b:b-a));
            assert(v.caret.w==1 && v.caret.h>0 && e.offset>=0);
            assert(v.caret.x>=f.inner.x && v.caret.x<f.inner.x+w);
            assert(e.offset==0 || w<=58);
            for(int i=0;i<v.required && i<v.capacity;++i) {
                AuiRect q=rects[i];
                assert(q.w>=0 && q.h>=0 && q.x>=f.inner.x && q.y>=f.inner.y);
                assert(q.x+q.w<=f.inner.x+w && q.y+q.h<=f.inner.y+f.inner.h);
            }
        }
    }
}

int main(void) {
    hit_and_scroll(); compose(); shortcuts(); edges(); all_widths();
    puts("field: selection, shaping, scroll, focus, IME, revisions and shortcuts OK");
    return 0;
}

/* Test examples/input.c as an application. Simulate only the incoming batch
 * and focus sink. The editor, glyph shaping and pixel drawing use libaui. */
#define main example_main
#include "../../examples/input.c"
#undef main
#include <assert.h>

static struct { AuiImeBatch header; char text[128]; } packet;
static int disabled, focused;
static AuiImeState state;
#ifdef AUI_PLATFORM_WLCLIPBOARD
static char copied[CAP];
static int set_status=1,sets,requests;
static const char *clipboard;
int aui_clipboard_set(void *w,const char *text,uint32_t serial){
    assert(w&&serial==1234&&text&&strlen(text)<sizeof copied);
    sets++;
    if(set_status==1)strcpy(copied,text);
    return set_status;
}
int aui_clipboard_request(void *w){
    assert(w);
    requests++;
    return 1;
}
#endif
#ifdef AUI_PLATFORM_WLDND
static const char *incoming;
static char outgoing[CAP];
static int starts,sent_format;
int aui_drag_start(void *w,int format,const char *text,uint32_t serial){
    assert(w&&serial==5432&&text&&strlen(text)<sizeof outgoing);
    starts++;
    strcpy(outgoing,text);
    sent_format=format;
    return 1;
}
#endif
const void *aui_window_payload(void *w,int *length){
#ifdef AUI_PLATFORM_WLDND
    if(incoming){
        *length=strlen(incoming);
        return incoming;
    }
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    if(clipboard){
        *length=strlen(clipboard);
        return clipboard;
    }
#endif
    assert(w);
    *length=(int)sizeof packet.header+packet.header.commit_bytes+packet.header.preedit_bytes+2;
    return &packet;
}
int aui_ime_focus(void *w,const AuiImeState *s){
    assert(w);
    if(s){state=*s;focused++;}
    else disabled++;
    return 1;
}
static void batch(App *a,int id,int before,int after,const char *s,const char *pre){
    int n=strlen(s),m=strlen(pre);
    assert(n+m+2<=(int)sizeof packet.text);
    packet.header=(AuiImeBatch){id,before,after,m,m,n,m,5};
    memcpy(packet.text,s,n+1);
    memcpy(packet.text+n+1,pre,m+1);
    ime(a);
}
static int press(App *a,unsigned code,unsigned cp,unsigned mods){
    return key(a,(AuiWindowEvent){.value=1,.code=code,.unicode=cp,.modifiers=mods,.serial=1234});
}
#ifdef AUI_PLATFORM_WLCLIPBOARD
static void clipboard_checks(App *a){
    change_field(a,0);
    AuiEdit *e=&a->fields[0].edit;
    assert(!strcmp(e->text,"你好"));
    press(a,'c',3,4);
    assert(!sets);
    press(a,0xff51,0,1);
    press(a,'c',3,4);
    assert(sets==1 && !strcmp(copied,"好") && !strcmp(e->text,"你好"));
    set_status=0;
    press(a,'x',24,4);
    assert(a->failed && !strcmp(e->text,"你好") && e->anchor!=e->caret);
    set_status=1;
    press(a,'x',24,4);
    assert(!a->failed && !strcmp(e->text,"你") && !strcmp(copied,"好"));
    press(a,'v',22,4);
    press(a,'v',22,4);
    assert(requests==1 && a->paste==1);
    clipboard=copied;
    paste_done(a,1);
    assert(!a->paste && !strcmp(e->text,"你好"));
    press(a,'v',22,4);
    press(a,0xff09,9,0);
    press(a,0xff09,9,0);
    press(a,'v',22,4);
    assert(requests==2 && a->paste==-1);
    paste_done(a,1);
    assert(!a->paste && !strcmp(e->text,"你好") && !strcmp(a->fields[1].text,"A"));
    press(a,'v',22,4);
    press(a,'!',33,0);
    paste_done(a,1);
    assert(!strcmp(e->text,"你好!"));
    press(a,'v',22,4);
    press(a,0xff51,0,0);
    paste_done(a,1);
    assert(!strcmp(e->text,"你好!") && e->caret==6);
    press(a,'a',1,4);
    press(a,'v',22,4);
    paste_done(a,AUI_DATA_TIMEOUT);
    assert(a->failed && !strcmp(e->text,"你好!") && e->anchor!=e->caret);
    clipboard="";
    press(a,'v',22,4);
    paste_done(a,1);
    assert(!a->failed && !strcmp(e->text,"你好!") && e->anchor!=e->caret);
    clipboard="粘贴 🍵";
    press(a,'v',22,4);
    paste_done(a,1);
    assert(!a->failed && !strcmp(e->text,clipboard));
    clipboard=NULL;
    press(a,'v',22,4);
    batch(a,1,0,0,"","ni");
    assert(a->paste==-1);
    paste_done(a,1);
    assert(!strcmp(e->text,"粘贴 🍵") && !strcmp(a->preedit,"ni"));
    puts("clipboard example: selection, serial, cut rollback, async paste, focus and stale completions OK");
}
#endif
#ifdef AUI_PLATFORM_WLDND
static void drag_checks(App *a){
    change_field(a,0);
    for(int i=0;i<2;i++){
        Field *f=&a->fields[i];
        aui_edit_init(&f->edit,f->text,CAP);
        f->box=(AuiRect){50,100+150*i,600,90};
        f->handle=(AuiRect){500,f->box.y-50,150,40};
    }
    Field *first=&a->fields[0], *second=&a->fields[1];
    AuiWindowEvent ev={.kind=AUI_WIN_DRAG_ENTER,.x=70,.y=140,.value=1,.code=3};
    drag_event(a,ev);assert(a->drag_over==1);
    ev.kind=AUI_WIN_DRAG_MOTION;ev.y=285;
    drag_event(a,ev);assert(a->drag_over==2);
    ev.value=0;
    drag_event(a,ev);assert(!a->drag_over);
    ev.value=2;
    drag_event(a,ev);assert(a->drag_over==2);
    ev.kind=AUI_WIN_DRAG_LEAVE;
    drag_event(a,ev);assert(!a->drag_over);
    incoming="# metadata\r\nfile:///tmp/中文%20A\r\nfile:///tmp/B C\r\n";
    ev.kind=AUI_WIN_DROP;ev.value=1;ev.code=AUI_DRAG_URI;
    drag_event(a,ev);
    assert(!a->failed && !first->edit.length && a->active==1);
    assert(!strcmp(second->text,"file:///tmp/中文%20A | file:///tmp/B C"));
    AuiWindowEvent handle={.x=510,.y=215,.serial=0};
    assert(drag_start(a,handle) && !starts);
    handle.serial=5432;
    assert(drag_start(a,handle) && starts==1 && sent_format==AUI_DRAG_URI);
    assert(!strcmp(outgoing,incoming) && a->drag_source==2);
    drag_event(a,(AuiWindowEvent){.kind=AUI_WIN_DRAG_CANCELLED});
    assert(!a->drag_source && !strcmp(second->text,"file:///tmp/中文%20A | file:///tmp/B C"));
    press(a,0xff51,0,1);
    assert(drag_start(a,handle) && starts==2 && sent_format==AUI_DRAG_TEXT);
    assert(!strcmp(outgoing,"C"));
    drag_event(a,(AuiWindowEvent){.kind=AUI_WIN_DRAG_FINISHED});
    assert(!a->drag_source);
    ev.code=AUI_DRAG_TEXT;ev.y=140;
    incoming="文字 🍵";
    drag_event(a,ev);
    assert(!a->failed && !strcmp(first->text,incoming) && a->active==0);
    incoming="wrong field";
    ev.x=1;
    drag_event(a,ev);
    assert(!strcmp(first->text,"文字 🍵"));
    ev.x=70;ev.value=AUI_DATA_TIMEOUT;
    drag_event(a,ev);
    assert(a->failed && !strcmp(first->text,"文字 🍵"));
    incoming=NULL;
    puts("drag example: physical hit-test, cancellation, UTF-8, URI display and COPY round trip OK");
}
#endif
#ifdef AUI_PLATFORM_WLREPEAT
static void repeat_key(App *a,uint32_t sym,uint32_t cp,uint32_t mods){
    AuiWindowEvent k={.kind=AUI_WIN_KEY,.value=2,.code=sym,.unicode=cp,.modifiers=mods};
    assert(!key(a,k));
}
static void repeat_checks(App *a){
    change_field(a,0);
    AuiEdit *e=&a->fields[0].edit;
    aui_edit_init(e,a->fields[0].text,CAP);
    assert(aui_edit_insert(e,"甲乙丙"));
    repeat_key(a,0xff51,0,0);
    assert(e->caret==6 && e->anchor==6);
    repeat_key(a,0xff53,0,1);
    assert(e->caret==9 && e->anchor==6);
    repeat_key(a,0xff08,8,0);
    assert(!strcmp(e->text,"甲乙"));
    repeat_key(a,0xff08,8,0);
    assert(!strcmp(e->text,"甲"));
    repeat_key(a,'a','a',0);
    assert(!strcmp(e->text,"甲a"));
    repeat_key(a,0xff09,9,0);
    repeat_key(a,0xfe20,9,1);
    repeat_key(a,0xff1b,0,0);
    assert(!a->active);
    press(a,'a',1,4);
#ifdef AUI_PLATFORM_WLCLIPBOARD
    int old_sets=sets,old_requests=requests;
    repeat_key(a,'x',24,4);
    repeat_key(a,'c',3,4);
    repeat_key(a,'v',22,4);
    assert(old_sets==sets && old_requests==requests && !strcmp(e->text,"甲a"));
#endif
    batch(a,1,0,0,"","nihao");
    repeat_key(a,'x','x',0);
    repeat_key(a,0xff08,8,0);
    repeat_key(a,0xff1b,0,0);
    assert(!strcmp(e->text,"甲a") && !strcmp(a->preedit,"nihao"));
    batch(a,1,0,0,"你好","");
    assert(!strcmp(e->text,"你好"));
    puts("repeat example: editing, preedit and activation guards OK");
}
#endif
int main(void){
    App a={.window=&a,.scale=210,.font={"sans",32,400,0xfff3f7fe,0}};
    static uint32_t pixels[640*112];
    AuiSurface s={pixels,640,112,640};
    for(int i=0;i<2;i++){
        aui_edit_init(&a.fields[i].edit,a.fields[i].text,CAP);
        a.fields[i].box=(AuiRect){0,0,640,112};
    }
    AuiEdit *e=&a.fields[0].edit;
    assert(!press(&a,0x0101f375,0x1f375,0));
    assert(!strcmp(e->text,"🍵"));
    assert(!press(&a,'a',1,4));
    draw_field(&a,&s,0);
    assert(focused==1 && state.id==1 && state.caret==4 && state.anchor==0);
    assert(state.w>0 && state.h>0 && state.x>=0 && state.y>=0 && !a.sync);
    batch(&a,1,0,0,"","ni");
    batch(&a,1,0,0,"","nihao");
    assert(!strcmp(e->text,"🍵") && e->anchor==0 && e->caret==4);
    assert(!strcmp(a.preedit,"nihao"));
    assert(!press(&a,'o','o',0));
    assert(!strcmp(e->text,"🍵"));
    draw_field(&a,&s,0);
    int y=s.height-px(&a,2)-px(&a,8);
    int x=px(&a,14);
    assert(pixels[y*s.stride+x+4]==0xff72e6bc);
    int caret=x+measure("nihao",5,&a.font);
    assert(pixels[(s.height/2)*s.stride+caret]==0xff72e6bc);
    batch(&a,1,0,0,"","");
    assert(!strcmp(e->text,"🍵") && e->anchor==0 && e->caret==4 && !a.sync);
    draw_field(&a,&s,0);
    assert(focused==1 && pixels[y*s.stride+x+4]!=0xff72e6bc);
    batch(&a,1,0,0,"你好","");
    assert(!strcmp(e->text,"你好") && e->caret==6 && e->anchor==6);
    draw_field(&a,&s,0);
    assert(focused==2 && state.caret==6 && state.anchor==6);
    batch(&a,1,1,0,"X","");
    assert(a.failed && !strcmp(e->text,"你好") && e->caret==6 && e->anchor==6);
    batch(&a,1,3,0,"好","");
    assert(!a.failed && !strcmp(e->text,"你好"));
    batch(&a,1,0,0,"","ma");
    assert(!press(&a,0xff09,9,0));
    assert(!a.preedit[0] && a.active==1 && disabled==1);
    batch(&a,1,0,0,"吗","");
    assert(!strcmp(e->text,"你好") && !a.fields[1].edit.length);
    draw_field(&a,&s,1);
    assert(focused==3 && state.id==2);
    assert(!press(&a,'A','A',1));
    assert(!press(&a,'B','B',1));
    assert(!press(&a,0xff51,0,1));
    assert(!press(&a,0xff08,8,0));
    assert(!strcmp(a.fields[1].edit.text,"A"));
    batch(&a,2,0,0,"","pin");
    assert(!press(&a,0xff1b,0,0));
    assert(disabled==2 && !a.preedit[0] && !strcmp(a.fields[1].edit.text,"A"));
    assert(press(&a,0xff1b,0,0));
#ifdef AUI_PLATFORM_WLCLIPBOARD
    clipboard_checks(&a);
#endif
#ifdef AUI_PLATFORM_WLDND
    drag_checks(&a);
#endif
#ifdef AUI_PLATFORM_WLREPEAT
    repeat_checks(&a);
#endif
    puts("input example: composition pixels, cancellation, focus, Unicode, selection, stale batch and rollback OK");
    return 0;
}

/* One canvas, a clear button and an IME field. The tiny host deliberately
 * handles append/backspace only. See input.c for full keyboard navigation. */
#include "aui_native.h"
#include "aui_transaction.h"
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    int trace = argc==2 && !strcmp(argv[1],"--trace");
    char text[1024]={0}, preedit[1024]={0};
    AuiEdit edit;
    AuiComposition state={.preedit=preedit,.capacity=sizeof preedit,.id=1};
    AuiControl button={.kind=AUI_BUTTON};
    AuiInput input={0};
    if(!aui_edit_init(&edit,text,sizeof text)) return 1;
    void *window=aui_window_create("aUILib","org.auilib.Input",440,200);
    if(!window) return 1;
    int redraw=1, sync=1, result=0;
    for(;;) {
        AuiWindowEvent e;
        int got=aui_window_poll(window,&e,-1);
        if(got<0) { result=1; break; }
        if(!got) continue;
        if(e.kind==AUI_WIN_CLOSE) break;
        if(e.kind==AUI_WIN_RESIZE || e.kind==AUI_WIN_READY) redraw=sync=1;
        if(e.kind==AUI_WIN_BUTTON && e.code==0x110) {
            AuiEvent p={e.x,e.y,e.value,0};
            if(aui_event_dpi(&input,&button,1,&p,96)==1) {
                AuiChange clear={.text="",.revision=state.revision,.id=1,.kind=AUI_TX_COMMIT,.before=edit.length};
                if(aui_transaction(&edit,&state,&clear)!=AUI_TX_OK) { result=1; break; }
                sync=2;
            }
            redraw=1;
        }
        if(e.kind==AUI_WIN_KEY && e.value && e.code==0xff08 && !state.length) {
            aui_edit_key(&edit,AUI_EDIT_BACKSPACE,0);
            redraw=1;sync=2;
        }
        if(e.kind==AUI_WIN_IME) {
            int n=0;
            const AuiImeBatch *b=aui_window_payload(window,&n);
            if(!b || n<(int)sizeof *b || b->id!=1 || b->commit_bytes<0 || b->preedit_bytes<0 ||
               sizeof *b+(size_t)b->commit_bytes+b->preedit_bytes+2!=(size_t)n) continue;
            const char *commit=(const char *)(b+1), *pre=commit+b->commit_bytes+1;
            if(trace) printf("IME commit=[%s] preedit=[%s]\n",commit,pre);
            AuiChange c={commit,state.revision,1,AUI_TX_COMMIT,b->before,b->after,0,0};
            if((b->commit_bytes || b->before || b->after) &&
               aui_transaction(&edit,&state,&c)!=AUI_TX_OK) { result=1; break; }
            c=(AuiChange){pre,state.revision,1,*pre?AUI_TX_PREEDIT:AUI_TX_CANCEL,0,0,b->begin,b->end};
            if(aui_transaction(&edit,&state,&c)!=AUI_TX_OK) { result=1; break; }
            redraw=1;sync=1;
        }
        if(!redraw) continue;
        AuiSurface s;
        int ok=aui_window_begin(window,&s);
        if(ok<0) {result=1;break;}
        if(!ok) continue;
        int scale=aui_window_scale(window), u=(scale*8+60)/120;
        if(u<1) u=1;
        AuiRect field={2*u,s.height/2-3*u,s.width-16*u,6*u};
        button.bounds=(AuiRect){s.width-12*u,field.y,10*u,field.h};
        aui_round(&s,&(AuiRect){0,0,s.width,s.height},0,0xff162437);
        aui_round(&s,&field,u,0xff26394e);
        aui_paint_dpi(&s,&button,aui_theme(),input.active?AUI_PRESSED:0,scale*96/120);
        AuiFont f={"sans",2*u,500,0xff112938,AUI_LABEL_CENTER};
        aui_label(&s,&button.bounds,"清空",&f);
        char line[sizeof text+sizeof preedit];
        snprintf(line,sizeof line,"%s%s",text,preedit);
        f.argb=0xfff1f8fa;f.flags=AUI_LABEL_ELLIPSIS;
        field.x+=u;field.w-=2*u;
        aui_label(&s,&field,line,&f);
        if(sync) {
            AuiRect size={0};
            aui_text_measure(line,&f,&size);
            int dx=size.w<field.w?size.w:field.w;
            AuiImeState meta={text,edit.caret,edit.anchor,field.x+dx,field.y+u,2,4*u,1,
                              sync==2?AUI_IME_EXTERNAL:0};
            int enabled=aui_ime_focus(window,&meta);
            if(trace) printf("FOCUS enabled=%d scale=%d\n",enabled,scale);
            sync=0;
        }
        if(!aui_window_present(window)) {result=1;break;}
        redraw=0;
    }
    if(trace) printf("FINAL text=[%s] preedit=[%s]\n",text,preedit);
    aui_window_destroy(window);
    return result;
}

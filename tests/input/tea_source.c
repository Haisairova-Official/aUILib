/* A test peer on lab.py's private display. Read-only synthetic URI sources. */
#include "aui_native.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv){
    assert(argc==5 && getenv("LAB") && getenv("AUI_LAB_NIRI_PID"));
    void *w=aui_window_create("Directories","org.auilib.TeaSource",320,240);
    assert(w);
    int which=1;
    for(;;){
        AuiWindowEvent e;
        int rc=aui_window_poll(w,&e,-1);
        assert(rc>=0);
        if(!rc)continue;
        if(e.kind==AUI_WIN_CLOSE)break;
        if(e.kind==AUI_WIN_RESIZE || e.kind==AUI_WIN_READY){
            AuiSurface s;
            if(aui_window_begin(w,&s)==1){
                for(int y=0;y<s.height;y++)
                    for(int x=0;x<s.width;x++)s.pixels[y*s.stride+x]=0xff134949;
                assert(aui_window_present(w));
            }
        }
        if(e.kind==AUI_WIN_KEY && e.value==AUI_KEY_PRESS){
            if(e.unicode=='c')assert(aui_clipboard_set(w,"路径/🙂",e.serial)==1);
            if(e.unicode>='1' && e.unicode<='4')which=e.unicode-'0';
        }
        if(e.kind==AUI_WIN_BUTTON && e.value && e.code==0x110)
            assert(aui_drag_start(w,AUI_DRAG_URI,argv[which],e.serial)==1);
    }
    aui_window_destroy(w);
}

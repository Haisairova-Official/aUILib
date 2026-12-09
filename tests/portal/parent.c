#include "aui_portal.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
int main(int argc,char **argv){
    assert(argc==2);
    int expected=atoi(argv[1]);
    assert(!aui_window_export(NULL));aui_window_unexport(NULL);
    for(int seq=0;seq<3;seq++){
        void *w=aui_window_create("parent","org.auilib.Parent",288,164);
        assert(w);
        AuiSurface s;int n=0;
        for(int i=0;i<60 && !n;i++){
            AuiWindowEvent e;
            assert(aui_window_poll(w,&e,100)>=0);
            n=aui_window_begin(w,&s);
        }
        assert(n==1);
        for(int y=0;y<s.height;y++)for(int x=0;x<s.width;x++)s.pixels[y*s.stride+x]=0xff26394e;
        assert(aui_window_present(w)==1);
        for(int i=0;i<6;i++){
            const char *id=aui_window_export(w);
            assert(!!id==expected);
            if(id)assert(!strncmp(id,"wayland:",8) && id[8] && aui_window_export(w)==id);
            if(i!=5){aui_window_unexport(w);aui_window_unexport(w);}
        }
        aui_window_destroy(w);
    }
    printf("parent xdg-foreign-v2=%d, 18 export lifetimes and automatic teardown PASS\n",expected);
}

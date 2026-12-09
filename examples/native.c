/* Example application only. The window and text backends live in .S files. */
#include "aui_native.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
static int px(int n,int scale){return (n*scale+60)/120;}
static int paint(void *w,int count,int smoke){
    AuiSurface s;
    int ok=aui_window_begin(w,&s);
    if(ok!=1)return ok;
    int z=aui_window_scale(w), pad=px(24,z),bar=px(42,z);
    int width=s.width-2*pad;
    AuiRect full={0,0,s.width,s.height},title={pad,0,width-bar,bar};
    AuiRect close={s.width-bar,0,bar,bar}, heading={pad,bar,width,px(56,z)};
    AuiRect action={pad,bar+px(67,z),width,px(44,z)};
    AuiFont font={"sans",px(14,z),500,0xffbccde4,AUI_LABEL_ELLIPSIS};
    memset(s.pixels,0,(size_t)s.stride*s.height*4);
    aui_round(&s,&full,px(14,z),0xf0192233);
    aui_label(&s,&title,"aUILib    /    Wayland",&font);
    font.flags=AUI_LABEL_CENTER;
    aui_label(&s,&close,"×",&font);
    font.size=px(22,z);font.weight=700;font.argb=0xfff4f8ff;
    font.flags=AUI_LABEL_ELLIPSIS;
    int drawn=aui_label(&s,&heading,"原生窗口  ·  Native window",&font);
    aui_round(&s,&action,px(10,z),0xff87e4c0);
    char label[96];
    snprintf(label,sizeof label,"点击计数   %d     ·     %d%%",count,(z*100+60)/120);
    font=(AuiFont){"sans",px(15,z),600,0xff102f2a,AUI_LABEL_CENTER};
    aui_label(&s,&action,label,&font);
    if(smoke)printf("frame %d x %d scale %d\n",s.width,s.height,z);
    return aui_window_present(w)&&(!smoke||drawn)?s.width:-1;
}
int main(int argc,char **argv){
    int smoke=argc>1&&!strcmp(argv[1],"--smoke");
    void *w=aui_window_create("aUILib Native","org.auilib.Native",460,200);
    if(!w)return 1;
    aui_window_action(w,AUI_WIN_GLASS,1);
    int width=0,count=0,dirty=0,frames=0,status=0;
    time_t start=time(NULL);
    for(;;){
        if(smoke&&time(NULL)-start>5){status=2;break;}
        AuiWindowEvent e={0};
        int n=aui_window_poll(w,&e,dirty?0:smoke?100:-1);
        if(n<0){status=3;break;}
        if(e.kind==AUI_WIN_CLOSE||(e.kind==AUI_WIN_KEY&&e.value&&e.code==0xff1b))break;
        if(e.kind==AUI_WIN_RESIZE||e.kind==AUI_WIN_READY)dirty=1;
        if(e.kind==AUI_WIN_BUTTON&&e.value&&e.code==0x110){
            int z=aui_window_scale(w);
            if(e.y<px(42,z)){
                if(e.x>=width-px(42,z))break;
                aui_window_action(w,AUI_WIN_MOVE,0);
            }else if(e.x>=px(24,z)&&e.x<width-px(24,z)&&e.y>=px(109,z)&&e.y<px(153,z)){
                count++;dirty=1;
            }
        }
        if(e.kind==AUI_WIN_KEY&&e.value&&e.unicode==' '){count++;dirty=1;}
        if(dirty){
            int rc=paint(w,count,smoke);
            if(rc<0){status=4;break;}
            dirty=0;
            if(rc>0){
                width=rc;
                if(smoke){if(++frames==8)break;dirty=1;}
            }
        }
    }
    aui_window_destroy(w);
    return smoke&&frames!=8?5:status;
}

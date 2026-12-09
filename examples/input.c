/* Application sample. The IME protocol, window and UTF-8 edits live in aUILib.
 * Pass -include <build>/auimanifest.inc to opt into manifest-selected features.
 * --trace writes this example's input (including committed text) to stdout. */
#include "aui_native.h"
#include "aui_edit.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

enum { CAP=16384, PRE=4096 };
typedef struct {
    AuiEdit edit;
    char text[CAP];
    AuiRect box;
#ifdef AUI_PLATFORM_WLDND
    AuiRect handle;
    char uris[CAP];
#endif
} Field;
typedef struct {
    void *window;
    Field fields[2];
    int active, scale, width, trace, dirty, sync, enabled, failed;
    char preedit[PRE];
    int begin, end;
    AuiFont font;
#ifdef AUI_PLATFORM_WLDND
    int drag_over, drag_source;
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
    /* 0 idle, positive field id waiting, -1 draining a stale request. */
    int paste;
#endif
} App;

static int px(const App *app,int x){return (x*app->scale+60)/120;}
static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
static int measure(const char *s,int bytes,const AuiFont *font){
    if(bytes<=0)return 0;
    char part[CAP+PRE];
    if(bytes>=(int)sizeof part)return 0;
    memcpy(part,s,bytes);
    part[bytes]=0;
    AuiRect size;
    return aui_text_measure(part,font,&size)?size.w:0;
}
static void fill(const AuiSurface *s,AuiRect r,int radius,uint32_t color){
    if(r.w>0&&r.h>0)aui_round(s,&r,radius,color);
}
static void label(App *a,const AuiSurface *s,AuiRect box,const char *text,int size,int weight,uint32_t color){
    AuiFont f={"sans",px(a,size),weight,color,AUI_LABEL_ELLIPSIS};
    aui_label(s,&box,text,&f);
}
static int boundary(const char *s,int pos){
    while(pos>0&&((unsigned char)s[pos]&0xc0)==0x80)pos--;
    return pos;
}
/* The demo uses left-to-right fields. Find the closest UTF-8 caret. */
static int hit(const char *s,int bytes,const AuiFont *f,int x){
    int lo=0,hi=bytes;
    if(x<=0)return 0;
    while(hi-lo>1){
        int mid=boundary(s,(lo+hi)/2);
        if(mid==lo){
            mid++;
            while(mid<hi&&((unsigned char)s[mid]&0xc0)==0x80)mid++;
            if(mid==hi)break;
        }
        if(measure(s,mid,f)<x)lo=mid;
        else hi=mid;
    }
    return x-measure(s,lo,f)<measure(s,hi,f)-x?lo:hi;
}
static void draw_field(App *a,AuiSurface *s,int i){
    Field *f=&a->fields[i];
    AuiEdit *e=&f->edit;
    int active=i==a->active, pad=px(a,14), stroke=max(1,px(a,2));
    AuiRect box=f->box;
    uint32_t border=active?0xff72e6bc:0xff344257;
#ifdef AUI_PLATFORM_WLDND
    if(a->drag_over==i+1)border=0xffffc76e;
#endif
    fill(s,box,px(a,10),border);
    fill(s,(AuiRect){box.x+stroke,box.y+stroke,box.w-2*stroke,box.h-2*stroke},px(a,8),0xff131d2c);
    int x=box.x+pad,y=box.y+stroke,w=min(box.w-2*pad,s->width-x);
    int h=min(box.h-2*stroke,s->height-y);
    if(w<=stroke||h<=0)return;
    AuiSurface inner={s->pixels+y*s->stride+x,w,h,s->stride};
    char display[CAP+PRE];
    int plen=active?(int)strlen(a->preedit):0;
    int at=plen?min(e->caret,e->anchor):e->caret;
    int rest=plen?max(e->caret,e->anchor):e->caret;
    memcpy(display,e->text,at);
    if(plen)memcpy(display+at,a->preedit,plen);
    memcpy(display+at+plen,e->text+rest,e->length-rest+1);
    int len=at+plen+e->length-rest, left=measure(display,at,&a->font);
    int cursor=plen?measure(display,at+max(0,a->begin),&a->font):left;
    if(active)aui_edit_reveal(e,cursor,w-stroke);
    int offset=e->offset;
    if(active){
        int start=plen?at+max(0,min(a->begin,a->end)):min(e->caret,e->anchor);
        int end=plen?at+max(0,max(a->begin,a->end)):max(e->caret,e->anchor);
        if(end>start){
            int selection=measure(display,start,&a->font);
            int right=measure(display,end,&a->font);
            fill(&inner,(AuiRect){selection-offset,px(a,7),right-selection,h-px(a,14)},0,0xff305a65);
        }
    }
    if(len){
        int skip=offset?hit(display,len,&a->font,offset):0;
        if(skip)skip=boundary(display,skip-1);
        int dx=measure(display,skip,&a->font)-offset;
        AuiRect line={dx,0,min(16384,w-dx),h};
        aui_label(&inner,&line,display+skip,&a->font);
    }else if(!active){
        label(a,&inner,(AuiRect){0,0,w,h},"点击输入",16,400,0xff899bb2);
    }
    if(plen){
        int right=measure(display,at+plen,&a->font);
        fill(&inner,(AuiRect){left-offset,h-px(a,8),right-left,stroke},0,0xff72e6bc);
    }
    if(active){
        AuiRect caret={cursor-offset,px(a,10),stroke,max(1,h-px(a,20))};
        if(!plen||a->begin>=0)fill(&inner,caret,0,0xff72e6bc);
        if(a->sync){
            AuiImeState state={e->text,e->caret,e->anchor,x+caret.x,y+caret.y,
                               caret.w,caret.h,i+1,a->sync==2?AUI_IME_EXTERNAL:0};
            a->enabled=aui_ime_focus(a->window,&state);
            if(a->trace)printf("FOCUS id=%d status=%d caret=%d anchor=%d rect=%d,%d,%d,%d scale=%d\n",
                i+1,a->enabled,e->caret,e->anchor,state.x,state.y,state.w,state.h,a->scale);
            a->sync=0;
        }
    }
}
static int paint(App *a){
    AuiSurface s;
    int ok=aui_window_begin(a->window,&s);
    if(ok!=1)return ok;
    a->scale=aui_window_scale(a->window);
    a->width=s.width;
    a->font=(AuiFont){"sans",px(a,18),400,0xfff3f7fe,0};
    int margin=px(a,24),bar=px(a,44);
    int w=min(s.width-2*margin,px(a,600)), x=(s.width-w)/2;
    int y=max(bar+px(a,8),(s.height-px(a,276))/2);
    memset(s.pixels,0,(size_t)s.stride*s.height*4);
    fill(&s,(AuiRect){0,0,s.width,s.height},px(a,14),0xff1d293a);
    label(a,&s,(AuiRect){margin,0,s.width-margin-bar,bar},"aUILib    /    Wayland",13,500,0xffa5b8ce);
    label(a,&s,(AuiRect){s.width-bar+px(a,14),0,bar,bar},"×",21,500,0xffc8d3df);
    label(a,&s,(AuiRect){x,y,w,px(a,40)},"中文输入测试",24,700,0xfff5f8fc);
    for(int i=0;i<2;i++){
        int top=y+px(a,50+94*i);
        label(a,&s,(AuiRect){x,top,w,px(a,24)},i?"备注":"名称",14,500,0xffc3d2e7);
        a->fields[i].box=(AuiRect){x,top+px(a,28),w,px(a,50)};
        draw_field(a,&s,i);
#ifdef AUI_PLATFORM_WLDND
        Field *f=&a->fields[i];
        f->handle=(AuiRect){x+w-px(a,100),top,px(a,100),px(a,24)};
        if(w<px(a,170))f->handle.w=0;
        else{
            int ready=f->edit.length>0;
            fill(&s,f->handle,px(a,6),ready?0xff314b59:0xff263348);
            AuiFont grip={"sans",px(a,13),500,ready?0xff8ee9c9:0xff95a3b8,AUI_LABEL_CENTER};
            aui_label(&s,&f->handle,a->drag_source==i+1?"正在拖动":"⠿  拖出内容",&grip);
        }
#endif
    }
    const char *status=a->failed?"输入未写入，请检查文本长度和选区":
        a->enabled>0?"Tab 切换输入框    ·    Esc 取消预编辑或退出":"键盘直接输入    ·    Tab 切换输入框";
#ifdef AUI_PLATFORM_WLCLIPBOARD
    if(!a->failed)status=a->paste>0?"正在粘贴…":"Ctrl+C 复制    ·    Ctrl+X 剪切    ·    Ctrl+V 粘贴    ·    Tab 切换";
#endif
#ifdef AUI_PLATFORM_WLDND
    if(a->drag_over)status="松开鼠标，将内容放入高亮的输入框";
    else if(!a->failed&&!a->drag_source)status="可拖入文本或文件    ·    拖动右侧手柄复制内容    ·    Tab 切换";
#endif
    label(a,&s,(AuiRect){x,y+px(a,236),w,px(a,30)},status,13,400,
          a->failed?0xffffbc86:0xffa5b8ce);
    return aui_window_present(a->window)?1:-1;
}
#ifdef AUI_PLATFORM_WLCLIPBOARD
static void invalidate_paste(App *a){
    if(a->paste)a->paste=-1;
}
static int clipboard_key(App *a,AuiWindowEvent k){
    if(!(k.modifiers&4)||(k.modifiers&8))return 0;
    unsigned letter=k.code|32u;
    if(letter!='c'&&letter!='x'&&letter!='v')return 0;
    if(k.value!=1)return 1; /* Key repeats do not authorize a new transfer. */
    AuiEdit *e=&a->fields[a->active].edit;
    int status;
    if(letter=='v'){
        /* Don't let a second request claim an older queued completion. */
        if(a->paste)return 1;
        status=aui_clipboard_request(a->window);
        if(status==1)a->paste=a->active+1;
    }else{
        if(e->anchor==e->caret)return 1;
        int start=min(e->anchor,e->caret),n=max(e->anchor,e->caret)-start;
        char copy[CAP];
        memcpy(copy,e->text+start,n);
        copy[n]=0;
        status=aui_clipboard_set(a->window,copy,k.serial);
        if(status==1&&letter=='x'){
            invalidate_paste(a);
            aui_edit_key(e,AUI_EDIT_DELETE,0);
            a->sync=2;
        }
    }
    a->failed=status!=1;
    a->dirty=1;
    if(a->trace)printf("CLIP id=%d key=%c status=%d\n",a->active+1,letter,status);
    return 1;
}
static void paste_done(App *a,int status){
    int target=a->paste;
    a->paste=0;
    if(target!=a->active+1||a->preedit[0])return;
    int n=0;
    const char *text=status==1?aui_window_payload(a->window,&n):NULL;
    AuiEdit *e=&a->fields[a->active].edit;
    a->failed=!text||n<0||n>=e->capacity||(n>0&&!aui_edit_insert(e,text));
    if(!a->failed&&n)a->sync=2;
    a->dirty=1;
    if(a->trace)printf("PASTE id=%d status=%d bytes=%d failed=%d\n",target,status,n,a->failed);
}
#else
#define invalidate_paste(app) ((void)0)
#endif
static void change_field(App *a,int to){
    invalidate_paste(a);
    if(a->preedit[0])aui_ime_focus(a->window,NULL);
    a->preedit[0]=0;
    a->active=to;
    a->failed=0;
    a->dirty=a->sync=1;
}
#ifdef AUI_PLATFORM_WLDND
static int contains(AuiRect r,AuiWindowEvent ev){
    return ev.x>=r.x&&ev.x<r.x+r.w&&ev.y>=r.y&&ev.y<r.y+r.h;
}
/* Display a URI list as one line. Keep the original bytes for a subsequent
 * COPY of the unchanged list. Never open, decode or execute its entries. */
static int uri_line(const char *list,char *out){
    size_t used=0;
    while(*list){
        size_t len=strcspn(list,"\r\n");
        if(len&&*list!='#'){
            if(used+len+(used?3:0)>=CAP)return 0;
            if(used){memcpy(out+used," | ",3);used+=3;}
            memcpy(out+used,list,len);
            used+=len;
        }
        list+=len;
        list+=strspn(list,"\r\n");
    }
    out[used]=0;
    return used!=0;
}
static int drag_start(App *a,AuiWindowEvent ev){
    for(int i=0;i<2;i++){
        Field *f=&a->fields[i];
        if(!contains(f->handle,ev))continue;
        AuiEdit *e=&f->edit;
        if(!e->length||a->drag_source||!ev.serial)return 1;
        const char *data=e->text;
        int format=AUI_DRAG_TEXT;
        char line[CAP];
        if(e->caret!=e->anchor){
            int start=min(e->caret,e->anchor),n=max(e->caret,e->anchor)-start;
            memcpy(line,e->text+start,n);
            line[n]=0;
            data=line;
        }else if(f->uris[0]&&uri_line(f->uris,line)&&!strcmp(e->text,line)){
            format=AUI_DRAG_URI;
            data=f->uris;
        }
        int status=aui_drag_start(a->window,format,data,ev.serial);
        if(status==1)a->drag_source=i+1;
        a->failed=status!=1;
        a->dirty=1;
        if(a->trace)printf("DRAG id=%d format=%d status=%d\n",i+1,format,status);
        return 1;
    }
    return 0;
}
static void drag_event(App *a,AuiWindowEvent ev){
    int id=0;
    for(int i=0;i<2;i++)if(contains(a->fields[i].box,ev))id=i+1;
    switch(ev.kind){
    case AUI_WIN_DRAG_ENTER:
    case AUI_WIN_DRAG_MOTION:
        a->drag_over=ev.value>0?id:0;
        break;
    case AUI_WIN_DRAG_LEAVE:
        a->drag_over=0;
        break;
    case AUI_WIN_DRAG_FINISHED:
    case AUI_WIN_DRAG_CANCELLED:
    case AUI_WIN_RESET:
        a->drag_over=a->drag_source=0;
        break;
    case AUI_WIN_DROP:{
        a->drag_over=0;
        if(!id)break;
        Field *f=&a->fields[id-1];
        int n=0;
        const char *raw=ev.value==1?aui_window_payload(a->window,&n):NULL;
        const char *text=raw;
        char line[CAP];
        a->failed=1;
        if(!raw||n<=0||n>=CAP)break;
        if(ev.code==AUI_DRAG_URI){
            if(!uri_line(raw,line))break;
            text=line;
        }else if(ev.code!=AUI_DRAG_TEXT)break;
        if(!aui_edit_insert(&f->edit,text))break;
        change_field(a,id-1);
        a->sync=2;
        f->uris[0]=0;
        if(ev.code==AUI_DRAG_URI&&!strcmp(f->text,line))memcpy(f->uris,raw,n+1);
        break;
    }
    default:return;
    }
    a->dirty=1;
    if(a->trace)printf("DND event=%d id=%d format=%u status=%d failed=%d\n",
                       ev.kind,id,ev.code,ev.value,a->failed);
}
#endif
static void ime(App *a){
    int n=0;
    const AuiImeBatch *b=aui_window_payload(a->window,&n);
    if(!b||n<(int)sizeof *b||b->id!=a->active+1)return;
    if(b->commit_bytes<0||b->preedit_bytes<0||b->preedit_bytes>=PRE||
       (size_t)n!=sizeof *b+(size_t)b->commit_bytes+b->preedit_bytes+2)return;
    const char *commit=(const char *)(b+1),*pre=commit+b->commit_bytes+1;
    if(commit[b->commit_bytes]||pre[b->preedit_bytes])return;
    AuiEdit *e=&a->fields[a->active].edit;
    if(b->commit_bytes||b->before||b->after||b->preedit_bytes)invalidate_paste(a);
    if(b->commit_bytes||b->before||b->after){
        a->failed=!aui_edit_apply_ime(e,b->before,b->after,commit);
        a->sync=1;
    }
    memcpy(a->preedit,pre,(size_t)b->preedit_bytes+1);
    a->begin=b->begin<0?-1:boundary(pre,min(b->begin,b->preedit_bytes));
    a->end=b->end<0?-1:boundary(pre,min(b->end,b->preedit_bytes));
    a->dirty=1;
    if(a->trace)printf("IME id=%d serial=%u before=%d after=%d commit=[%s] preedit=[%s] range=%d,%d text=[%s] failed=%d\n",
        b->id,b->serial,b->before,b->after,commit,pre,a->begin,a->end,e->text,a->failed);
}
static void direct(App *a,uint32_t cp){
    if(cp<32||cp==127||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))return;
    char s[5]={0};
    int n=cp<128?1:cp<2048?2:cp<65536?3:4;
    for(int j=n-1;j>0;j--){s[j]=(char)(0x80|(cp&63));cp>>=6;}
    s[0]=(char)(cp|(n==1?0:n==2?0xc0:n==3?0xe0:0xf0));
    invalidate_paste(a);
    a->failed=!aui_edit_insert(&a->fields[a->active].edit,s);
    a->sync=2;a->dirty=1;
}
static int key(App *a,AuiWindowEvent k){
    if(a->trace)printf("KEY id=%d state=%d sym=%x unicode=%x mods=%x serial=%u\n",
        a->active+1,k.value,k.code,k.unicode,k.modifiers,k.serial);
    if(!k.value)return 0;
#ifdef AUI_PLATFORM_WLREPEAT
    /* Repeats are editing input, never a fresh activation or user serial. */
    if(k.value==2&&(a->preedit[0]||(k.modifiers&12)||k.code==0xff1b||
                    k.code==0xff09||k.code==0xfe20))return 0;
#endif
    if(k.code==0xff1b){
        if(!a->preedit[0])return 1;
        change_field(a,a->active);
    }else if(k.code==0xff09||k.code==0xfe20){
        change_field(a,1-a->active);
    }else if(!a->preedit[0]){
        /* Only unconsumed keyboard events reach us. While composing, only
         * the IME's commit alters the document. */
#ifdef AUI_PLATFORM_WLCLIPBOARD
        if(clipboard_key(a,k))return 0;
#endif
        int cmd=0;
        switch(k.code){
        case 0xff51: cmd=AUI_EDIT_LEFT;break;
        case 0xff53: cmd=AUI_EDIT_RIGHT;break;
        case 0xff50: cmd=AUI_EDIT_HOME;break;
        case 0xff57: cmd=AUI_EDIT_END;break;
        case 0xff08: cmd=AUI_EDIT_BACKSPACE;break;
        case 0xffff: cmd=AUI_EDIT_DELETE;break;
        default: if(k.unicode==1)cmd=AUI_EDIT_ALL;
        }
        if(cmd){
            invalidate_paste(a);
            aui_edit_key(&a->fields[a->active].edit,cmd,k.modifiers&1);
            a->dirty=1;a->sync=2;
            a->failed=0;
        }else if(!(k.modifiers&12))direct(a,k.unicode);
    }
    return 0;
}
int main(int argc,char **argv){
    App a={0};
    int smoke=0,rc=0,frames=0;
    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"--trace"))a.trace=1;
        else if(!strcmp(argv[i],"--smoke"))smoke=1;
        else return 2;
    }
    if(a.trace)setvbuf(stdout,NULL,_IOLBF,0);
    a.window=aui_window_create("aUILib Input","org.auilib.Input",560,370);
    if(!a.window)return 1;
#ifdef AUI_PLATFORM_WLDND
    aui_drag_target(a.window,AUI_DRAG_TEXT|AUI_DRAG_URI);
#endif
    for(int i=0;i<2;i++)aui_edit_init(&a.fields[i].edit,a.fields[i].text,CAP);
    time_t start=time(NULL);
    for(;;){
        if(smoke&&time(NULL)-start>4){rc=3;break;}
        AuiWindowEvent ev={0};
        int n=aui_window_poll(a.window,&ev,smoke?100:-1);
        if(n<0){rc=4;break;}
        if(ev.kind==AUI_WIN_CLOSE)break;
        if(ev.kind==AUI_WIN_RESIZE)a.dirty=a.sync=1;
        if(ev.kind==AUI_WIN_READY)a.dirty=1;
        if(ev.kind==AUI_WIN_KEY&&key(&a,ev))break;
        if(ev.kind==AUI_WIN_IME)ime(&a);
#ifdef AUI_PLATFORM_WLDND
        drag_event(&a,ev);
#endif
#ifdef AUI_PLATFORM_WLCLIPBOARD
        if(ev.kind==AUI_WIN_PASTE)paste_done(&a,ev.value);
        if(ev.kind==AUI_WIN_BLUR)invalidate_paste(&a);
        if(ev.kind==AUI_WIN_RESET)a.paste=0;
#endif
        if(ev.kind==AUI_WIN_BLUR||ev.kind==AUI_WIN_RESET){
            a.preedit[0]=0;
            a.dirty=1;
            if(ev.kind==AUI_WIN_RESET){aui_ime_focus(a.window,NULL);a.sync=1;}
        }
        if(ev.kind==AUI_WIN_BUTTON&&ev.code==0x110&&ev.value==1){
            int bar=px(&a,44);
            if(ev.y<bar){
                if(ev.x>=a.width-bar)break;
                aui_window_action(a.window,AUI_WIN_MOVE,0);
            }
#ifdef AUI_PLATFORM_WLDND
            /* Legacy data devices do not report a successful source finish. */
            a.drag_source=0;
            if(!drag_start(&a,ev))
#endif
            for(int i=0;i<2;i++){
                Field *f=&a.fields[i];
                AuiRect r=f->box;
                if(ev.x>=r.x&&ev.x<r.x+r.w&&ev.y>=r.y&&ev.y<r.y+r.h){
                    change_field(&a,i);
                    a.sync=2;
                    int x=ev.x-r.x-px(&a,14)+f->edit.offset;
                    aui_edit_move(&f->edit,hit(f->text,f->edit.length,&a.font,x),ev.modifiers&1);
                }
            }
        }
        if(a.dirty){
            int shown=paint(&a);
            if(shown<0){rc=5;break;}
            a.dirty=0;
            if(shown&&smoke){frames++;break;}
        }
    }
    if(a.trace)printf("FINAL 1=[%s] 2=[%s]\n",a.fields[0].text,a.fields[1].text);
    aui_ime_focus(a.window,NULL);
    aui_window_destroy(a.window);
    return smoke&&!frames?6:rc;
}

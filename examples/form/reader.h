/* Optional host code for this single-window TeaGFX example. All AT-SPI
 * objects and protocol handlers live in the selected assembly adapters. */
#ifndef TEA_READER_H
#define TEA_READER_H
#include "aui_atspi.h"

static struct {
    void *bridge;
    GMainContext *owner;
    int tried, button, retry;
} reader;

static void reader_close(void){
    if(reader.owner)g_main_context_release(reader.owner);
    reader.owner=NULL;
    aui_atspi_close(reader.bridge);
    reader.bridge=NULL;
}
static void reader_result(const Form *f){
    reader.retry=(!f->busy && !f->progress)?f->focus:0;
}
static void reader_focus(Form *f,int id){
    reader.button=id>2?id:0;
    form_focus(f,reader.button?0:id);
}
static void reader_activate(Desktop *d,int id){
    Form *f=&d->form;
    int command=id-2;
    if(command!=FORM_START)reader_focus(f,command);
    else if(!f->path[0].doc.length || !f->path[1].doc.length){
        reader_focus(f,f->path[0].doc.length?2:1);
        reader.retry=f->focus;
    }
    action(d,form_action(f,command));
}
static int reader_key(Desktop *d,AuiWindowEvent e){
    Form *f=&d->form;
    if(f->busy || f->menu.choice.open || !f->unit)return 0;
    if(e.code==0xff09 || e.code==0xfe20){
        int current=reader.button?reader.button:f->focus;
        int reverse=e.code==0xfe20 || (e.modifiers&1);
        reader_focus(f,(current+(reverse?3:5))%5+1);
        return 1;
    }
    if(reader.button){
        if(e.code==0xff1b)reader_focus(f,1);
        else if((e.code==0x20 || e.code==0xff0d) && e.value==AUI_KEY_PRESS)
            reader_activate(d,reader.button);
        return 1;
    }
    if(e.unicode || e.code==0xff08 || e.code==0xffff)reader.retry=0;
    return 0;
}
static void reader_ring(Desktop *d,AuiSurface *s){
    if(!reader.button || !d->form.unit)return;
    AuiRect b=d->form.buttons[reader.button-3].bounds;
    int t=MAX(1,d->form.unit/2);
    b.x-=2*t;b.y-=2*t;b.w+=4*t;b.h+=4*t;
    AuiRect sides[]={{b.x,b.y,b.w,t},{b.x,b.y+b.h-t,b.w,t},
                     {b.x,b.y,t,b.h},{b.x+b.w-t,b.y,t,b.h}};
    for(int i=0;i<4;i++)aui_round(s,&sides[i],0,0xff003f38);
}

static int reader_request(void *,int,const AuiMessage *);
static void reader_sync(Desktop *d){
    Form *f=&d->form;
    if(f->focus || f->busy || !f->unit)reader.button=0;
    if(!f->unit || (!reader.bridge && reader.tried))return;
    int open=f->menu.choice.open,disabled=f->busy?AUI_SEM_DISABLED:0;
    int focus=open?9+f->menu.choice.highlight:reader.button?reader.button:f->focus;
    char pct[16],error[FORM_ROW+32];
    snprintf(pct,sizeof pct,"%d%%",f->progress/10);
    AuiSemantic nodes[11]={0};
    const char *fields[]={"源目录","输出目录"};
    for(int i=0;i<2;i++){
        PathField *p=f->path+i;
        const char *name=fields[i];
        if(reader.retry==i+1 && !f->busy && !f->progress){
            snprintf(error,sizeof error,"%s。%s",name,f->status);
            name=error;
        }
        nodes[i]=(AuiSemantic){i+1,0,AUI_ROLE_FIELD,disabled,f->frame[i],name,p->path,
                               i+1,p->doc.caret,p->doc.anchor,0};
    }
    const char *buttons[]={"选择源目录","选择输出目录",f->busy?"读取中":"预览"};
    for(int i=0;i<3;i++)
        nodes[i+2]=(AuiSemantic){i+3,0,AUI_ROLE_BUTTON,disabled,f->buttons[i].bounds,
                                 buttons[i],NULL,i+1,0,0,0};
    nodes[5]=(AuiSemantic){6,0,AUI_ROLE_PROGRESS,0,f->track,"进度",pct,0,0,0,f->progress};
    nodes[6]=(AuiSemantic){7,0,AUI_ROLE_LABEL,0,f->journal,f->status,NULL,0,0,0,0};
    nodes[7]=(AuiSemantic){8,0,AUI_ROLE_MENU,open?0:AUI_SEM_HIDDEN,f->menu.rect,
                           "目录选项",NULL,0,0,0,0};
    const char *choices[]={"打开系统选择器","示例目录 · 中文","清空路径"};
    for(int i=0;i<3;i++){
        int row=i-f->menu.first;
        AuiRect r=f->menu.rect;
        r.h=f->spec.row_height;r.y+=row*r.h;
        int visible=open && row>=0 && row<f->menu.visible;
        nodes[i+8]=(AuiSemantic){i+9,8,AUI_ROLE_ITEM,visible?0:AUI_SEM_HIDDEN,r,
                                choices[i],NULL,i+1,0,0,0};
    }
    if(focus>=1 && focus<=COUNT(nodes))nodes[focus-1].flags|=AUI_SEM_FOCUSED;
    if(!reader.tried){
        reader.tried=1;
        reader.bridge=aui_atspi_open("TeaGFX 提取预览",NULL,nodes,COUNT(nodes),reader_request,d);
        /* Keep this single-threaded bridge owned across poll. Otherwise a
         * source attached by GDBus may omit the cross-thread wakeup. */
        if(reader.bridge){
            GMainContext *ctx=aui_atspi_context(reader.bridge);
            if(ctx && g_main_context_acquire(ctx))reader.owner=ctx;
            else reader_close();
        }
        if(d->trace)printf("AT-SPI %s\n",reader.bridge?aui_atspi_name(reader.bridge):"unavailable");
    }else{
        /* Publish the old focus loss before the new focus gain. */
        for(int i=0;i<COUNT(nodes);i++)
            if(nodes[i].id!=focus)aui_atspi_update(reader.bridge,nodes+i);
        if(focus>=1 && focus<=COUNT(nodes))aui_atspi_update(reader.bridge,nodes+focus-1);
    }
}

/* AT-SPI byte offsets have already been checked by the bridge. Keep the
 * field's own revision and history for replacement, insertion and deletion. */
static int reader_edit(Form *f,int id,const AuiMessage *m){
    PathField *p=f->path+id-1;
    if(p->ime.length)return 0;
    if(m->type==AUI_ATSPI_SELECT){
        reader_focus(f,id);
        p->doc.anchor=m->x;p->doc.caret=m->y;
        return 1;
    }
    if(m->type==AUI_ATSPI_SET_TEXT)return form_replace(f,id,m->text);
    if(m->type!=AUI_ATSPI_INSERT && m->type!=AUI_ATSPI_DELETE)return 0;
    int a=m->x,b=m->y,n=p->doc.length;
    const char *add=m->type==AUI_ATSPI_INSERT?m->text:"";
    if(a<0 || b<a || b>n || !add || strlen(add)>=(size_t)(FORM_PATH-n+b-a))return 0;
    char buf[FORM_PATH];
    memcpy(buf,p->path,a);
    memcpy(buf+a,add,strlen(add));
    memcpy(buf+a+strlen(add),p->path+b,n-b+1);
    if(!form_replace(f,id,buf))return 0;
    p->doc.caret=p->doc.anchor=a+(int)strlen(add);
    return 1;
}
static int reader_request(void *data,int id,const AuiMessage *m){
    Desktop *d=data;
    Form *f=&d->form;
    if(f->busy || !f->unit || d->request)return 0;
    if(f->menu.choice.open){
        if(id<9 || id>11 || (m->type!=AUI_ATSPI_FOCUS && m->type!=AUI_ATSPI_ACTIVATE))return 0;
        f->menu.choice.highlight=id-9;
        if(m->type==AUI_ATSPI_ACTIVATE)action(d,form_menu(f,AUI_COMMIT,0,0));
    }else if(id>=1 && id<=5 && m->type==AUI_ATSPI_FOCUS)reader_focus(f,id);
    else if(id>=3 && id<=5 && m->type==AUI_ATSPI_ACTIVATE)reader_activate(d,id);
    else if(id>=1 && id<=2 && reader_edit(f,id,m))reader.retry=0;
    else return 0;
    d->dirty=1;d->sync=2;d->paste_id=0;
    reader_sync(d);
    return 1;
}

static int reader_pump(Desktop *d,AuiWaitSource *sources,int *count){
    if(!reader.bridge)return -1;
    int was_dirty=d->dirty;
    for(int i=0;i<32;i++){
        int result=aui_atspi_dispatch(reader.bridge,0);
        if(result<0){reader_close();return -1;}
        if(!result)break;
    }
    if(!was_dirty && d->dirty)return 0;
    /* Query the private context on its sole owner thread. These borrowed
     * descriptors wake aui_wait. The next dispatch checks readiness again. */
    GMainContext *ctx=reader.owner;
    GPollFD fds[AUI_WAIT_MAX];
    int priority,timeout;
    int ready=g_main_context_prepare(ctx,&priority);
    int cap=AUI_WAIT_MAX-*count;
    int n=g_main_context_query(ctx,priority,&timeout,fds,cap);
    if(n>cap)return 20;
    for(int i=0;i<n;i++){
        int events=(fds[i].events&G_IO_IN?AUI_WAIT_READ:0)|
                   (fds[i].events&G_IO_OUT?AUI_WAIT_WRITE:0);
        if(events && fds[i].fd>=0)
            sources[(*count)++]=(AuiWaitSource){.fd=fds[i].fd,.events=events};
    }
    return ready?0:timeout;
}
#endif

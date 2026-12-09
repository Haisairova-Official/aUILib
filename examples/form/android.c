/* Example C application linked separately to the assembly archive. */
#include "form.h"
#include "aui_android_host.h"
#include "aui_android_ime.h"
#include "aui_android_label.h"
#include <stdlib.h>
#include <string.h>

typedef struct {Form form;void *editor;int id,top;AuiAndroidContent content;} Activity;
typedef struct {char path[2][FORM_PATH];} Saved;
static void label(void *a,const AuiSurface *s,const AuiRect *r,const char *text,const AuiFont *font){
    if(*text)aui_android_label(a,s,r,text,font);
}
static void finish_edit(void *a,Activity *app){
    if(!app->editor)return;
    char text[FORM_PATH];
    int n=aui_android_ime_read(a,app->editor,text,sizeof text,NULL);
    aui_android_ime_close(a,app->editor);app->editor=NULL;
    if(n>=0 && n<FORM_PATH)form_replace(&app->form,app->id,text);
}
static void edit(void *a,Activity *app,int id){
    Form *f=&app->form;
    form_focus(f,id);
    app->id=id;
    AuiRect r=f->frame[id-1];r.y+=app->top;
    app->editor=aui_android_ime_open(a,&r,f->path[id-1].path);
    if(app->editor)aui_android_ime_focus(a,app->editor,1);
}
intptr_t aui_android_event(void *a,int event,void *data,size_t bytes){
    Activity *app=aui_android_data(a);
    if(event==AUI_ANDROID_CREATE){
        app=calloc(1,sizeof *app);
        if(!app || !form_init(&app->form)){free(app);return 0;}
        aui_android_set_data(a,app);
        if(data && bytes==sizeof(Saved)){
            Saved *saved=data;
            for(int i=0;i<2;i++)if(memchr(saved->path[i],0,FORM_PATH))
                form_replace(&app->form,i+1,saved->path[i]);
        }
        return 0;
    }
    if(!app)return 0;
    Form *f=&app->form;
    switch(event){
    case AUI_ANDROID_CONTENT:
        if(data)app->content=*(AuiAndroidContent *)data;
        break;
    case AUI_ANDROID_DRAW:{
        const AuiSurface *s=data;
        int u=s->width/90;
        if(u<1)u=1;
        if(u>s->height/100)u=s->height/100;
        if(u<1)u=1;
        /* Android 15 may put the activity canvas under transparent bars. */
        int top=app->content.top,bottom=s->height-app->content.bottom;
        if(top<6*u || top>s->height/3)top=6*u;
        if(bottom<5*u || bottom>s->height/3)bottom=5*u;
        app->top=top;
        aui_round(s,&(AuiRect){0,0,s->width,s->height},0,0xff172e38);
        if(form_layout(f,s->width,s->height-top-bottom,u)){
            AuiSurface body={s->pixels+(size_t)top*s->stride,s->width,s->height-top-bottom,s->stride};
            form_draw(f,&body,&(FormPainter){a,label,NULL});
            if(app->editor){
                AuiRect r=f->frame[app->id-1];r.y+=top;
                aui_android_ime_layout(a,app->editor,&r);
            }
        }
        break;
    }
    case AUI_ANDROID_TOUCH:{
        AuiTouchEvent e=*(AuiTouchEvent *)data;
        if(e.kind==AUI_TOUCH_DOWN)finish_edit(a,app);
        e.y-=app->top;e.slop=2*f->unit;
        int result=form_touch(f,&e);
        if(result==FORM_EDIT_SOURCE || result==FORM_EDIT_OUTPUT)
            edit(a,app,result-FORM_EDIT_SOURCE+1);
        else if(result==FORM_PICK_SOURCE || result==FORM_PICK_OUTPUT)
            edit(a,app,result);
        else if(result==FORM_START){
            form_update(f,500,"路径已接收",0);
            form_update(f,1000,"预览完成，未写入文件",1);
        }
        return AUI_ANDROID_HANDLED|AUI_ANDROID_REDRAW;
    }
    case AUI_ANDROID_SAVE:{
        finish_edit(a,app);
        Saved *saved=calloc(1,sizeof *saved);
        if(!saved)return 0;
        for(int i=0;i<2;i++)memcpy(saved->path[i],f->path[i].path,(size_t)f->path[i].doc.length+1);
        *(size_t *)data=sizeof *saved;
        return (intptr_t)saved;
    }
    case AUI_ANDROID_BACK:
        if(!f->menu.choice.open && !app->editor)return 0;
        form_menu(f,AUI_CANCEL,0,0);finish_edit(a,app);aui_android_draw(a);
        return AUI_ANDROID_HANDLED;
    case AUI_ANDROID_WINDOW_LOST:case AUI_ANDROID_PAUSE:case AUI_ANDROID_CONFIG:
        finish_edit(a,app);form_menu(f,AUI_MENU_BLUR,0,0);
        form_touch(f,&(AuiTouchEvent){.kind=AUI_TOUCH_CANCEL_ALL});break;
    case AUI_ANDROID_DESTROY:
        finish_edit(a,app);aui_android_set_data(a,NULL);free(app);break;
    }
    return 0;
}

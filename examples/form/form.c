#include "form.h"
#include <stdio.h>
#include <string.h>

static int inside(AuiRect r,int x,int y){
    return x>=r.x && y>=r.y && x<r.x+r.w && y<r.y+r.h;
}
void form_note(Form *f,const char *line){
    if(!line) return;
    snprintf(f->status,sizeof f->status,"%s",line);
#ifdef AUI_USE_VIRTUALLIST
    if(f->rows==FORM_ROWS) f->base++;
    else f->rows++;
    size_t index=(f->base+f->rows-2)%FORM_ROWS;
    snprintf(f->log[index],FORM_ROW,"%s",line);
#endif
}
int form_init(Form *f){
    memset(f,0,sizeof *f);
    for(int i=0;i<2;i++){
        PathField *p=&f->path[i];
        if(!aui_edit_init(&p->doc,p->path,FORM_PATH))return 0;
        p->ime=(AuiComposition){.id=i+1,.preedit=p->mark,.capacity=FORM_PATH};
        p->field=(AuiField){.edit=&p->doc,.composition=&p->ime};
#ifdef AUI_USE_HISTORY
        p->history=(AuiHistory){.slots=p->slots,.capacity=FORM_HISTORY};
        for(int j=0;j<=FORM_HISTORY;j++)
            if(!aui_edit_init(p->slots+j,p->storage[j],FORM_PATH))return 0;
#endif
    }
    for(int i=0;i<3;i++) f->buttons[i].kind=AUI_BUTTON;
#ifdef AUI_USE_VIRTUALLIST
    f->list.follow=1; f->base=1;
#endif
#ifdef AUI_USE_MENU
    f->menu.choice.selected=-1;
#endif
#ifdef AUI_PLATFORM_WLWAKE
    form_note(f,"将目录拖到输入框，或点击“选择”。预览不会写入文件。");
#else
    form_note(f,"等待选择源目录和输出目录");
#endif
    form_focus(f,1);
    return 1;
}
void form_focus(Form *f,int id){
    if(id<0 || id>2 || id==f->focus)return;
    if(f->focus>=1 && f->focus<=2)
        aui_field(&f->path[f->focus-1].field,&(AuiFieldEvent){.kind=AUI_FIELD_BLUR},NULL);
    f->focus=id;
    if(id)aui_field(&f->path[id-1].field,&(AuiFieldEvent){.kind=AUI_FIELD_FOCUS},NULL);
}
int form_edit(PathField *p,AuiFieldEvent ev,AuiFieldView *view){
#ifdef AUI_USE_HISTORY
    int recording=ev.kind==AUI_FIELD_CHANGE || ev.kind==AUI_FIELD_KEY;
    if(recording && !aui_history(&p->history,&p->doc,&p->ime,AUI_HISTORY_BEGIN))return 0;
#endif
    int result=aui_field(&p->field,&ev,view);
#ifdef AUI_USE_HISTORY
    if(recording)aui_history(&p->history,&p->doc,&p->ime,AUI_HISTORY_END);
    if(result==AUI_FIELD_UNDO || result==AUI_FIELD_REDO)
        return aui_history(&p->history,&p->doc,&p->ime,result==AUI_FIELD_UNDO?
            AUI_HISTORY_UNDO:AUI_HISTORY_REDO)?AUI_FIELD_CHANGED:0;
#endif
    return result;
}
int form_replace(Form *f,int id,const char *text){
    if(f->busy || !text || id<1 || id>2)return 0;
    form_focus(f,id);
    PathField *p=f->path+id-1;
    int min=p->doc.caret<p->doc.anchor?p->doc.caret:p->doc.anchor;
    int max=p->doc.caret>p->doc.anchor?p->doc.caret:p->doc.anchor;
    AuiChange c={text,p->ime.revision,id,AUI_TX_COMMIT,min,p->doc.length-max,0,0};
    return form_edit(p,(AuiFieldEvent){.kind=AUI_FIELD_CHANGE,.change=&c},NULL)==AUI_FIELD_CHANGED;
}
void form_scroll(Form *f,int delta){
#ifdef AUI_USE_VIRTUALLIST
    if(f->journal.h>0){
        aui_virtual_list(&f->list,&(AuiVirtualSource){NULL,f->base,f->rows,6*f->unit,f->journal.h,delta});
#ifdef AUI_USE_SCROLLPAINT
        int u=f->unit;
        f->bar=(AuiRect){f->journal.x+f->journal.w-4*u,f->journal.y+u,3*u,f->journal.h-2*u};
        aui_scroll_range(&f->scroll,f->rows*6*u,f->journal.h);
        f->scroll.pos=f->list.visible_first*6*u+f->list.offset;
#endif
    }
#else
    (void)f;(void)delta;
#endif
}
int form_layout(Form *f,int w,int h,int u){
    if(w<96 || h<128 || w>16384 || h>16384 || u<1 || u>128){
        form_menu(f,AUI_MENU_BLUR,0,0);
        form_focus(f,0);f->input=(AuiInput){0};
        memset(f->touches,0,sizeof f->touches);
        f->unit=0;return 0;
    }
    while(u>1 && (w<52*u || h<100*u))u--;
    int margin=5*u, width=w-2*margin;
    f->unit=u; f->width=w; f->height=h;
    for(int i=0;i<2;i++){
        AuiFlex line={{margin,(19+20*i)*u,width,11*u},2*u,0,0,0};
        AuiFlexItem items[2]={{.minimum=18*u,.natural=30*u,.grow=1,.cross=11*u},
                              {.minimum=18*u,.natural=21*u,.cross=11*u}};
        if(!aui_flex(&line,items,2))return 0;
        f->frame[i]=items[0].rect; f->buttons[i].bounds=items[1].rect;
        AuiRect r=f->frame[i];
        f->path[i].field.inner=(AuiRect){r.x+2*u,r.y+2*u,r.w-4*u,r.h-4*u};
    }
    f->buttons[2].bounds=(AuiRect){w-margin-23*u,55*u,23*u,11*u};
    f->track=(AuiRect){margin,62*u,width-27*u,2*u};
    f->journal=(AuiRect){margin,78*u,width,h-83*u};
#ifdef AUI_USE_MENU
    if(f->menu.choice.open){
        f->spec.viewport=(AuiRect){0,0,w,h};
        f->spec.anchor=f->buttons[f->target-1].bounds;
        f->spec.width=46*u;f->spec.row_height=10*u;f->spec.gap=u;
        form_menu(f,AUI_MENU_LAYOUT,0,0);
    }
#endif
    form_scroll(f,0);
    return 1;
}
#ifdef AUI_USE_MENU
static const char *choices[]={
#ifdef AUI_PLATFORM_PORTALFILE
    "打开系统选择器",
#else
    "手动填写路径",
#endif
    "示例目录 · 中文","清空路径"};
#endif
int form_menu(Form *f,int command,int x,int y){
#ifdef AUI_USE_MENU
    int was_open=f->menu.choice.open,previous=f->focus;
    int pick=aui_menu(&f->menu,&f->spec,&(AuiMenuEvent){command,x,y},&f->focus);
    if(!was_open && f->menu.choice.open && previous>=1 && previous<=2)
        form_edit(&f->path[previous-1],(AuiFieldEvent){.kind=AUI_FIELD_BLUR},NULL);
    if(was_open && !f->menu.choice.open && f->focus>=1 && f->focus<=2)
        form_edit(&f->path[f->focus-1],(AuiFieldEvent){.kind=AUI_FIELD_FOCUS},NULL);
    if(pick==1)return f->target;
    if(pick==2)form_replace(f,f->target,f->target==1?"/示例/茶绘素材":"/示例/导出目录");
    if(pick==3)form_replace(f,f->target,"");
#else
    (void)f;(void)command;(void)x;(void)y;
#endif
    return FORM_IDLE;
}
int form_action(Form *f,int action){
    if(f->busy)return FORM_IDLE;
    if(action==FORM_PICK_SOURCE || action==FORM_PICK_OUTPUT){
#ifdef AUI_USE_MENU
        int u=f->unit;
        f->target=action;f->menu.choice.selected=-1;
        f->spec=(AuiMenuSpec){{0,0,f->width,f->height},f->buttons[action-1].bounds,7,3,10*u,46*u,u,3};
        return form_menu(f,AUI_OPEN,0,0);
#else
        return action;
#endif
    }
    if(action==FORM_START && form_begin(f))return FORM_START;
    return FORM_IDLE;
}
int form_tap(Form *f,int x,int y){
    if(!f->unit)return FORM_IDLE;
#ifdef AUI_USE_MENU
    if(f->menu.choice.open)return form_menu(f,AUI_MENU_TAP,x,y);
#endif
    if(f->busy)return FORM_IDLE;
    for(int i=0;i<2;i++)if(inside(f->frame[i],x,y)){
        form_focus(f,i+1);return FORM_EDIT_SOURCE+i;
    }
    int dpi=f->unit*24;
    aui_event_dpi(&f->input,f->buttons,3,&(AuiEvent){x,y,1,0},dpi);
    int id=aui_event_dpi(&f->input,f->buttons,3,&(AuiEvent){x,y,0,0},dpi);
    return form_action(f,id);
}
#ifdef AUI_USE_TOUCH
int form_touch(Form *f,const AuiTouchEvent *e){
    AuiTouchResult out;
    int kind=aui_touch(f->touches,4,e,&out);
    if(kind==AUI_TOUCH_TAP)return form_tap(f,out.x,out.y);
    if(kind==AUI_TOUCH_DRAG && inside(f->journal,out.x,out.y))form_scroll(f,-out.dy);
    return FORM_IDLE;
}
#endif
int form_begin(Form *f){
    if(f->busy)return 0;
    f->progress=0;
    if(!f->path[0].doc.length || !f->path[1].doc.length){
        form_note(f,"请选择有效的源目录和输出目录");return 0;
    }
    form_focus(f,0);f->busy=1;
    form_note(f,"正在检查路径");return 1;
}
void form_update(Form *f,int progress,const char *line,int done){
    if(!f->busy)return;
    if(progress>=0 && progress<=1000)f->progress=progress;
    form_note(f,line);
    if(done)f->busy=0;
}

static void text(const FormPainter *p,const AuiSurface *s,AuiRect r,const char *str,
                 int size,int weight,uint32_t color,int center){
    AuiFont font={"sans",size,weight,color,center?AUI_LABEL_CENTER:AUI_LABEL_ELLIPSIS};
    p->label(p->host,s,&r,str,&font);
}
void form_draw(Form *f,const AuiSurface *s,const FormPainter *p){
    const int u=f->unit,m=5*u,w=f->width-2*m;
    const uint32_t ink=0xff172e38,muted=0xff4d656e,accent=0xff036c64;
    aui_round(s,&(AuiRect){0,0,s->width,s->height},0,0xfff3f6f5);
    text(p,s,(AuiRect){m,3*u,w-29*u,8*u},"TeaGFX  /  提取预览",5*u,700,ink,0);
    for(int i=0;i<2;i++){
        AuiRect r=f->frame[i];
        text(p,s,(AuiRect){m,r.y-7*u,w,6*u},i?"输出目录":"源目录",3*u,600,muted,0);
        aui_round(s,&r,2*u,f->focus==i+1?accent:0xffc6d3d3);
        int b=f->focus==i+1?(u+1)/2:1;
        aui_round(s,&(AuiRect){r.x+b,r.y+b,r.w-2*b,r.h-2*b},2*u-b,0xffffffff);
        if(p->field)p->field(p->host,s,&f->path[i],u);
        else text(p,s,f->path[i].field.inner,f->path[i].path,4*u,400,ink,0);
    }
    const AuiTheme theme={accent,accent,0xff004f4d,0xffd3e2e0,0xffedf7fb,accent};
    for(int i=0;i<3;i++){
        AuiRect r=f->buttons[i].bounds;
        if(i<2)aui_round(s,&r,2*u,0xffdaeae6);
        else aui_paint_dpi(s,&f->buttons[i],&theme,f->busy?AUI_PRESSED:0,u*24);
#ifdef AUI_PLATFORM_WLWAKE
        const char *start=f->busy?"读取中":"预览";
#else
        const char *start=f->busy?"处理中":"开始";
#endif
        text(p,s,r,i==2?start:"选择",4*u,600,i==2?0xffffffff:accent,1);
    }
    char pct[24];snprintf(pct,sizeof pct,"进度   %d%%",f->progress/10);
    text(p,s,(AuiRect){m,54*u,f->track.w,7*u},pct,3*u,600,ink,0);
    aui_progress(s,&f->track,f->progress,&theme);
    text(p,s,(AuiRect){m,69*u,w,7*u},"运行记录",4*u,600,ink,0);
#ifdef AUI_PLATFORM_WLWAKE
    if(f->rows>1 && !f->busy)
        text(p,s,(AuiRect){m+20*u,69*u,w-20*u,7*u},f->status,3*u,500,accent,0);
#endif
#ifdef FORM_DAMAGE
    form_draw_journal(f,s,p);
}
void form_draw_journal(Form *f,const AuiSurface *s,const FormPainter *p){
    int u=f->unit,m=5*u,w=f->width-2*m;
    const uint32_t ink=0xff172e38,muted=0xff4d656e,accent=0xff036c64;
    const AuiTheme theme={accent,accent,0xff004f4d,0xffd3e2e0,0xffedf7fb,accent};
#endif
    aui_round(s,&f->journal,2*u,0xffe5edeb);
#ifdef AUI_USE_VIRTUALLIST
    form_scroll(f,0);
#ifdef AUI_USE_SCROLLPAINT
    aui_scroll_paint(s,&f->scroll,&f->bar,&theme);
#endif
    for(int i=f->list.first;i<f->list.last;i++){
        int y=f->list.first_y+(i-f->list.first)*6*u;
        if(y<0 || y+6*u>f->journal.h)continue;
        AuiRect r={m+2*u,f->journal.y+y,w-4*u,6*u};
#ifdef AUI_USE_SCROLLPAINT
        r.w-=3*u;
#endif
        text(p,s,r,f->log[(f->base+i-1)%FORM_ROWS],3*u,400,muted,0);
    }
#else
    text(p,s,f->journal,f->status,3*u,400,muted,0);
#endif
#ifdef AUI_USE_MENU
    if(f->menu.choice.open){
        AuiRect r=f->menu.rect;
        aui_round(s,&(AuiRect){r.x-1,r.y-1,r.w+2,r.h+2},2*u,0xff96b5af);
        aui_round(s,&r,2*u,0xffffffff);
        for(int i=0;i<f->menu.visible;i++){
            int k=i+f->menu.first;
            AuiRect row={r.x,r.y+i*f->spec.row_height,r.w,f->spec.row_height};
            if(k==f->menu.choice.highlight)aui_round(s,&row,u,0xffd4eee8);
            text(p,s,row,choices[k],3*u,500,ink,1);
        }
    }
#endif
}

/* Linux example application. Pango supplies a single shaped layout per path.
 * aUILib consumes its grapheme edges for selection, hit testing and IME. */
#include "form.h"
#include "aui_decoration.h"
#include "aui_portal.h"
#include "aui_wait.h"
#ifdef AUI_PLATFORM_WLFRAME
#include "aui_frame.h"
#endif
#ifdef FORM_DAMAGE
#include "aui_damage.h"
#endif
#include <pango/pangocairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef AUI_PLATFORM_WLWAKE
#include "preview.h"
#endif
#define COUNT(a) ((int)(sizeof(a)/sizeof((a)[0])))
typedef struct {
    char text[FORM_PATH*2];
    AuiTextCell cells[FORM_PATH*2];
    AuiRect rects[FORM_PATH*2];
    AuiFieldView view;
} Shaped;
typedef struct {
    Form form;
    void *window;
    Shaped shape[2];
#ifdef AUI_PLATFORM_WLWAKE
    Preview job;
#endif
    int trace,sync,dirty,pressed,paste_id;
#ifdef AUI_PLATFORM_WLFRAME
    int frame_pending;
#endif
#ifdef FORM_DAMAGE
    AuiDamage damage;
#endif
    uint64_t paste_revision;
#ifdef AUI_PLATFORM_PORTALFILE
    void *request;
    int target;
#endif
    AuiRect caption[4];
    int controls,caption_height,decor;
} Desktop;
#ifdef AUI_PLATFORM_ATSPI
static void action(Desktop *,int);
#include "reader.h"
#endif

static void label(void *ctx,const AuiSurface *s,const AuiRect *r,const char *str,const AuiFont *font){
    (void)ctx;aui_label(s,r,str,font);
}
#ifdef AUI_PLATFORM_PANGOGEOMETRY
#include "shape.h"
#else
static int visual(const void *a,const void *b){
    const AuiTextCell *l=a,*r=b;return l->bounds.x-r->bounds.x;
}
#endif
static void draw_field(void *ctx,const AuiSurface *s,PathField *path,int u){
    Desktop *d=ctx;
    Shaped *a=&d->shape[path->ime.id-1];
    AuiFieldView *v=&a->view;
    *v=(AuiFieldView){.text=a->text,.size=sizeof a->text,.rects=a->rects,.capacity=COUNT(a->rects),.cells=a->cells};
    if(aui_field(&path->field,&(AuiFieldEvent){.kind=AUI_FIELD_DISPLAY},v)!=1)return;
    cairo_surface_t *image=cairo_image_surface_create_for_data((unsigned char *)s->pixels,CAIRO_FORMAT_ARGB32,s->width,s->height,4*s->stride);
    cairo_t *cr=cairo_create(image);
    PangoLayout *layout=pango_cairo_create_layout(cr);
    PangoFontDescription *font=pango_font_description_from_string("Sans");
    pango_font_description_set_absolute_size(font,4*u*PANGO_SCALE);
    pango_layout_set_font_description(layout,font);
    pango_font_description_free(font);
    pango_layout_set_text(layout,a->text,v->bytes);
    AuiRect r=path->field.inner;
    int height=0;
#ifdef AUI_PLATFORM_PANGOGEOMETRY
    pango_layout_set_single_paragraph_mode(layout,TRUE);
    pango_layout_get_pixel_size(layout,NULL,&height);
    v->count=shape_cells(layout,a->cells,COUNT(a->cells),r.h);
    if(v->count<1 || v->count>COUNT(a->cells)){
        v->count=0;
        g_object_unref(layout);cairo_destroy(cr);cairo_surface_destroy(image);
        return;
    }
#else
    int n=0;
    pango_layout_get_pixel_size(layout,NULL,&height);
    const PangoLogAttr *attrs=pango_layout_get_log_attrs_readonly(layout,&n);
    const char *at=a->text;int previous=0;
    for(int i=1;i<n;i++){
        at=g_utf8_next_char(at);
        if(!attrs[i].is_cursor_position)continue;
        int next=(int)(at-a->text);
        PangoRectangle box;
        pango_layout_index_to_pos(layout,previous,&box);
        int x=PANGO_PIXELS(box.x),right=PANGO_PIXELS(box.x+box.width);
        a->cells[v->count++]=(AuiTextCell){x<=right?previous:next,x<=right?next:previous,
            {MIN(x,right),0,abs(x-right),r.h}};
        previous=next;
    }
    if(!v->count)a->cells[v->count++]=(AuiTextCell){0,0,{0,0,0,r.h}};
    qsort(a->cells,v->count,sizeof a->cells[0],visual);
#endif
    if(aui_field(&path->field,&(AuiFieldEvent){.kind=AUI_FIELD_LAYOUT},v)==1){
        cairo_rectangle(cr,r.x,r.y,r.w,r.h);cairo_clip(cr);
        cairo_set_source_rgb(cr,.71,.90,.87);
        for(int i=0;i<MIN(v->capacity,v->required);i++){
            AuiRect b=a->rects[i];
            if(b.w>0 && b.h>0)cairo_rectangle(cr,b.x,b.y,b.w,b.h);
        }
        cairo_fill(cr);
        if(v->marked_first>=0 && v->marked_last>v->marked_first){
            PangoAttrList *attrs2=pango_attr_list_new();
            PangoAttribute *mark=pango_attr_underline_new(PANGO_UNDERLINE_SINGLE);
            mark->start_index=v->marked_first;mark->end_index=v->marked_last;
            pango_attr_list_insert(attrs2,mark);
            pango_layout_set_attributes(layout,attrs2);pango_attr_list_unref(attrs2);
        }
        cairo_set_source_rgb(cr,.09,.18,.22);
        cairo_move_to(cr,r.x-path->doc.offset,r.y+(r.h-height)/2);
        pango_cairo_show_layout(cr,layout);
        if(v->visible && d->form.focus==path->ime.id){
            cairo_rectangle(cr,v->caret.x,v->caret.y+u,MAX(1,u/3),v->caret.h-2*u);
            cairo_fill(cr);
        }
    }
    g_object_unref(layout);cairo_destroy(cr);cairo_surface_flush(image);cairo_surface_destroy(image);
}
#ifdef FORM_DAMAGE
/* A pending full paint always wins over later scrolls. Either buffer may
 * still contain an older layout, even after the other has been repaired. */
enum { JOURNAL_ONLY=2 };
static const AuiRect *journal_repair(Desktop *d,const AuiSurface *s,AuiRect *repair){
    Form *f=&d->form;
    int scroll=d->dirty==JOURNAL_ONLY && !d->sync && !f->menu.choice.open &&
               f->unit && f->width==s->width && f->height==s->height;
    int slot=aui_window_slot(d->window);
    const AuiRect *change=scroll?&f->journal:NULL;
    if(aui_damage(&d->damage,slot,s->width,s->height,change,repair)!=1){
        d->damage=(AuiDamage){0};
        *repair=(AuiRect){0,0,s->width,s->height};
        return NULL;
    }
    return change;
}
#endif
static int render(Desktop *d){
#ifdef AUI_PLATFORM_WLFRAME
    /* A release grants storage, not a frame. Do not arm before begin. */
    if(d->frame_pending)return 0;
#endif
    AuiSurface s;
    int ok=aui_window_begin(d->window,&s);
    if(ok<=0)return ok;
    int scale=aui_window_scale(d->window);
    Form *f=&d->form;
#ifdef FORM_DAMAGE
    AuiRect repair;
    const AuiRect *change=journal_repair(d,&s,&repair);
    if(change && repair.x==change->x && repair.y==change->y &&
       repair.w==change->w && repair.h==change->h){
        /* Restore the paper under the rounded corners before drawing. */
        aui_round(&s,&repair,0,0xfff3f6f5);
        form_draw_journal(f,&s,&(FormPainter){d,label,draw_field});
        goto submit;
    }
#endif
    if(form_layout(f,s.width,s.height,MAX(1,(4*scale+60)/120)))
        form_draw(f,&s,&(FormPainter){d,label,draw_field});
    else aui_round(&s,&(AuiRect){0,0,s.width,s.height},0,0xfff3f6f5);
    d->decor=aui_window_decoration(d->window,AUI_DECOR_QUERY);
    d->controls=d->caption_height=0;
    if((d->decor&AUI_DECOR_DRAW) && s.width>=48*f->unit && f->unit>0){
        int u=f->unit;
        d->caption_height=11*u;
        d->controls=aui_caption_layout(&(AuiCaption){s.width-2*u,u,9*u,9*u,0,0},d->caption);
        for(int i=0;i<d->controls;i++){
            AuiRect r=d->caption[i];
            if(i==1 && (d->decor&AUI_DECOR_MAXIMIZED)){
                r.x+=u/2;r.y-=u/2;aui_caption_icon(&s,&r,2,0xff4d656e);
                r.x-=u;r.y+=u;
            }
            aui_caption_icon(&s,&r,i+1,0xff172e38);
        }
    }
    if(d->sync){
        int id=f->focus,enabled;
        if(id>0 && id<=2){
            PathField *p=&f->path[id-1];
            AuiRect c=d->shape[id-1].view.caret;
            AuiImeState state={p->path,p->doc.caret,p->doc.anchor,c.x,c.y,MAX(1,c.w),MAX(1,c.h),id,
                               d->sync==2?AUI_IME_EXTERNAL:0};
            enabled=aui_ime_focus(d->window,&state);
        }else enabled=aui_ime_focus(d->window,NULL);
        if(d->trace)printf("FOCUS id=%d enabled=%d scale=%d\n",id,enabled,scale);
        d->sync=0;
    }
#ifdef AUI_PLATFORM_ATSPI
    reader_sync(d);
    reader_ring(d,&s);
#endif
#ifdef FORM_DAMAGE
submit:
    /* Repair can be larger than the change since the preceding commit. */
    d->frame_pending=aui_window_frame(d->window,change)==1;
#elif defined(AUI_PLATFORM_WLFRAME)
    d->frame_pending=aui_window_frame(d->window,NULL)==1;
#endif
#if defined(AUI_PLATFORM_WLWAKE) && defined(AUI_USE_SCROLLPAINT)
    if(d->trace)printf("FRAME w=%d h=%d unit=%d offsets=%d,%d rows=%d pos=%d focus=%d\n",
        s.width,s.height,f->unit,f->path[0].doc.offset,f->path[1].doc.offset,f->rows,f->scroll.pos,f->focus);
#endif
    d->dirty=0;return aui_window_present(d->window)?1:-1;
}
static int change(PathField *p,int kind,const char *text,int before,int after,int begin,int end){
    AuiChange c={text,p->ime.revision,p->ime.id,kind,before,after,begin,end};
    return form_edit(p,(AuiFieldEvent){.kind=AUI_FIELD_CHANGE,.change=&c},NULL);
}
static int input_batch(Desktop *d){
    int n=0;const AuiImeBatch *b=aui_window_payload(d->window,&n);
    if(!b || n<(int)sizeof *b || b->id<1 || b->id>2 || b->id!=d->form.focus ||
       b->commit_bytes<0 || b->preedit_bytes<0 || sizeof *b+(size_t)b->commit_bytes+b->preedit_bytes+2!=(size_t)n)return 0;
    PathField *p=&d->form.path[b->id-1];
    const char *commit=(const char *)(b+1),*mark=commit+b->commit_bytes+1;
    if(d->trace)printf("IME id=%d commit=[%s] preedit=[%s]\n",b->id,commit,mark);
    /* Some IMEs acknowledge each surrounding-text update with an empty
     * batch. Never turn that acknowledgement into an edit or a new sync. */
    int committed=b->commit_bytes || b->before || b->after;
    if(!committed && p->ime.length==b->preedit_bytes &&
       (!p->ime.length || (p->ime.caret==b->begin && p->ime.anchor==b->end &&
        !memcmp(p->mark,mark,(size_t)p->ime.length))))return 0;
    if(committed && change(p,AUI_TX_COMMIT,commit,b->before,b->after,0,0)!=AUI_FIELD_CHANGED)return 0;
    if(*mark || p->ime.length)
        change(p,*mark?AUI_TX_PREEDIT:AUI_TX_CANCEL,mark,0,0,b->begin,b->end);
    d->sync=1;
    return 1;
}
static void action(Desktop *d,int a){
    Form *f=&d->form;
    if(a==FORM_START){
#ifdef AUI_PLATFORM_WLWAKE
        preview_start(&d->job,f);
#else
        form_update(f,500,"路径已接收",0);
        form_update(f,1000,"预览完成，未写入文件",1);
#endif
    }else if(a==FORM_PICK_SOURCE || a==FORM_PICK_OUTPUT){
        form_focus(f,a);
#ifdef AUI_PLATFORM_PORTALFILE
        if(d->request)return;
        const char *parent=aui_window_export(d->window);
        d->request=aui_portal_choose(parent?parent:"",a==1?"选择源目录":"选择输出目录",1);
        if(d->request){d->target=a;return;}
        aui_window_unexport(d->window);
        form_note(f,"系统选择器不可用，请手动输入路径");
#else
        form_note(f,"请在已聚焦的输入框填写目录");
#endif
    }
}
static void key(Desktop *d,AuiWindowEvent e){
    if(!e.value)return;
    Form *f=&d->form;
    if(d->trace)printf("KEY id=%d state=%d sym=%x\n",f->focus,e.value,e.code);
#ifdef AUI_PLATFORM_ATSPI
    if(reader_key(d,e))return;
#endif
    if(f->menu.choice.open){
        int cmd=e.code==0xff52?AUI_PREV:e.code==0xff54?AUI_NEXT:e.code==0xff0d?AUI_COMMIT:e.code==0xff1b?AUI_CANCEL:0;
        if(cmd)action(d,form_menu(f,cmd,0,0));
        return;
    }
    static const AuiActionBinding map[]={
        {AUI_ACTION_KEY,0xff09,0,1,0},{AUI_ACTION_KEY,0xfe20,AUI_MOD_SHIFT,1,0},
        {AUI_ACTION_KEY,0xff0d,0,2,0},{AUI_ACTION_KEY,0xffc1,0,3,0}
    };
    AuiActionEvent k={AUI_ACTION_KEY,(int)e.code,e.value,(e.modifiers&1)|((e.modifiers&4)?2:0),e.serial,0,0};
    int command=aui_action_match(&k,map,COUNT(map));
    if(f->busy){
#ifdef AUI_PLATFORM_WLWAKE
        if(e.code==0xff1b)preview_cancel(&d->job,f);
#endif
        return;
    }
    if(command==1){form_focus(f,f->focus==1?2:1);return;}
    if(f->focus<1 || f->focus>2)return;
    PathField *p=&f->path[f->focus-1];
    if(command && !p->ime.length){action(d,form_action(f,command==2?FORM_START:f->focus));return;}
    int code=0;
    if(k.modifiers&AUI_MOD_CTRL){
        if(e.value==AUI_KEY_REPEAT)return;
        code=e.code;
    }else{
        static const unsigned keys[]={0,0xff51,0xff53,0xff50,0xff57,0xff08,0xffff};
        for(int i=1;i<COUNT(keys);i++)if(keys[i]==e.code)code=i;
        if(e.code==0xff1b)code=27;
    }
    if(!code){
        if(!p->ime.length && !(e.modifiers&12) && e.unicode>=32 && e.unicode!=127 && g_unichar_validate(e.unicode)){
            char str[8]={0};g_unichar_to_utf8(e.unicode,str);change(p,AUI_TX_COMMIT,str,0,0,0,0);
        }
        return;
    }
    AuiFieldEvent event={.kind=AUI_FIELD_KEY,.key=code,.modifiers=k.modifiers};
    int result=form_edit(p,event,&d->shape[f->focus-1].view);
    if(result==AUI_FIELD_COPY || result==AUI_FIELD_CUT){
        int a=MIN(p->doc.caret,p->doc.anchor),b=MAX(p->doc.caret,p->doc.anchor);
        if(a==b)return;
        char buf[FORM_PATH];memcpy(buf,p->path+a,b-a);buf[b-a]=0;
        if(aui_clipboard_set(d->window,buf,e.serial)==1 && result==AUI_FIELD_CUT)
            change(p,AUI_TX_COMMIT,"",0,0,0,0);
    }else if(result==AUI_FIELD_PASTE && aui_clipboard_request(d->window)==1){
        d->paste_id=f->focus;d->paste_revision=p->ime.revision;
    }
}
static void pointer(Desktop *d,AuiWindowEvent e){
    Form *f=&d->form;
#ifdef AUI_USE_SCROLLPAINT
    if(!f->menu.choice.open && (f->scroll.drag ||
       (e.kind==AUI_WIN_BUTTON && e.value && e.code==0x110 &&
        e.x>=f->bar.x && e.x<f->bar.x+f->bar.w && e.y>=f->bar.y && e.y<f->bar.y+f->bar.h))){
        int pos=f->scroll.pos;
        aui_scroll_pointer(&f->scroll,&f->bar,e.x,e.y,e.kind==AUI_WIN_MOTION || e.value);
        form_scroll(f,f->scroll.pos-pos);d->pressed=0;return;
    }
#endif
    if(e.kind==AUI_WIN_MOTION){
        if(f->menu.choice.open){form_menu(f,AUI_MENU_HOVER,e.x,e.y);return;}
        if(f->focus<1 || f->focus>2 || !f->path[f->focus-1].field.dragging)return;
        form_edit(&f->path[f->focus-1],(AuiFieldEvent){.kind=AUI_FIELD_DRAG,.x=e.x,.y=e.y},&d->shape[f->focus-1].view);
        d->sync=2;return;
    }
    if(e.code!=0x110)return;
    if(e.value){
        d->pressed=1;
        if(f->menu.choice.open || f->busy)return;
        for(int i=0;i<2;i++){
            AuiRect r=f->frame[i];
            if(e.x>=r.x && e.x<r.x+r.w && e.y>=r.y && e.y<r.y+r.h){
                form_focus(f,i+1);
                r=f->path[i].field.inner;
                e.x=CLAMP(e.x,r.x,r.x+r.w-1);e.y=CLAMP(e.y,r.y,r.y+r.h-1);
                form_edit(&f->path[i],(AuiFieldEvent){.kind=AUI_FIELD_DOWN,.x=e.x,.y=e.y},&d->shape[i].view);
                d->pressed=0;d->sync=2;return;
            }
        }
        aui_event_dpi(&f->input,f->buttons,3,&(AuiEvent){e.x,e.y,1,0},f->unit*24);
    }else{
        if(f->focus>0 && f->focus<=2)
            form_edit(&f->path[f->focus-1],(AuiFieldEvent){.kind=AUI_FIELD_UP},NULL);
        if(!d->pressed)return;
        d->pressed=0;
        if(f->menu.choice.open)action(d,form_menu(f,AUI_MENU_TAP,e.x,e.y));
        else action(d,form_action(f,aui_event_dpi(&f->input,f->buttons,3,&(AuiEvent){e.x,e.y,0,0},f->unit*24)));
        d->sync=2;
    }
}
#ifdef AUI_PLATFORM_PORTALFILE
static void drop_request(Desktop *d){
    if(!d->request)return;
    aui_portal_free(d->request);d->request=NULL;
    aui_window_unexport(d->window);
}
static int portal_step(Desktop *d,AuiWaitSource *source){
    if(!d->request)return 0;
    AuiPortalWait q;
    int status=aui_portal_poll(d->request,&q);
    if(status==AUI_PORTAL_WAIT){
        uint64_t when=q.deadline_us==UINT64_MAX?0:q.deadline_us/1000+(q.deadline_us%1000!=0);
        *source=(AuiWaitSource){.fd=q.fd,.events=q.events,.deadline_ms=when};
        return 1;
    }
    if(status==AUI_PORTAL_OK){
        const char *uri=aui_portal_uri(d->request);
        char *host=NULL,*local=uri?g_filename_from_uri(uri,&host,NULL):NULL;
        const char *result=local && (!host || !*host || !strcmp(host,"localhost"))?local:uri;
        if(!result || !form_replace(&d->form,d->target,result))form_note(&d->form,"路径过长或无效");
        g_free(host);g_free(local);
    }else if(status!=AUI_PORTAL_CANCELLED)form_note(&d->form,"系统选择器不可用，请手动输入路径");
    drop_request(d);
    d->sync=2;d->dirty=1;
    return 0;
}
#endif
#ifdef AUI_PLATFORM_WLDND
static int drop_directory(Form *f,int x,int y,const char *raw){
    if(!raw || f->busy || f->menu.choice.open)return 0;
    int id=0;
    for(int i=0;i<2;i++){
        AuiRect r=f->frame[i];
        if(x>=r.x && x<r.x+r.w && y>=r.y && y<r.y+r.h)id=i+1;
    }
    if(!id)return 0;
    char **list=g_uri_list_extract_uris(raw);
    char *host=NULL,*path=list[0] && !list[1]?g_filename_from_uri(list[0],&host,NULL):NULL;
    int valid=path && (!host || !*host || !g_ascii_strcasecmp(host,"localhost")) &&
              !strpbrk(path,"\r\n") && g_utf8_validate(path,-1,NULL) &&
              strlen(path)<FORM_PATH && form_replace(f,id,path);
    if(!valid)form_note(f,"请每次拖入一个本地目录");
    g_free(host);g_free(path);g_strfreev(list);
    return valid?id:0;
}
#endif
static int next_event(Desktop *d,AuiWindowEvent *e){
#ifdef AUI_PLATFORM_WLWAITSET
#ifdef AUI_PLATFORM_ATSPI
    AuiWaitSource sources[AUI_WAIT_MAX]=
#else
    AuiWaitSource sources[3]=
#endif
        {{.window=d->window,.fd=-1}};
    int count=1;
#ifdef AUI_PLATFORM_PORTALFILE
    count+=portal_step(d,&sources[count]);
#endif
#ifdef AUI_PLATFORM_WLWAKE
    int worker=count++;
    sources[worker]=(AuiWaitSource){.fd=d->job.wake,.events=AUI_WAIT_READ};
#endif
    if(d->dirty && render(d)<0)return -1;
#ifdef AUI_PLATFORM_ATSPI
    int timeout=reader_pump(d,sources,&count);
    if(aui_wait(sources,count,timeout)<0)return -1;
#else
    if(aui_wait(sources,count,-1)<0)return -1;
#endif
#ifdef AUI_PLATFORM_WLWAKE
    if(sources[worker].revents&AUI_WAIT_READ){
        preview_receive(&d->job,&d->form,d->trace);
#ifdef AUI_PLATFORM_ATSPI
        reader_result(&d->form);
#endif
        d->dirty=1;d->sync=2;
    }
#endif
    return (sources[0].revents&AUI_WAIT_WINDOW)?aui_window_poll(d->window,e,0):0;
#else
    return aui_window_poll(d->window,e,-1);
#endif
}
int main(int argc,char **argv){
    static Desktop d;
    if(!form_init(&d.form))return 1;
    d.trace=argc>1 && !strcmp(argv[1],"--trace");
    if(d.trace)setvbuf(stdout,NULL,_IOLBF,0);
    d.window=aui_window_create("TeaGFX  /  提取预览",d.trace?"org.auilib.Input":"org.auilib.Form",680,560);
    if(!d.window)return 1;
#ifdef AUI_PLATFORM_WLWAKE
    d.job.wake=aui_wake_open();
    if(d.job.wake<0){aui_window_destroy(d.window);return 1;}

#endif
#ifdef AUI_PLATFORM_WLDND
    aui_drag_target(d.window,AUI_DRAG_URI);
#endif
    aui_window_decoration(d.window,aui_manifest()->handoff_window_controls?AUI_DECOR_HANDOFF:AUI_DECOR_AUTO);
    d.dirty=d.sync=1;
    int rc=0;
    for(;;){
        AuiWindowEvent e;
        int got=next_event(&d,&e);
        if(got<0){rc=1;break;}
        if(!got)continue;
        if(e.kind==AUI_WIN_CLOSE)break;
#ifdef AUI_PLATFORM_WLFRAME
        if(e.kind==AUI_WIN_FRAME){
            d.frame_pending=0;
            if(d.dirty && render(&d)<0){rc=1;break;}
            continue;
        }
#endif
#ifdef FORM_DAMAGE
        int journal_only=0;
#endif
        if(!d.form.unit && e.kind!=AUI_WIN_RESIZE && e.kind!=AUI_WIN_READY)continue;
        if(e.kind==AUI_WIN_BUTTON && e.code==0x110 && e.value && e.y>=0 && e.y<d.caption_height &&
           !d.form.menu.choice.open && (aui_window_decoration(d.window,AUI_DECOR_QUERY)&AUI_DECOR_DRAW)){
            int button=aui_hit(d.caption,d.controls,e.x,e.y);
            if(button==1)break;
            int op=button==3?AUI_WIN_MINIMIZE:button==2?
                   ((d.decor&AUI_DECOR_MAXIMIZED)?AUI_WIN_RESTORE:AUI_WIN_MAXIMIZE):AUI_WIN_MOVE;
            aui_window_action(d.window,op,0);
            continue;
        }
#ifdef AUI_PLATFORM_PORTALFILE
        if(d.request && e.kind==AUI_WIN_KEY && e.value && e.code==0xff1b){drop_request(&d);continue;}
        if(d.request && e.kind!=AUI_WIN_READY && e.kind!=AUI_WIN_RESIZE && e.kind!=AUI_WIN_BLUR)continue;
#endif
        switch(e.kind){
        case AUI_WIN_RESIZE:d.sync=1;break;
        case AUI_WIN_READY:
            if(!d.dirty)continue;
#ifdef FORM_DAMAGE
            journal_only=d.dirty==JOURNAL_ONLY;
#endif
            break;
        case AUI_WIN_IME:if(!input_batch(&d))continue;break;
        case AUI_WIN_KEY:
            if(!e.value)continue;
            key(&d,e);d.sync=2;break;
        case AUI_WIN_BUTTON:case AUI_WIN_MOTION:
#ifdef FORM_DAMAGE
            journal_only=d.form.scroll.drag;
#endif
            pointer(&d,e);
#ifdef FORM_DAMAGE
            journal_only|=d.form.scroll.drag;
#endif
            break;
        case AUI_WIN_WHEEL:
            if(e.code!=0)continue;
            /* wl_pointer.axis is a signed 24.8 distance. A 15-unit
             * mouse detent advances three rows, scaling smaller distances proportionally. */
            form_scroll(&d.form,(int)((int64_t)e.value*18*d.form.unit/3840));
#ifdef FORM_DAMAGE
            journal_only=1;
#endif
            break;
#ifdef AUI_PLATFORM_WLDND
        case AUI_WIN_DROP:{
            int n=0,id=0;
            const char *raw=e.value==1 && e.code==AUI_DRAG_URI?aui_window_payload(d.window,&n):NULL;
            if(n>0 && n<FORM_PATH*4)id=drop_directory(&d.form,e.x,e.y,raw);
            if(d.trace)printf("DROP id=%d x=%d y=%d [%s]\n",id,e.x,e.y,id?d.form.path[id-1].path:"");
            d.sync=2;break;
        }
#endif
        case AUI_WIN_PASTE:
            if(e.value==1 && d.paste_id==d.form.focus && d.paste_id>0 && d.paste_id<=2){
                int n=0;const char *str=aui_window_payload(d.window,&n);
                PathField *p=d.form.path+d.paste_id-1;
                if(str && n>0 && n<FORM_PATH && p->ime.revision==d.paste_revision)
                    change(p,AUI_TX_PASTE,str,0,0,0,0);
                if(d.trace)printf("PASTE id=%d [%s]\n",d.paste_id,p->path);
                d.sync=2;
            }
            d.paste_id=0;break;
        case AUI_WIN_RESET:case AUI_WIN_BLUR:
            form_menu(&d.form,AUI_MENU_BLUR,0,0);d.pressed=0;
#ifdef AUI_USE_SCROLLPAINT
            d.form.scroll.drag=0;
#endif
            d.form.input=(AuiInput){0};d.paste_id=0;
            if(d.form.focus>0 && d.form.focus<=2){
                int old=d.form.focus;form_focus(&d.form,0);form_focus(&d.form,old);d.sync=1;
            }
            break;
        default:continue;
        }
#ifdef FORM_DAMAGE
        d.dirty=journal_only && d.dirty!=1?JOURNAL_ONLY:1;
#else
        d.dirty=1;
#endif
        if(render(&d)<0){rc=1;break;}
    }
    if(d.trace)printf("FINAL 1=[%s] 2=[%s]\n",d.form.path[0].path,d.form.path[1].path);
#ifdef AUI_PLATFORM_PORTALFILE
    drop_request(&d);
#endif
#ifdef AUI_PLATFORM_WLWAKE
    preview_close(&d.job);
#endif
#ifdef AUI_PLATFORM_ATSPI
    reader_close();
#endif
    aui_window_destroy(d.window);return rc;
}

/* The same form source serves the desktop, NativeActivity and this test. */
#include "form.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Form f;
static int touch(AuiRect r){
    AuiTouchEvent e={AUI_TOUCH_DOWN,8,r.x+r.w/2,r.y+r.h/2,100,6};
    assert(form_touch(&f,&e)==FORM_IDLE);
    e.kind=AUI_TOUCH_UP;e.time_ms+=30;
    return form_touch(&f,&e);
}
static void noop(void *v,const AuiSurface *s,const AuiRect *r,const char *str,const AuiFont *font){
    (void)v;(void)s;assert(r->w>0 && str && font->size>0);
}
static uint32_t pixels[1600*1400];
int main(void){
    assert(form_init(&f));
    int scales[]={4,5,7,8};
    for(int i=0;i<4;i++){
        int u=scales[i];
        assert(form_layout(&f,78*u,135*u,u));
        assert(f.frame[0].x+f.frame[0].w<f.buttons[0].bounds.x);
        AuiSurface s={pixels,f.width,f.height,1600};
        form_draw(&f,&s,&(FormPainter){.label=noop});
    }
    assert(touch(f.buttons[2].bounds)==0 && !f.busy && strstr(f.status,"请选择有效"));
    assert(touch(f.frame[1])==FORM_EDIT_OUTPUT && f.focus==2);
#ifdef AUI_USE_MENU
    AuiChange pre={"ni hao",f.path[1].ime.revision,2,AUI_TX_PREEDIT,0,0,0,6};
    assert(form_edit(f.path+1,(AuiFieldEvent){.kind=AUI_FIELD_CHANGE,.change=&pre},NULL)==1);
    assert(touch(f.buttons[0].bounds)==0 && f.menu.choice.open);
    assert(!f.path[1].ime.length && !f.path[1].field.focused);
    assert(!form_layout(&f,90,120,8) && !f.menu.choice.open && !f.focus);
    assert(!form_tap(&f,30,25) && !f.focus);
    assert(form_layout(&f,270,580,5) && f.unit==5);
    form_focus(&f,2);f.menu.choice.selected=2;
    assert(!touch(f.buttons[0].bounds) && f.menu.choice.highlight==0);
    form_menu(&f,AUI_CANCEL,0,0);assert(f.focus==2 && !f.menu.choice.open);
    for(int i=0;i<2;i++){
        assert(!touch(f.buttons[i].bounds));
        assert(f.menu.choice.open);
        AuiRect r=f.menu.rect;
        r.y+=f.spec.row_height;r.h=f.spec.row_height;
        assert(!touch(r) && !f.menu.choice.open && strstr(f.path[i].path,"示例"));
    }
#else
    assert(touch(f.buttons[0].bounds)==FORM_PICK_SOURCE);
#endif
    assert(form_replace(&f,1,"/目录/材料"));
    assert(form_replace(&f,2,"/输出/茶"));
#ifdef AUI_USE_HISTORY
    assert(form_replace(&f,2,"/输出/新目录"));
    AuiFieldEvent z={.kind=AUI_FIELD_KEY,.key='z',.modifiers=AUI_FIELD_SHORTCUT};
    assert(form_edit(f.path+1,z,NULL)==AUI_FIELD_CHANGED && !strcmp(f.path[1].path,"/输出/茶"));
#endif
    assert(form_tap(&f,f.buttons[2].bounds.x+4,f.buttons[2].bounds.y+4)==FORM_START);
    assert(f.busy && !form_replace(&f,2,"error"));
    for(int i=0;i<500;i++)form_update(&f,i,"批量追加",0);
    form_scroll(&f,0);
#ifdef AUI_USE_VIRTUALLIST
    assert(f.rows==FORM_ROWS && f.list.last==f.rows && f.list.follow);
    form_scroll(&f,-200);
    uint64_t anchor=f.list.anchor_id;
    form_update(&f,500,"新增一条",0);form_scroll(&f,0);
    assert(f.list.anchor_id==anchor && !f.list.follow);
#endif
    form_update(&f,0,"操作失败",1);assert(!f.busy && form_begin(&f));
    form_update(&f,1000,"完成",1);assert(!f.busy && f.progress==1000);
    printf("shared form %zu bytes, pointer, touch, paths, scaling, retry PASS\n",sizeof f);
}

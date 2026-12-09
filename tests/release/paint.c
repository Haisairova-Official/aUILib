/* Instrument only this test executable. Replay the *same model* into
 * independent storage with a forced full repaint, before submitting to
 * Wayland. No second callback, protocol commit or application event. */
#include "aui_frame.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int replay;
static AuiSurface reference;
static int verify(void *window,void *data,const AuiSurface *actual,const AuiRect *box);

/* The production render function owns d, s and repair. Intercept the three
 * protocol boundaries here so these checks cost no bytes in either build. */
#define aui_window_begin(w,out) (replay?(*(out)=reference,1):aui_window_begin(w,out))
#define aui_window_frame(w,rect) (replay?1:aui_window_frame(w,rect))
#define aui_window_present(w) (replay?1:verify((w),d,&s,&repair))
#include "../../examples/form/linux.c"
#undef aui_window_present
#undef aui_window_frame
#undef aui_window_begin

static int verify(void *window,void *data,const AuiSurface *actual,const AuiRect *box){
    static Desktop mirror;
    Desktop *live=data;
    mirror=*live;
    mirror.sync=mirror.trace=mirror.frame_pending=0;
    mirror.dirty=1;
    for(int i=0;i<2;i++){
        PathField *p=mirror.form.path+i;
        p->doc.text=p->path;
        p->ime.preedit=p->mark;
        p->field.edit=&p->doc;
        p->field.composition=&p->ime;
    }
    reference=*actual;
    assert(actual->stride==actual->width);
    size_t size=(size_t)actual->stride*actual->height*sizeof(*actual->pixels);
    reference.pixels=malloc(size);
    assert(reference.pixels);
    memset(reference.pixels,0xa5,size);
    replay=1;
    int rc=render(&mirror);
    replay=0;
    assert(rc==1);
    if(memcmp(actual->pixels,reference.pixels,size)){
        for(size_t i=0;i<size/4;i++){
            if(actual->pixels[i]==reference.pixels[i])continue;
            fprintf(stderr,"Mismatch (%zu,%zu): got %08x, expected %08x\n",
                    i%actual->width,i/actual->width,actual->pixels[i],reference.pixels[i]);
            exit(2);
        }
    }
    free(reference.pixels);
    int slot=aui_window_slot(window);
    assert(slot==0 || slot==1);
    printf("EXACT slot=%d scale=%d pixels=%zu repair=%d pos=%d\n",slot,
           aui_window_scale(window),size/4,box->w*box->h,live->form.scroll.pos);
    return aui_window_present(window);
}

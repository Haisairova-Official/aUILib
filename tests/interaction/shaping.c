/* An independent host supplies real shaped clusters; libaui stays freestanding. */
#include "aui_transaction.h"
#include "aui_geometry.h"
#include <assert.h>
#include <pango/pangocairo.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static int visual(const void *a,const void *b) {
    const AuiTextCell *u=a, *v=b;
    if (u->bounds.y!=v->bounds.y) return u->bounds.y-v->bounds.y;
    return u->bounds.x-v->bounds.x;
}
int main(void) {
    const char text[]="中é👨‍👩‍👧‍👦 ABC مرحبا!";
    const int bytes=(int)strlen(text);
    PangoFontMap *fm=pango_cairo_font_map_get_default();
    PangoContext *c=pango_font_map_create_context(fm);
    PangoLayout *p=pango_layout_new(c);
    PangoFontDescription *font=pango_font_description_from_string("Sans 24");
    pango_layout_set_font_description(p,font);
    pango_font_description_free(font);
    pango_layout_set_text(p,text,bytes);
    int count=0,n=0,breaks[128];
    const PangoLogAttr *attrs=pango_layout_get_log_attrs_readonly(p,&count);
    assert(count>1 && count<=128);
    for (int i=0;i<count;i++)
        if(attrs[i].is_cursor_position)breaks[n++]=(int)(g_utf8_offset_to_pointer(text,i)-text);
    assert(n>=6 && breaks[0]==0 && breaks[1]==3 && breaks[2]==6 && breaks[3]==31);
    AuiTextMap map={text,breaks,n,bytes};
    AuiTextCell cells[128];
    int rtl=0;
    for(int i=0;i<n-1;i++){
        int byte=aui_text_index(&map,i,AUI_INDEX_GRAPHEME,AUI_INDEX_UTF8);
        assert(byte==breaks[i]);
        int units=aui_text_index(&map,byte,AUI_INDEX_UTF8,AUI_INDEX_UTF16);
        assert(aui_text_index(&map,units,AUI_INDEX_UTF16,AUI_INDEX_UTF8)==byte);
        PangoRectangle r;
        pango_layout_index_to_pos(p,byte,&r);
        int left=PANGO_PIXELS(r.x),right=PANGO_PIXELS(r.x+r.width);
        int reverse=right<left;
        rtl+=reverse;
        cells[i]=(AuiTextCell){breaks[i+reverse],breaks[i+1-reverse],
            {MIN(left,right),PANGO_PIXELS(r.y),abs(right-left),PANGO_PIXELS(r.height)}};
    }
    assert(rtl>0 && rtl<n-1);
    qsort(cells,n-1,sizeof(cells[0]),visual);
    assert(aui_text_index(&map,4,AUI_INDEX_UTF8,AUI_INDEX_GRAPHEME)==-1);
    assert(aui_text_index(&map,10,AUI_INDEX_UTF8,AUI_INDEX_GRAPHEME)==-1);
    AuiRect r[128];
    AuiGeometry q={AUI_GEOM_MEASURE,0,0,1,r};
    assert(aui_text_geometry(cells,n-1,&q)==1 && r[0].w>0 && r[0].h>0);
    for(int i=0;i<n-1;i++){
        q=(AuiGeometry){AUI_GEOM_CARET,breaks[i],0,1,r};
        assert(aui_text_geometry(cells,n-1,&q)==1);
        assert(r[0].w==1 && r[0].h>0);
        if(cells[i].bounds.w<4)continue;
        int x=cells[i].bounds.x+1,y=cells[i].bounds.y+cells[i].bounds.h/2;
        q=(AuiGeometry){AUI_GEOM_HIT,x,y,0,NULL};
        assert(aui_text_geometry(cells,n-1,&q)==cells[i].left);
        q.first=x+cells[i].bounds.w-2;
        assert(aui_text_geometry(cells,n-1,&q)==cells[i].right);
    }
    q=(AuiGeometry){AUI_GEOM_SELECTION,31,3,128,r};
    assert(aui_text_geometry(cells,n-1,&q)==2);
    g_object_unref(p);
    g_object_unref(c);
    printf("Pango oracle: %d visual clusters, %d RTL, UTF-16 and glyph-edge round trips OK\n",n-1,rtl);
}

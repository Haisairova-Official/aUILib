#include "aui_geometry.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static const AuiTextCell cells[] = {
    {0,3, {0,0,14,16}}, {7,5, {14,0,8,16}}, {5,3, {22,0,9,16}},
    {7,10,{0,16,8,16}}, {10,35,{8,16,25,16}}, {35,35,{0,32,0,18}}
};
static int query(int kind, int a, int b, AuiRect *out, int capacity) {
    AuiGeometry q = {kind,a,b,capacity,out};
    return aui_text_geometry(cells,6,&q);
}
static int eq(AuiRect r, int x, int y, int w, int h) {
    return r.x==x && r.y==y && r.w==w && r.h==h;
}
int main(void) {
    AuiRect r[6] = {{0}};
    assert(query(AUI_GEOM_MEASURE,0,0,r,1)==1 && eq(r[0],0,0,33,50));
    assert(query(AUI_GEOM_HIT,3,0,NULL,0)==0);
    assert(query(AUI_GEOM_HIT,13,15,NULL,0)==3);
    assert(query(AUI_GEOM_HIT,14,15,NULL,0)==7);
    assert(query(AUI_GEOM_HIT,15,15,NULL,0)==7);
    assert(query(AUI_GEOM_HIT,19,15,NULL,0)==5);
    assert(query(AUI_GEOM_HIT,30,15,NULL,0)==3);
    assert(query(AUI_GEOM_HIT,INT_MIN,16,NULL,0)==7);
    assert(query(AUI_GEOM_HIT,INT_MAX,16,NULL,0)==35);
    assert(query(AUI_GEOM_HIT,INT_MAX,50,NULL,0)==-1);
    assert(query(AUI_GEOM_HIT,INT_MIN,32,NULL,0)==35);
    assert(query(AUI_GEOM_CARET,3,0,r,1)==1 && eq(r[0],14,0,1,16));
    assert(query(AUI_GEOM_CARET,3,1,r,1)==1 && eq(r[0],31,0,1,16));
    assert(query(AUI_GEOM_CARET,7,1,r,1)==1 && eq(r[0],0,16,1,16));
    assert(query(AUI_GEOM_CARET,11,0,r,1)==-1);
    assert(query(AUI_GEOM_SELECTION,5,0,r,1)==2 && eq(r[0],0,0,14,16));
    assert(eq(r[1],0,0,0,0));
    assert(query(AUI_GEOM_SELECTION,0,5,r,6)==2 && eq(r[1],22,0,9,16));
    assert(query(AUI_GEOM_SELECTION,0,35,NULL,0)==5);
    assert(query(AUI_GEOM_SELECTION,5,5,NULL,0)==0);
    assert(query(AUI_GEOM_SELECTION,3,35,NULL,1)==-1);
    assert(query(99,0,0,r,5)==-1);
    assert(aui_text_geometry(NULL,0,NULL)==-1);

    AuiSemantic p = {.id=12,.parent=1,.role=AUI_ROLE_FIELD,.flags=AUI_SEM_FOCUSED,
                     .name="口令",.value="secret",.action=84,.caret=6,.anchor=2,.level=5};
    AuiSemantic s;
    assert(aui_semantic_snapshot(&p,&s) && !memcmp(&p,&s,sizeof p));
    p.flags |= AUI_SEM_PROTECTED;
    assert(aui_semantic_snapshot(&p,&s) && p.value && !s.value);
    assert(s.name==p.name && s.flags==p.flags && s.action==84);
    assert(s.caret==-1 && s.anchor==-1 && !s.level);
    assert(aui_semantic_snapshot(&p,&p) && !memcmp(&p,&s,sizeof p));
    s.id=0;
    assert(!aui_semantic_snapshot(&s,&p) && !aui_semantic_snapshot(NULL,&s));
    puts("geometry: bidi, wrap, empty line, selection clipping, hit edges and password redaction OK");
}

/* Procedural demo artwork. Cached by the host and never linked into aui. */
#ifndef LANDSCAPE_H
#define LANDSCAPE_H
#include <math.h>
#include <stdint.h>
#include "demo.h"

typedef struct {
    const char *name;
    uint32_t sky, horizon, glow, sun, ridge[6], tree;
} Scene;
static const Scene scenes[] = {
    {"Alpenglow",0x7886cb,0xffcbae,0xffbe8d,0xfff2ce,
        {0xda92a0,0xb77692,0x895e8a,0x514674,0x302e59,0x191d3a},0x12182f},
    {"Blue hour",0x111d47,0x6cbfd4,0xbae6e2,0xf4fff9,
        {0x568eae,0x41719a,0x2c557f,0x264064,0x172e51,0x101c38},0x09132c},
    {"Golden vale",0x69b1bc,0xffe4a1,0xffcf82,0xfff9d6,
        {0xdba56f,0xbc7853,0x946553,0x545754,0x2c4147,0x192e36},0x0e242d}
};

static int clampi(int x,int a,int b) { return x<a?a:(x>b?b:x); }
static float unit(float x) { return x<0?0:(x>1?1:x); }
static uint32_t mix(uint32_t a,uint32_t b,float k) {
    int m=(int)(unit(k)*256.0f), n=256-m;
    uint32_t rb=((a&0xff00ff)*n+(b&0xff00ff)*m)>>8;
    uint32_t g=((a&0xff00)*n+(b&0xff00)*m)>>8;
    return 0xff000000|(rb&0xff00ff)|(g&0xff00);
}
static uint32_t hash32(uint32_t x) {
    x ^= x>>16; x *= 0x7feb352du; x ^= x>>15; x *= 0x846ca68bu;
    return x^(x>>16);
}
static float noise1(int x, int cell, uint32_t seed) {
    int n=x/cell;
    float k=(x%cell)/(float)cell;
    float a=(hash32(n+seed)&65535)/32768.f-1.f;
    float b=(hash32(n+1+seed)&65535)/32768.f-1.f;
    return a+(b-a)*k;
}

static void pine(uint32_t *p,int x,int y,int h,uint32_t color,uint32_t seed) {
    for(int j=0;j<h && j+y<DEMO_HEIGHT;j++) {
        if(j+y<0) continue;
        int v=(int)(j*(0.19f+0.055f*sinf(j*.48f+seed%11))+.6f);
        int left=(int)(v*(.50f+(hash32(seed+j)&255)/400.f));
        int right=(int)(v*(.50f+(hash32(seed+777+j)&255)/400.f));
        if(j>h*9/10) left=right=h/50;
        for(int i=clampi(x-left,0,DEMO_WIDTH); i<=x+right && i<DEMO_WIDTH;i++)
            p[(y+j)*DEMO_WIDTH+i]=color|0xff000000;
    }
}
static void landscape(uint32_t *p,int id) {
    const Scene *s=&scenes[id];
    enum { W=DEMO_WIDTH,H=DEMO_HEIGHT };
    int cx=id==1?252:264, cy=id==1?144:180, r=id==1?32:48;
    for(int y=0;y<H;y++) for(int x=0;x<W;x++) {
        float dx=x-cx,dy=y-cy,d=sqrtf(dx*dx+dy*dy);
        uint32_t col=mix(s->sky,s->horizon,(float)y/272);
        col=mix(col,s->glow,0.58f*expf(-d*d/34000.f));
        if(id==1 && y<174 && hash32(y*W+x)%919==0)
            col=mix(col,0xffffff,(180-y)/218.f);
        col=mix(col,s->sun,r+0.5f-d);
        p[y*W+x]=col;
    }
    /* Long silhouette lines plus progressively finer, seeded detail. */
    const int skyline[6][12]={
        {212,186,232,248,219,176,208,147,199,144,208,188},
        {236,263,240,276,247,231,179,210,232,201,166,228},
        {230,266,305,290,276,301,277,257,217,272,286,238},
        {296,308,341,363,324,298,328,335,289,305,250,276},
        {304,359,378,404,393,356,365,339,323,359,321,292},
        {382,413,429,460,441,409,388,412,377,368,355,397}
    };
    for(int layer=0;layer<6;layer++) {
        int edge[W];
        uint32_t seed=81+id*995+layer*791;
        for(int x=0;x<W;x++) {
            int n=x/80;
            float t=(x%80)/80.f;
            float y=skyline[layer][n]*(1-t)+skyline[layer][n+1]*t;
            if(id) y+=19*sinf(x*.014f+layer*1.7f+id);
            float rough=layer<3?1.f:.52f;
            y+=rough*(noise1(x,41,seed)*13 + noise1(x,19,seed+33)*8
                + noise1(x,7,seed+77)*4 + noise1(x,3,seed+101)*2+noise1(x,1,seed+143));
            edge[x]=(int)y;
            float sunward=unit(1-fabsf((float)(x-cx))/280);
            for(int row=(int)y;row<H;row++) {
                float k=unit((row-y)/145);
                uint32_t color=mix(s->ridge[layer],s->horizon,k*(layer<3?.37f:.14f));
                color=mix(color,s->glow,sunward*(layer<3?.22f:.06f));
                p[row*W+x]=mix(p[row*W+x],color,row+1-y);
            }
        }
        if(layer>=3) {
            int scale=layer==3?10:layer==4?24:54;
            for(int x=0;x<W;x+=1+(int)(hash32(x+seed)%(scale/6+1))) {
                int h=3+(int)(hash32(x+seed+280)%scale);
                pine(p,x,edge[x]-h*3/4,h,s->ridge[layer],x+seed);
            }
        }
    }
    for(int x=0;x<W;x+=4+(int)(hash32(99+x)%13)) {
        int y=(int)(457+49*sinf(x*.006f)+noise1(x,71,41)*19);
        int h=24+(int)(hash32(x+76)%90);
        for(int k=0;k<17 && k+x<W;k++)
            for(int row=y;row<H;row++) p[row*W+x+k]=0xff000000|s->tree;
        pine(p,x,y-h*3/4,h,s->tree,17+x);
    }
    for(int y=0;y<H;y++) for(int x=0;x<W;x++) {
        int i=y*W+x;
        float grain=((int)(hash32(i)&255)-128)/9700.f;
        uint32_t c=mix(p[i],0x0b1028,.56f*unit((y-380)/180.f));
        p[i]=mix(c,grain>0?0xffffff:0, fabsf(grain));
    }
}
#endif

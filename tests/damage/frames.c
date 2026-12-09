/* Compare two independently reused backing stores with a full render. */
#include "aui_damage.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiDamage) == 40, "damage ABI");
static unsigned seed = 0x94f1257;
static unsigned next(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static void edges(void) {
    AuiDamage state = {0};
    AuiRect r = {1,2,3,4};
    assert(aui_damage(&state, 0, 16384, 1, &r, &r) == 1);
    assert(!r.x && !r.y && r.w == 16384 && r.h == 1);
    AuiDamage before = state;
    AuiRect sentinel = r;
    assert(aui_damage(NULL, 0, 10, 10, NULL, &r) == -1);
    assert(aui_damage(&state, 0, 10, 10, NULL, NULL) == -1);
    assert(aui_damage(&state, 2, 10, 10, NULL, &r) == -1);
    assert(aui_damage(&state, -1, 10, 10, NULL, &r) == -1);
    assert(aui_damage(&state, 0, INT_MIN, 10, NULL, &r) == -1);
    assert(aui_damage(&state, 0, 10, 0, NULL, &r) == -1);
    assert(aui_damage(&state, 1, 16385, 10, NULL, &r) == -1);
    assert(aui_damage(&state, 1, 10, INT_MAX, NULL, &r) == -1);
    assert(!memcmp(&r, &sentinel, sizeof r) && !memcmp(&before, &state, sizeof state));
    r = (AuiRect){16383,0,INT_MAX,INT_MAX};
    assert(aui_damage(&state, 0, 16384, 1, &r, &r) == 1);
    assert(r.x == 16383 && r.y == 0 && r.w == 1 && r.h == 1);
    r = (AuiRect){INT_MIN,0,INT_MAX,INT_MAX};
    assert(!aui_damage(&state, 0, 16384, 1, &r, &r));
    assert(!r.x && !r.y && !r.w && !r.h);
    assert(aui_damage(&state, 1, 16384, 1, &r, &r) == 1 && r.w == 16384);
    assert(aui_damage(&state, 1, 1, 1, &r, &r) == 1 && r.w == 1);
    r = (AuiRect){0};
    assert(!aui_damage(&state, 1, 1, 1, &r, &r));
    assert(aui_damage(&state, 0, 1, 1, &r, &r) == 1 && r.w == 1);
}

/* Reference oracle keeps the entire trace and looks back to the last draw
 * of this exact slot. It has no per-buffer union or empty sentinel. */
static int minimum(int x, int y) { return x < y ? x : y; }
static int maximum(int x, int y) { return x > y ? x : y; }
static int endpoint(int x, int extent, int bound) {
    int64_t end = (int64_t)x + extent;
    return end < 0 ? 0 : end > bound ? bound : (int)end;
}
static AuiRect clip(AuiRect r, int w, int h) {
    int x = maximum(0,r.x), y = maximum(0,r.y);
    int right = endpoint(r.x,r.w,w), bottom = endpoint(r.y,r.h,h);
    if (right <= x || bottom <= y) return (AuiRect){0};
    return (AuiRect){x,y,right-x,bottom-y};
}
static int coord(int range) {
    switch (next() & 15) {
    case 0: return INT_MAX;
    case 1: return INT_MIN;
    case 2: return 0;
    default: return (int)(next() % (2*range)) - range/2;
    }
}

static void random_trace(void) {
    enum { STEPS = 100000 };
    static AuiRect trace[STEPS];
    AuiDamage state = {0};
    int w = 0, h = 0, start[2] = {0};
    for (int i = 0; i < STEPS; ++i) {
        int slot = (i % 401 < 50) ? 0 : (int)(next() & 1);
        int resize = i % 997 == 0;
        if (resize) {
            w = 1 + next()%16384;
            h = 1 + next()%16384;
        }
        int restore = next() % 229 == 0;
        AuiRect r = {coord(w), coord(h), coord(w), coord(h)};
        if (resize || restore) {
            trace[i] = (AuiRect){0,0,w,h};
            start[0] = start[1] = i;
        } else trace[i] = clip(r,w,h);
        int left = w, top = h, right = 0, bottom = 0;
        for (int j = start[slot]; j <= i; ++j) {
            AuiRect q = trace[j];
            if (!q.w) continue;
            left = minimum(left,q.x);
            top = minimum(top,q.y);
            right = maximum(right,q.x+q.w);
            bottom = maximum(bottom,q.y+q.h);
        }
        start[slot] = i+1;
        AuiRect expected = {0};
        if (right) expected = (AuiRect){left,top,right-left,bottom-top};
        assert(aui_damage(&state,slot,w,h,restore ? NULL : &r,&r) == (right != 0));
        assert(!memcmp(&expected,&r,sizeof r));
    }
}

enum { STRIDE = 323, HEIGHT = 192 };
typedef unsigned Image[HEIGHT+1][STRIDE];
static Image back[2], full;

/* The scrolling viewport changes every frame, the frame and background
 * only change on restore or resize. No pixels are copied from the reference. */
static void paint(Image image, AuiRect repair, AuiRect view, int frame, unsigned theme) {
    for (int y = repair.y; y < repair.y + repair.h; ++y)
        for (int x = repair.x; x < repair.x + repair.w; ++x) {
            unsigned color = theme ^ (unsigned)(x*97 + y*17);
            if (x >= view.x && x < view.x+view.w && y >= view.y && y < view.y+view.h) {
                unsigned row = (unsigned)(y + 3*frame);
                color = (row % 11 < 8 ? 0x536488u : 0x102945u) ^ (x*13u + row*113u);
            }
            image[y][x] = 0xff000000u | color;
        }
}

static void scroll(int frames) {
    AuiDamage state = {0};
    unsigned total = 0, redrawn = 0, theme = 0x304061;
    const int reuse[] = {0,1,1,1,0,0,1,0,1,1,0};
    for (int i = 0; i < frames; ++i) {
        int slot = frames == 60 ? i%2 : reuse[i%11];
        int scale = 4 + i*5/frames;
        int w = 40*scale, h = 24*scale;
        AuiRect view = {4*scale,7*scale,32*scale,10*scale};
        int restore = i % (frames/5) == frames/10;
        if (restore || i % (frames/5) == 0) {
            /* Invalidate both stores while dimensions can remain unchanged. */
            memset(back, 0x51, sizeof back);
            memset(full, 0x51, sizeof full);
            theme ^= 0x173582;
        }
        AuiRect r;
        assert(aui_damage(&state,slot,w,h,restore ? NULL : &view,&r) == 1);
        assert(r.x >= 0 && r.y >= 0 && r.w > 0 && r.h > 0 &&
               r.x+r.w <= w && r.y+r.h <= h);
        paint(full,(AuiRect){0,0,w,h},view,i,theme);
        paint(back[slot],r,view,i,theme);
        /* Include pitch padding, the unused rows and the extra guard row. */
        assert(!memcmp(back[slot],full,sizeof full));
        total += w*h;
        redrawn += r.w*r.h;
    }
    assert(redrawn < total);
    printf("%d frames: %u / %u pixels repaired, byte-identical\n", frames, redrawn, total);
}

/* Widely separated updates can accumulate for a long time before a slot is
 * writable. Compute each pixel from the current tile model in both paths. */
static unsigned tiles[8][16];
static void draw_tiles(Image image, AuiRect area) {
    for (int y = area.y; y < area.y+area.h; ++y)
        for (int x = area.x; x < area.x+area.w; ++x)
            image[y][x] = tiles[y/8][x/8] ^ (unsigned)(x*89+y);
}

static void scatter(void) {
    AuiDamage state = {0};
    memset(back, 0, sizeof back);
    memset(full, 0, sizeof full);
    for (int i = 0; i < 2048; ++i) {
        int slot = i%91 < 37 ? 0 : (int)(next() & 1);
        int x = next()%16, y = next()%8;
        AuiRect r = {0};
        if (i%7) {
            tiles[y][x] = next();
            r = (AuiRect){8*x,8*y,8,8};
        }
        int status = aui_damage(&state,slot,128,64,&r,&r);
        assert(status >= 0);
        if (status) draw_tiles(back[slot],r);
        draw_tiles(full,(AuiRect){0,0,128,64});
        for (int row = 0; row < 64; ++row)
            assert(!memcmp(back[slot][row],full[row],sizeof full[row]));
    }
    puts("2048 sparse tile updates: byte-identical");
}

int main(void) {
    edges();
    random_trace();
    scroll(60);
    scroll(240);
    scatter();
    puts("damage: boundaries and 100000 random frames PASS");
    return 0;
}

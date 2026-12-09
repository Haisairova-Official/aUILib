#include "aui_virtual.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static unsigned rng = 31;
static unsigned next(void) { return rng = rng * 1103515245u + 12345u; }

/* Independent reference walks back from overflow to the previous break. */
static int wrap(AuiTextCell *cells, int n, const int *breaks, AuiSoftWrap box) {
    int line = 0;
    for (int start = 0, end; start < n; start = end, ++line) {
        int x = 0;
        for (end = start; end < n;) {
            int w = cells[end].bounds.w;
            if (x+w > box.width) {
                if (end == start) ++end;
                else if (breaks) {
                    int at = end;
                    while (at > start && !breaks[at-1]) --at;
                    if (at != start) end = at;
                }
                break;
            }
            ++end;
            x += w;
            if (breaks && breaks[end-1] == AUI_WRAP_FORCE) break;
        }
        x = 0;
        for (int i = start; i < end; ++i) {
            int w = cells[i].bounds.w;
            cells[i].bounds = (AuiRect){x, line*box.line_height, w, box.line_height};
            x += w;
        }
    }
    return line;
}
static void explicit_cases(void) {
    /* Chinese cell, emoji, two reversed RTL edges, blank trailing line. */
    AuiTextCell cells[] = {{0,3,{0,0,9,1}}, {3,7,{0,0,11,1}}, {11,9,{0,0,7,1}},
                           {9,7,{0,0,7,1}}, {12,12,{0,0,0,1}}};
    int breaks[] = {AUI_WRAP_ALLOW,0,0,AUI_WRAP_FORCE,0};
    AuiSoftWrap box = {25, 17};
    assert(aui_soft_wrap(cells, 5, breaks, &box) == 3);
    assert(cells[1].bounds.x == 0 && cells[1].bounds.y == 17);
    assert(cells[2].bounds.x == 11 && cells[2].left == 11 && cells[2].right == 9);
    assert(cells[3].bounds.x == 18 && cells[4].bounds.y == 34);
    box.width = 8;
    assert(aui_soft_wrap(cells, 5, breaks, &box) == 5);
    assert(cells[1].bounds.w == 11 && cells[1].bounds.y == 17);
    box.width = 34;
    assert(aui_soft_wrap(cells, 5, NULL, &box) == 1);
    assert(cells[4].bounds.x == 34 && cells[4].bounds.y == 0);
    assert(aui_soft_wrap(NULL, 0, NULL, &box) == 0);
    AuiTextCell saved[5];
    memcpy(saved, cells, sizeof(saved));
    breaks[4] = 3;
    box.width = 10;
    assert(aui_soft_wrap(cells, 5, breaks, &box) == -1);
    assert(aui_soft_wrap(cells, INT_MAX, NULL, &box) == -1);
    assert(aui_soft_wrap(cells, -1, NULL, &box) == -1);
    assert(aui_soft_wrap(NULL, 1, NULL, &box) == -1);
    assert(aui_soft_wrap(cells, 1, NULL, NULL) == -1);
    assert(!memcmp(saved, cells, sizeof(saved)));
    cells[4].bounds.w = -1;
    assert(aui_soft_wrap(cells, 5, NULL, &box) == -1);
    assert(!memcmp(saved, cells, 4*sizeof(*cells)));
    box.width = 0;
    assert(aui_soft_wrap(cells, 1, NULL, &box) == -1);
}
int main(void) {
    explicit_cases();
    unsigned checksum = 0;
    for (int t = 0; t < 10000; ++t) {
        AuiTextCell got[64], want[64];
        int flags[64], n = (int)(next()%64) + 1;
        AuiSoftWrap box = {(int)(next()%67)+1, (int)(next()%48)+1};
        for (int i = 0; i < n; ++i) {
            int w = (int)(next()%25);
            got[i] = (AuiTextCell){3*i, 3*i+3, {123, 321, w, 11}};
            unsigned r = next()%11;
            flags[i] = r < 6 ? 0 : (r < 10 ? 1 : 2);
        }
        memcpy(want, got, n*sizeof(*got));
        int *opportunities = t%3 ? flags : NULL;
        int lines = wrap(want, n, opportunities, box);
        assert(aui_soft_wrap(got, n, opportunities, &box) == lines);
        assert(!memcmp(want, got, n*sizeof(*got)));
        checksum = checksum * 33u + (unsigned)lines;
    }
    printf("softWrap: 10000 shaped-cell layouts, hard breaks, RTL, UTF-8 and rollback OK %u\n", checksum);
    return 0;
}

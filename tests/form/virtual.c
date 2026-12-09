/* The log owns row data. Only its stable IDs are visible to the library. */
#include "aui_virtual.h"
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(AuiVirtualList) == 48 && offsetof(AuiVirtualList, first_y) == 40,
               "virtual state ABI");
_Static_assert(sizeof(AuiVirtualSource) == 32 && offsetof(AuiVirtualSource, count) == 16,
               "virtual source ABI");

static uint64_t indexed[100000], requested;
static unsigned rnd = 731;
static unsigned random32(void) { return rnd = 1664525u * rnd + 1013904223u; }
static void range(const AuiVirtualList *s, const AuiVirtualSource *m, int n, int64_t scroll) {
    int64_t end = (scroll + m->height + m->row_height - 1) / m->row_height;
    int first = (int)(scroll / m->row_height);
    int last = end > m->count ? m->count : (int)end;
    assert(s->visible_first == first && s->visible_last == last);
    assert(s->first == (first > 2 ? first-2 : 0));
    assert(s->last == (last > m->count-2 ? m->count : last+2));
    assert(s->first_y == (int64_t)s->first*m->row_height - scroll);
    assert(n == s->last - s->first && n <= last - first + 4);
    assert(s->offset == scroll % m->row_height);
    assert(s->follow == (scroll + m->height >= (int64_t)m->count*m->row_height));
    if (m->count)
        assert(s->anchor_id == (m->ids ? m->ids[first] : m->first_id + first));
    else assert(!s->anchor_id);
    /* The rendering client asks the data owner for exactly this range. */
    for (int i = s->first; i < s->last; i++) {
        assert(i >= first - 2 && i < (int64_t)last + 2 && i >= 0 && i < m->count);
        ++requested;
    }
}

static void log_scenario(void) {
    AuiVirtualList v = {.follow=1, .selected_id=99994};
    AuiVirtualSource m = {NULL, 1, 100000, 20, 105, 0};
    int n = aui_virtual_list(&v, &m);
    range(&v, &m, n, 2000000-105);
    assert(n == 8 && requested == 8 && v.selected_index == 99993);
    m.count += 3000;             /* append in one batch at the tail */
    range(&v, &m, aui_virtual_list(&v, &m), 2060000-105);
    m.delta = -220000;           /* scroll up to read */
    range(&v, &m, aui_virtual_list(&v, &m), 1840000-105);
    assert(!v.follow);
    uint64_t anchor = v.anchor_id;
    m.delta = 0;
    m.count += 4000;
    range(&v, &m, aui_virtual_list(&v, &m), 1840000-105);
    assert(v.anchor_id == anchor);
    m.first_id += 500;           /* trim the head without moving the visible line */
    m.count -= 500;
    range(&v, &m, aui_virtual_list(&v, &m), 1830000-105);
    assert(v.anchor_id == anchor && v.selected_index == 99493);
    m.first_id = 100000;         /* both the anchor and selection were deleted */
    m.count = 7001;
    range(&v, &m, aui_virtual_list(&v, &m), 15);
    assert(v.anchor_id == m.first_id && !v.selected_id && v.selected_index == -1);
    m.delta = INT_MIN;
    range(&v, &m, aui_virtual_list(&v, &m), 0);
    m.delta = INT_MAX;
    range(&v, &m, aui_virtual_list(&v, &m), (int64_t)m.count*20-105);
    m.delta = 0;
    m.count = 0;
    range(&v, &m, aui_virtual_list(&v, &m), 0);
    assert(v.follow && !v.anchor_id && v.selected_index == -1);
}
static void arbitrary_ids(void) {
    /* Crossing 2^63 catches signed comparisons. No mutable row index is
     * retained across insertions or deletion of the current anchor. */
    const uint64_t base = (UINT64_C(1)<<63) - 179831;
    for (unsigned i = 0; i < 100000; i++) indexed[i] = base + i*7;
    AuiVirtualSource m = {indexed, 0, 100000, 19, 123, 0};
    for (int i = 0; i < 20000; ++i) {
        int a = (int)(random32()%99999), b = (int)(random32()%100000);
        int deleted = (int)(random32()>>31);
        int stale = (int)(random32()>>31);
        AuiVirtualList v = {.anchor_id=indexed[a]+deleted, .selected_id=indexed[b]+stale,
                            .offset=(int)(random32()%26)-4};
        m.delta = (int)(random32()%1000001) - 500000;
        int off = v.offset < 0 ? 0 : (v.offset >= 19 ? 18 : v.offset);
        int64_t limit = 100000*19 - 123;
        int64_t pos = (a+deleted)*19 + off;
        if (pos > limit) pos = limit;
        pos += m.delta;
        if (pos < 0) pos = 0;
        if (pos > limit) pos = limit;
        range(&v, &m, aui_virtual_list(&v, &m), pos);
        assert(v.selected_index == (stale ? -1 : b));
        assert(v.selected_id == (stale ? 0 : indexed[b]));
    }
}
static void boundaries(void) {
    AuiVirtualSource m = {NULL, UINT64_MAX-INT_MAX+1, INT_MAX, 16384, 1, 0};
    AuiVirtualList v = {.anchor_id=UINT64_MAX, .selected_id=UINT64_MAX, .offset=INT_MAX};
    range(&v, &m, aui_virtual_list(&v, &m), (int64_t)INT_MAX*16384 - 1);
    assert(v.selected_index == INT_MAX-1 && v.anchor_id == UINT64_MAX);
    AuiVirtualList saved = v;
    assert(aui_virtual_list(NULL, &m) == -1 && aui_virtual_list(&v, NULL) == -1);
    m.first_id++;                 /* dense IDs would wrap through zero */
    assert(aui_virtual_list(&v, &m) == -1);
    m.first_id = 0;
    assert(aui_virtual_list(&v, &m) == -1);
    m.first_id = 42;
    m.height = -1;
    assert(aui_virtual_list(&v, &m) == -1);
    m.height = 17;
    m.row_height = 16385;
    assert(aui_virtual_list(&v, &m) == -1);
    m.row_height = 1;
    m.count = -1;
    assert(aui_virtual_list(&v, &m) == -1);
    assert(!memcmp(&v, &saved, sizeof(v)));
}
int main(void) {
    log_scenario();
    arbitrary_ids();
    boundaries();
    printf("virtualList: 100000 rows, 20000 indexed scrolls, %llu bounded reads, INT_MAX OK\n",
           (unsigned long long)requested);
    return 0;
}

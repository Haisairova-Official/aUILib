/* Test client only. Exercise the public ABI directly or via the target loader. */
#include "aui_widgets.h"
#include <stddef.h>
#include <stdio.h>
#ifdef LOAD_DYNAMIC
#include <dlfcn.h>
#endif

_Static_assert(sizeof(void *) == 8 && sizeof(int) == 4, "integer model");
_Static_assert(sizeof(AuiEdit) == 32 && offsetof(AuiEdit, offset) == 24, "editor ABI");
typedef int (*Step)(int *, int, int, int);

static int one(Step step, int old, int lo, int hi, int delta) {
    struct { unsigned before; int value; unsigned after; } box = {0x1234ff00, old, 0x5678aa55};
    int changed = step(&box.value, lo, hi, delta);
    int64_t expected = (int64_t)old + delta;
    if (expected < lo) expected = lo;
    if (expected > hi) expected = hi;
    if (lo > hi) expected = old;
    if (changed != (expected != old) || box.value != expected ||
        box.before != 0x1234ff00 || box.after != 0x5678aa55) {
        fprintf(stderr, "step(%d,%d,%d,%d) returned %d, stored %d (expected %d)\n",
                old, lo, hi, delta, changed, box.value, (int)expected);
        return 1;
    }
    return 0;
}

static unsigned next(unsigned *s) { return *s = *s * 1664525u + 1013904223u; }

static int check(Step step) {
    static const int v[7] = {INT32_MIN, INT32_MIN+1, -1, 0, 1, INT32_MAX-1, INT32_MAX};
    for (int a=0; a<7; ++a) for (int b=0; b<7; ++b)
        for (int c=0; c<7; ++c) for (int d=0; d<7; ++d)
            if (one(step, v[a],v[b],v[c],v[d])) return 1;
    unsigned seed = 0x5a17;
    for (int i=0; i<10000; ++i) {
        int a = (int)next(&seed);
        int b = (int)next(&seed);
        int c = (int)next(&seed);
        int d = (int)next(&seed);
        if (one(step, a,b,c,d)) return 2;
    }
    return 0;
}

#ifdef LOAD_DYNAMIC
int main(int argc, char **argv) {
    if (argc != 2) return 3;
    void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr, "dlopen: %s\n", dlerror());
        return 4;
    }
    Step step = (Step)dlsym(lib, "aui_step");
    if (!step) {
        fprintf(stderr, "dlsym: %s\n", dlerror());
        dlclose(lib);
        return 5;
    }
    int result = check(step);
    if (dlclose(lib) != 0) return 6;
    return result;
}
#else
int main(void) { return check(aui_step); }
#endif

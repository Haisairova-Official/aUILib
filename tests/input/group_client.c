#include "common.h"
#include "aui_wlgroup.h"
#include <dirent.h>
#include <limits.h>

static int descriptors(void) {
    DIR *dir = opendir("/proc/self/fd");
    assert(dir);
    int n = 0;
    while (readdir(dir)) ++n;
    closedir(dir);
    return n;
}
static void map(void *w, int width, int height) {
    AuiSurface s;
    assert(w);
    window = w;
    next(AUI_WIN_RESIZE);
    assert(aui_window_begin(w, &s) == 1);
    assert(s.width == width && s.height == height);
    s.pixels[0] = 0xffabcdef;
    assert(aui_window_present(w) == 1);
}
static void empty(void *w) {
    AuiWindowEvent e;
    assert(aui_window_poll(w, &e, 0) == 0);
}
static void closed(void *w) {
    AuiWindowEvent e;
    assert(aui_window_poll(w, &e, 0) == 1 && e.kind == AUI_WIN_CLOSE);
}
int main(void) {
    control_fd = atoi(getenv("AUI_CONTROL"));
    assert(!aui_window_parent(NULL));
    assert(!aui_window_child(NULL, NULL, NULL, 1, 1));
    void *root = aui_window_create("Parent", "group.test", 160, 120);
    assert(root && !aui_window_parent(root));
    assert(!aui_window_child(root, NULL, NULL, 1, 1)); /* no frame yet */
    map(root, 160, 120);
    assert(!aui_window_child(root, NULL, NULL, 0, 1));
    void *first = aui_window_child(root, "A", NULL, 70, 60);
    assert(aui_window_parent(first) == root);
    map(first, 70, 60);
    /* The compositor broadcasts across all bound seats for the same client. */
    assert(next(AUI_WIN_MOTION).x == 3);
    assert(next(AUI_WIN_MOTION).x == 12);
    assert(next(AUI_WIN_BUTTON).serial == 43);
    assert(next(AUI_WIN_WHEEL).value == -768);
    next(AUI_WIN_LEAVE);
    empty(root);
    empty(first);

    void *second = aui_window_child(root, "B", NULL, 48, 32);
    assert(aui_window_parent(second) == root);
    map(second, 48, 32);
    int baseline = descriptors();
    for (int i = 0; i < 100; i++) {
        void *w = aui_window_child(second, NULL, NULL, 20, 20);
        assert(aui_window_parent(w) == second);
        map(w, 20, 20);
        aui_window_destroy(w);
    }
    assert(descriptors() == baseline);
#if TEST_POPUP
    AuiRect anchor = {1, 2, 4, 5};
    assert(!aui_window_popup(NULL, &anchor, 30, 20));
    assert(!aui_window_popup(first, NULL, 30, 20));
    assert(!aui_window_popup(first, &(AuiRect){-1,0,1,1}, 30, 20));
    assert(!aui_window_popup(first, &(AuiRect){0,0,0,1}, 30, 20));
    assert(!aui_window_popup(first, &(AuiRect){1,1,INT_MAX,1}, 30, 20));
    assert(!aui_window_popup(first, &(AuiRect){69,0,2,1}, 30, 20));
    assert(!aui_window_popup(first, &anchor, 16385, 20));
    void *p = aui_window_popup(first, &anchor, 30, 20);
    assert(aui_window_parent(p) == first);
    map(p, 29, 18); /* constrained by the compositor */
    next(AUI_WIN_CLOSE);
    aui_window_destroy(p);
    empty(first);
    assert(descriptors() == baseline);
    p = aui_window_popup(first, &anchor, 30, 20);
    map(p, 29, 18);
    assert(!aui_window_action(p, AUI_WIN_MINIMIZE, 0));
    assert(!aui_window_child(p, NULL, NULL, 1, 1));
    assert(!aui_window_popup(first, &anchor, 30, 20));
    void *nested = aui_window_popup(p, &anchor, 30, 20);
    map(nested, 29, 18);
    assert(aui_window_parent(nested) == p);
    aui_window_destroy(p);
    assert(!aui_window_parent(nested));
    closed(nested);
    aui_window_destroy(nested);
    assert(descriptors() == baseline);
#endif
    /* The next constructor performs roundtrips after all previous releases. */
    void *leaf = aui_window_child(second, "Leaf", NULL, 12, 10);
    map(leaf, 12, 10);
    empty(root);
    empty(first);
    empty(second);
    aui_window_destroy(root);
    closed(leaf);
    closed(first);
    closed(second);
    assert(!aui_window_parent(first) && !aui_window_parent(second));
    assert(!aui_window_child(second, NULL, NULL, 1, 1));
    aui_window_destroy(second);
    assert(!aui_window_parent(leaf));
    aui_window_destroy(first);
    aui_window_destroy(leaf);
    request('D');
    return 0;
}

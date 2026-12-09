#include <auimanifest.inc>
#include <aui_flex.h>
#include <aui_virtual.h>
#include <stdio.h>

#if !defined(AUI_USE_FLEX) || !defined(AUI_USE_VIRTUALLIST)
#error "This form requires flex and virtualList"
#endif

int main(void) {
    const AuiFlex form = {{10, 20, 300, 72}, 8, 8, 0, 1};
    const AuiFlexItem field = {.minimum = 80, .natural = 180, .grow = 1, .cross = 32};
    const AuiFlexItem browse = {.minimum = 64, .natural = 80, .cross = 32};
    AuiFlexItem items[] = {field, browse, field, browse};
    int lines = aui_flex(&form, items, 4);

    AuiVirtualList log = {0};
    const AuiVirtualSource rows = {NULL, 1, 100000, 20, 105, 65};
    int fetch = aui_virtual_list(&log, &rows);
    if (lines <= 0 || fetch < 0) return 1;

    printf("%d", lines);
    for (int i = 0; i < 4; ++i) {
        AuiRect r = items[i].rect;
        printf(" %d %d %d %d", r.x, r.y, r.w, r.h);
    }
    printf(" %d %d %d %d %d %d\n", fetch, log.first, log.last,
           log.visible_first, log.visible_last, log.first_y);
    return 0;
}

#include <auimanifest.inc>
#include <aui_flex.h>
#include <aui_virtual.h>
#include <array>
#include <cstdio>

#if !defined(AUI_USE_FLEX) || !defined(AUI_USE_VIRTUALLIST)
#error "This form requires flex and virtualList"
#endif

int main() {
    constexpr AuiFlex form{{10, 20, 300, 72}, 8, 8, 0, 1};
    constexpr AuiFlexItem field{80, 180, 1, 32, 0, 0, 0, 0, {}};
    constexpr AuiFlexItem browse{64, 80, 0, 32, 0, 0, 0, 0, {}};
    std::array items{field, browse, field, browse};
    const int lines = aui_flex(&form, items.data(), items.size());

    AuiVirtualList log{};
    constexpr AuiVirtualSource rows{nullptr, 1, 100000, 20, 105, 65};
    const int fetch = aui_virtual_list(&log, &rows);
    if (lines <= 0 || fetch < 0) return 1;

    std::printf("%d", lines);
    for (const auto& item : items) {
        const auto& r = item.rect;
        std::printf(" %d %d %d %d", r.x, r.y, r.w, r.h);
    }
    std::printf(" %d %d %d %d %d %d\n", fetch, log.first, log.last,
                log.visible_first, log.visible_last, log.first_y);
}

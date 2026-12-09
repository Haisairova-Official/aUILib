/* Application-only controls. The two pages can be built independently. */
#ifndef AULC_WIDE_H
#define AULC_WIDE_H

#ifdef AULC_SCI
static const struct {
    const char *label;
    int op;
} science[] = {{"sin", SC_SIN},    {"cos", SC_COS},    {"tan", SC_TAN},    {"π", SC_PI},
               {"sin⁻¹", SC_ASIN}, {"cos⁻¹", SC_ACOS}, {"tan⁻¹", SC_ATAN}, {"e", SC_E},
               {"x²", SC_SQUARE},  {"x³", SC_CUBE},    {"xʸ", SC_POW},     {"√x", SC_SQRT},
               {"ln", SC_LN},      {"log", SC_LOG},    {"eˣ", SC_EXP},     {"∛x", SC_CBRT},
               {"1/x", SC_RECIP},  {"|x|", SC_ABS},    {"x!", SC_FACT},    {"mod", SC_MOD}};
#endif
#ifdef AULC_PROG
static const int bases[] = {16, 10, 8, 2};
static const int base_keys[] = {PROG_HEX, PROG_DEC, PROG_OCT, PROG_BIN};
static const int widths[] = {PROG_8, PROG_16, PROG_32, PROG_64};
static const char bit_keys[] = "ABCDEF<>&|^~";
static const char *const bit_labels[] = {"A", "B", "C",   "D",  "E",   "F",
                                         "≪", "≫", "AND", "OR", "XOR", "NOT"};
static int integer_mode(const App *a) {
    return a->wide && a->program;
}

static void grouped(const char *raw, int base, char out[128]) {
    size_t n = strlen(raw);
    int group = base == 10 || base == 8 ? 3 : 4;
    if (strspn(raw, "0123456789ABCDEF") != n) {
        strcpy(out, raw);
        return;
    }
    while (n) {
        *out++ = *raw++;
        if (--n && n % group == 0)
            *out++ = base == 10 ? ',' : ' ';
    }
    *out = 0;
}
#endif

/* The raised segment always marks the active setting. */
static void segments(App *a, AuiSurface *s, const Palette *p, int u, AuiRect box, int start,
                     int count, int selected, const char *const *words) {
    int inset = scale(3, u);
    aui_round(s, &box, box.h / 2, p->fn);
    for (int j = 0; j < count; j++) {
        int i = start + j;
        int width = (box.w - inset * 2) / count;
        AuiRect r = {box.x + inset + j * width, box.y + inset, width, box.h - 2 * inset};
        a->rect[i] = r;
        if (j == selected || a->hover == i)
            aui_round(s, &r, r.h / 2, j == selected ? p->num : p->hover);
        if (a->focus == i)
            aui_round(s, &(AuiRect){r.x + r.w / 3, r.y + r.h - inset, r.w / 3, inset}, inset,
                      p->accent);
        text(s, r, words[j], scale(13, u), j == selected ? 650 : 500,
             j == selected ? p->ink : p->muted, AUI_LABEL_CENTER);
    }
}

static void extended(App *a, AuiSurface *s, const Palette *p, int u, AuiRect box, int gap) {
#define V(n) scale(n, u)
    int top = box.y;
    if (a->size[0]) {
        AuiRect badge = {V(96), V(13), V(72), V(22)};
        aui_round(s, &badge, V(11), p->fn);
        text(s, badge, a->size, V(12), 550, p->muted, AUI_LABEL_CENTER);
    }
#if defined(AULC_SCI) && defined(AULC_PROG)
    const char *modes[] = {"科学计算", "程序员"};
    segments(a, s, p, u, (AuiRect){(s->width - V(186)) / 2, V(7), V(186), V(34)}, SCIENCE, 2,
             a->program, modes);
#endif
    AuiGrid left = {box, 4, 5, gap};
#ifdef AULC_PROG
    if (integer_mode(a)) {
        Program *model = &a->integer;
        const char *words[] = {"8 位", "16 位", "32 位", "64 位"};
        int bits = prog_width(model), base = prog_base(model);
        segments(a, s, p, u, (AuiRect){box.x, top - V(65), smaller(box.w, V(250)), V(34)}, SETTINGS,
                 4,
                 bits == 8    ? 0
                 : bits == 16 ? 1
                 : bits == 32 ? 2
                              : 3,
                 words);
        const char *names[] = {"HEX", "DEC", "OCT", "BIN"};
        AuiRect last;
        aui_grid_cell(&left, 8, &last);
        AuiRect block = {box.x, box.y, box.w, last.y - gap - box.y};
        aui_round(s, &block, V(17), p->num);
        for (int j = 0; j < 4; j++) {
            int i = RADIX + j;
            int y = block.y + block.h * j / 4;
            AuiRect r = {block.x, y, block.w, block.y + block.h * (j + 1) / 4 - y};
            a->rect[i] = r;
            int active = base == bases[j];
            if (active || a->hover == i || a->focus == i) {
                AuiRect bar = {r.x + V(3), r.y + V(2), r.w - V(6), r.h - V(4)};
                aui_round(s, &bar, V(13), active ? p->op : p->fn);
            }
            uint32_t color = active ? p->op_ink : p->ink;
            text(s, (AuiRect){r.x + V(14), r.y, V(38), r.h}, names[j], V(13), 650,
                 active ? color : p->muted, 0);
            char raw[96], str[128];
            prog_format(model, bases[j], raw, sizeof raw);
            grouped(raw, bases[j], str);
            AuiRect val = {r.x + V(60), r.y, r.w - V(74), r.h};
            if (j == 3 && strlen(raw) > 32) {
                char *cut = str + strlen(str) - 40;
                *cut = 0;
                val.h /= 2;
                text(s, val, str, V(12), 530, color, AUI_LABEL_RIGHT);
                val.y += val.h;
                text(s, val, cut + 1, V(12), 530, color, AUI_LABEL_RIGHT);
            } else
                text(s, val, str, V(16), 550, color, AUI_LABEL_RIGHT);
        }
        for (int j = 0; j < 12; j++) {
            AuiRect r;
            aui_grid_cell(&left, j + 8, &r);
            int enabled = j >= 6 || base == 16;
            button(a, s, p, u, EXTRA + j, r, bit_labels[j], V(j < 6 ? 22 : 17), enabled,
                   j < 6 ? p->num : p->fn, p->ink);
        }
        return;
    }
#endif
#ifdef AULC_SCI
    const char *units[] = {"DEG", "RAD"};
    segments(a, s, p, u, (AuiRect){box.x, top - V(65), V(136), V(34)}, SETTINGS, 2, a->radians,
             units);
    for (int j = 0; j < 20; j++) {
        AuiRect r;
        aui_grid_cell(&left, j, &r);
        button(a, s, p, u, EXTRA + j, r, science[j].label, V(j < 8 ? 19 : 21), 1, p->fn, p->ink);
    }
#endif
#undef V
}

static void page(App *a, int program) {
    a->focus = a->key = a->down = -1;
    a->program = program;
}
#endif

/* Included inside draw(), after the LCD and before the keypad. */
if (m->menu) {
    for (int j = 0; j < 6; j++) {
        AuiGrid g = {{x, start, span, height}, 2, 3, 0};
        AuiRect *hit = a->r + CALC + j;
        aui_grid_cell(&g, j, hit);
        AuiRect r = inset(*hit, V(4));
        int active = (m->mode ? m->mode : CALC) == CALC + j;
        box(r, V(12), active ? special : pad);
        AuiRect tag = {r.x, r.y + r.h / 8, r.w, r.h / 3};
        static const char sub[][7] = {"COMP", "EQN", "STAT", "TABLE", "GRAPH", "BASE-N"};
        text(tag, sub[j], V(14), green, 5);
        tag.y += r.h / 3;
        text(tag, modes[j], V(20), ink, 5);
    }
    return;
}
if (m->panel) {
    int stat = m->mode == STAT, plot = m->mode == GRAPH;
    int bar = min(height / 5, V(54)), rows = plot ? 2 : 1;
    AuiRect board = {x, start + V(3), span, height - rows * bar - V(7)};
    box(board, V(8), lcd);
    AuiRect inner = inset(board, V(9));

    if (stat) {
        double vals[12];
        statistics(m, vals);
        if (!m->n)
            text(inner, "输入数值，按 DATA 添加", V(16), black, 1);
        else
            for (int j = 0; j < 12; j++) {
                static const char names[][10] = {"n",      "均值",   "Σx",     "Σx²",
                                                 "总体 σ", "样本 s", "σ²",     "s²",
                                                 "最小值", "最大值", "中位数", "末项"};
                AuiRect r;
                AuiGrid g = {inner, 2, 6, 0};
                aui_grid_cell(&g, j, &r);
                r = inset(r, V(3));
                AuiRect tag = {r.x, r.y, r.w, r.h * 2 / 5};
                text(tag, names[j], V(14), dim, 4);
                tag.y += tag.h;
                tag.h = r.h - tag.h;
                if (isfinite(vals[j]))
                    snprintf(tmp, sizeof tmp, "%.11g", vals[j]);
                else
                    strcpy(tmp, "—");
                text(tag, tmp, V(22), black, 0);
            }
    } else if (plot) {
        int barH = min(V(31), inner.h / 5);
        AuiRect r = {inner.x, inner.y, inner.w, barH};

        snprintf(tmp, sizeof tmp, "中心 (%.7g, %.7g)    Δ=%.5g", cx, cy, step);
        text(r, tmp, V(15), black, 5);
        r.y += barH;
        r.h = inner.h - barH;
        if (r.h <= 1 || r.w <= 1)
            return;
        a->r[PLOT] = r;
        AuiSurface crop = {s->pixels + r.y * s->stride + r.x, r.w, r.h, s->stride};
        int ox = r.w / 2, oy = r.h / 2, unit = max(1, min(r.w, r.h) / 12), pen = max(1, V(2));
        for (int axis = 0; axis < 2; axis++) {
            int origin = axis ? oy : ox, dist = axis ? r.h : r.w;
            for (int u0 = origin % unit; u0 < dist; u0 += unit) {
                int zero = (u0 - origin) == unit * (axis ? m->vertical : -m->cursor);
                AuiRect tick = axis ? (AuiRect){0, u0, r.w, 1} : (AuiRect){u0, 0, 1, r.h};
                aui_round(&crop, &tick, 0, zero ? black : line);
            }
        }
        Viewport view = {crop, ox, oy, unit, pen, cx, cy, step};
        for (int j = 0; j < g.n; j++) {
            plot_curve(&g.row[j], &view, inks[j]);
            for (int k = 0; k < counts[j]; k++) {
                double point = oy - (values[j][k] - cy) * unit / step;
                if (point >= 0 && point < r.h) {
                    int d = max(3, V(4));
                    aui_round(&crop, &(AuiRect){ox - d, (int)point - d, 2 * d, 2 * d}, d, inks[j]);
                    aui_round(&crop, &(AuiRect){ox - d / 2, (int)point - d / 2, d, d}, d / 2, lcd);
                }
            }
        }
    } else {
        int rh = inner.h / 10;
        for (int j = 0; j < 10; j++) {
            double val = step * (m->cursor + j - 5);
            AuiRect r = {inner.x, inner.y + j * rh, inner.w, rh};
            if (j == 5)
                box(r, V(2), line);
            r.w /= g.n + 1;
            snprintf(tmp, sizeof tmp, "%.9g", val);
            text(r, j ? tmp : "X", V(18), black, 5);
            for (int i = 0; i < g.n; i++) {
                r.x += r.w;
                if (!j)
                    snprintf(tmp, sizeof tmp, "Y%d", i + 1);
                else {
                    double pair[2];
                    int count = ordinate(&g.row[i], val, cy, step, pair);
                    print_y(tmp, count, pair, g.n > 1 ? 8 : 12);
                }
                text(r, tmp, V(17), inks[i], j ? 1 : 5);
            }
        }
    }
    for (int j = 0; j < (plot ? 8 : 6); j++) {
        if (stat && j > 1 && j != 5)
            continue;
        const char *t =
            (const char *[]){"←", "→", "−", "+", plot ? "函数表" : "绘图", "键盘", "↑", "↓"}[j];
        int cols = stat ? 3 : plot ? 4 : 6, k = stat && j == 5 ? 2 : j;
        if (stat && j < 2)
            t = j ? "清空数据" : "撤销末项";
        AuiGrid g = {{x, start + height - rows * bar, span, rows * bar}, cols, rows, 0};
        aui_grid_cell(&g, k, a->r + AUX0 + j);
        AuiRect r = inset(a->r[AUX0 + j], V(3));
        box(r, V(8), j == 5 ? special : pad);
        text(r, t, V(j == 4 || j == 5 || stat ? 15 : 22), ink, 5);
    }
    return;
}
